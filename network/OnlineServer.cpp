#include "OnlineServer.h"
#include "ChessNotation.h"
#include <QDateTime>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRandomGenerator>
#include <QTcpSocket>
#include <QUuid>
#include <algorithm>

namespace {
constexpr int MaxFrame = 16 * 1024;
constexpr int MaxRooms = 200;
constexpr qint64 RoomExpiryMs = 2LL * 60 * 60 * 1000;
QString cleanName(QString name) {
    name = name.simplified().left(48);
    for (QChar ch : name) if (ch.isNull() || ch.category() == QChar::Other_Control) return {};
    name.replace(QChar('"'),QChar('\''));
    name.replace(QChar('\\'),QChar(' ' ));
    return name;
}
QString colorName(int i) { return i == 0 ? "White" : "Black"; }
QString asText(const QJsonObject& data, const char* key) { return data.value(QLatin1String(key)).toString(); }
}

OnlineServer::OnlineServer(QObject* parent) : QObject(parent) {
    connect(&listener_, &QTcpServer::newConnection, this, [this]{acceptClient();});
    connect(&timer_, &QTimer::timeout, this, [this]{tick();});
    timer_.start(1000);
}
bool OnlineServer::listen(const QHostAddress& address, quint16 port) {
    return listener_.listen(address,port);
}
void OnlineServer::send(QTcpSocket* socket, const QJsonObject& data) {
    if(socket && socket->state()==QAbstractSocket::ConnectedState) {
        const QByteArray line=QJsonDocument(data).toJson(QJsonDocument::Compact)+'\n';
        socket->write(line);
    }
}
void OnlineServer::fail(QTcpSocket* socket, const QString& message) {
    send(socket,{{"type","error"},{"message",message}});
}
QString OnlineServer::roomCode() {
    const QString alphabet = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    QString code;
    for(int i=0;i<8;++i) code+=alphabet.at(QRandomGenerator::system()->bounded(static_cast<int>(alphabet.size())));
    return code;
}
QString OnlineServer::secretToken() {
    return QUuid::createUuid().toString(QUuid::WithoutBraces)+QUuid::createUuid().toString(QUuid::WithoutBraces);
}
bool OnlineServer::bothConnected(const Room& room) {
    return room.players[0].socket && room.players[1].socket;
}
int OnlineServer::playerIndex(const Room& room, QTcpSocket* socket) {
    if(room.players[0].socket==socket)return 0;
    if(room.players[1].socket==socket)return 1;
    return -1;
}
void OnlineServer::acceptClient() {
    while(listener_.hasPendingConnections()) {
        QTcpSocket* socket=listener_.nextPendingConnection();
        connect(socket,&QTcpSocket::readyRead,this,[this,socket]{receive(socket);});
        connect(socket,&QTcpSocket::disconnected,this,[this,socket]{disconnectClient(socket);socket->deleteLater();});
    }
}
void OnlineServer::receive(QTcpSocket* socket) {
    QByteArray& buffer=pending_[socket];
    buffer+=socket->readAll();
    if(buffer.size()>MaxFrame*4) {socket->disconnectFromHost();return;}
    for(;;) {
        const qsizetype newline=buffer.indexOf('\n');
        if(newline<0)break;
        const QByteArray line=buffer.left(newline);
        buffer.remove(0,newline+1);
        if(line.size()>MaxFrame){fail(socket,"Message is too large.");socket->disconnectFromHost();return;}
        QJsonParseError err{};
        const QJsonDocument doc=QJsonDocument::fromJson(line,&err);
        if(err.error!=QJsonParseError::NoError || !doc.isObject()){fail(socket,"Invalid JSON message.");continue;}
        handle(socket,doc.object());
        if(socket->state()!=QAbstractSocket::ConnectedState)return;
    }
}
void OnlineServer::disconnectClient(QTcpSocket* socket) {
    pending_.remove(socket);
    const auto it=clients_.find(socket);
    if(it==clients_.end())return;
    const auto room=it.value();
    clients_.erase(it);
    for(auto& player:room->players)if(player.socket==socket)player.socket=nullptr;
    room->lastActivity=QDateTime::currentMSecsSinceEpoch();
    publish(room);
}
void OnlineServer::publish(const std::shared_ptr<Room>& room) {
    const QString pgn=QString::fromStdString(ChessNotation::toPgn(room->game,
        room->players[0].name.toStdString(),room->players[1].name.toStdString()));
    QJsonObject data{{"type","state"},{"room",room->code},
        {"fen",QString::fromStdString(ChessNotation::toFen(room->game.getState()))},
        {"pgn",pgn},
        {"white",room->players[0].name},{"black",room->players[1].name},
        {"whiteConnected",room->players[0].socket!=nullptr},
        {"blackConnected",room->players[1].socket!=nullptr},
        {"ready",bothConnected(*room)},
        {"whiteSeconds",room->remaining[0]},{"blackSeconds",room->remaining[1]},
        {"clock",room->initialSeconds},{"outcome",room->outcome},
        {"drawOfferedBy",room->drawOfferedBy}};
    for(const Player& player:room->players)send(player.socket,data);
}
void OnlineServer::handle(QTcpSocket* socket, const QJsonObject& d) {
    const QString type=asText(d,"type");
    if(type=="create") {
        if(clients_.contains(socket)){fail(socket,"You are already in a room.");return;}
        const QString name=cleanName(asText(d,"name"));
        if(name.isEmpty()){fail(socket,"Enter a valid player name.");return;}
        if(rooms_.size()>=MaxRooms){fail(socket,"Server is at capacity.");return;}
        const int seconds=d.value("clock").toInt(-1);
        if(seconds!=0 && seconds!=180 && seconds!=300 && seconds!=600){fail(socket,"Unsupported clock setting.");return;}
        auto room=std::make_shared<Room>();
        do{room->code=roomCode();}while(rooms_.find(room->code)!=rooms_.end());
        room->players[0]={socket,name,secretToken()};
        room->initialSeconds=seconds;
        room->remaining={{seconds,seconds}};
        room->lastActivity=QDateTime::currentMSecsSinceEpoch();
        rooms_[room->code]=room;
        clients_[socket]=room;
        send(socket,{{"type","joined"},{"room",room->code},{"color","white"},{"token",room->players[0].token}});
        publish(room);
        return;
    }
    if(type=="join") {
        if(clients_.contains(socket)){fail(socket,"You are already in a room.");return;}
        const QString code=asText(d,"room").trimmed().toUpper();
        const QString name=cleanName(asText(d,"name"));
        const auto it=rooms_.find(code);
        if(it==rooms_.end()){fail(socket,"Room not found. Check the code.");return;}
        if(name.isEmpty()){fail(socket,"Enter a valid player name.");return;}
        const auto& room=it->second;
        if(!room->players[1].token.isEmpty()){fail(socket,"This room already has two players. Use Reconnect if you were here before.");return;}
        room->players[1]={socket,name,secretToken()};
        clients_[socket]=room;
        room->lastActivity=QDateTime::currentMSecsSinceEpoch();
        send(socket,{{"type","joined"},{"room",code},{"color","black"},{"token",room->players[1].token}});
        publish(room);
        return;
    }
    if(type=="reconnect") {
        if(clients_.contains(socket)){fail(socket,"Already connected to a room.");return;}
        const QString code=asText(d,"room").trimmed().toUpper();
        const QString token=asText(d,"token");
        const auto it=rooms_.find(code);
        if(it==rooms_.end()){fail(socket,"Room expired or not found.");return;}
        const auto& room=it->second;
        int player=-1;
        for(int i=0;i<2;++i)if(!token.isEmpty() && room->players[i].token==token)player=i;
        if(player<0){fail(socket,"Invalid reconnect token.");return;}
        QTcpSocket* old=room->players[player].socket;
        if(old && old!=socket){clients_.remove(old);old->disconnectFromHost();}
        room->players[player].socket=socket;
        clients_[socket]=room;
        room->lastActivity=QDateTime::currentMSecsSinceEpoch();
        send(socket,{{"type","joined"},{"room",code},{"color",player==0?"white":"black"},{"token",token}});
        publish(room);
        return;
    }
    const auto it=clients_.find(socket);
    if(it==clients_.end()){fail(socket,"Create or join a room first.");return;}
    const auto room=it.value();
    const int player=playerIndex(*room,socket);
    if(player<0){fail(socket,"Invalid room membership.");return;}
    if(type=="move") {
        if(!bothConnected(*room)){fail(socket,"Wait for the other player to reconnect.");return;}
        const GameStatus gameStatus=room->game.getGameStatus();
        if(!room->outcome.isEmpty() ||
           (gameStatus!=GameStatus::Playing && gameStatus!=GameStatus::Check)){
            fail(socket,"Game has ended.");return;
        }
        if((player==0?Color::White:Color::Black)!=room->game.getCurrentTurn()){
            fail(socket,"It is not your turn.");return;
        }
        const QString fromText=asText(d,"from");
        const QString toText=asText(d,"to");
        const QString promoText=asText(d,"promotion");
        if(fromText.size()!=2 || toText.size()!=2 || promoText.size()>1){fail(socket,"Invalid move format.");return;}
        const Position from=ChessNotation::parseSquare(fromText.toStdString());
        const Position to=ChessNotation::parseSquare(toText.toStdString());
        if(!isInsideBoard(from)||!isInsideBoard(to)){fail(socket,"Square is outside the board.");return;}
        PieceType promote=PieceType::Queen;
        if(promoText=="r")promote=PieceType::Rook;
        else if(promoText=="b")promote=PieceType::Bishop;
        else if(promoText=="n")promote=PieceType::Knight;
        else if(!promoText.isEmpty()&&promoText!="q"){fail(socket,"Invalid promotion piece.");return;}
        if(!room->game.makeMove(from,to,promote)){fail(socket,"Illegal move.");return;}
        room->drawOfferedBy=-1;
        room->rematchMask=0;
        room->lastActivity=QDateTime::currentMSecsSinceEpoch();
        publish(room);
        return;
    }
    if(type=="resign") {
        if(!bothConnected(*room)){fail(socket,"Wait for the other player.");return;}
        if(room->outcome.isEmpty())room->outcome=colorName(1-player)+" wins by resignation.";
        room->drawOfferedBy=-1;
        publish(room);
    } else if(type=="offer_draw") {
        if(!bothConnected(*room)||!room->outcome.isEmpty()){fail(socket,"Cannot offer a draw now.");return;}
        room->drawOfferedBy=player;
        publish(room);
    } else if(type=="accept_draw") {
        if(room->drawOfferedBy!=1-player){fail(socket,"No draw offer from opponent.");return;}
        room->outcome="Draw by agreement.";
        room->drawOfferedBy=-1;
        publish(room);
    } else if(type=="decline_draw") {
        if(room->drawOfferedBy!=1-player){fail(socket,"No opponent draw offer.");return;}
        room->drawOfferedBy=-1;
        publish(room);
    } else if(type=="claim_draw") {
        if(!bothConnected(*room)||!room->outcome.isEmpty()||!room->game.claimDraw()){fail(socket,"No draw claim available.");return;}
        room->outcome="Draw by claim.";
        publish(room);
    } else if(type=="rematch") {
        if(room->outcome.isEmpty() && (room->game.getGameStatus()==GameStatus::Playing || room->game.getGameStatus()==GameStatus::Check)){
            fail(socket,"Finish the game before requesting a rematch.");return;
        }
        room->rematchMask|=(1<<player);
        if(room->rematchMask==3){
            room->game=Game();room->outcome.clear();room->drawOfferedBy=-1;
            room->rematchMask=0;room->remaining={{room->initialSeconds,room->initialSeconds}};
        }
        publish(room);
    } else fail(socket,"Unknown request type.");
}
void OnlineServer::tick() {
    const qint64 now=QDateTime::currentMSecsSinceEpoch();
    for(auto it=rooms_.begin();it!=rooms_.end();) {
        auto& r=*it->second;
        if(!r.players[0].socket && !r.players[1].socket && now-r.lastActivity>RoomExpiryMs){it=rooms_.erase(it);continue;}
        if(bothConnected(r) && r.initialSeconds>0 && r.outcome.isEmpty() &&
           r.game.getGameStatus()!=GameStatus::Checkmate &&
           r.game.getGameStatus()!=GameStatus::Stalemate &&
           r.game.getGameStatus()!=GameStatus::DrawInsufficientMaterial &&
           r.game.getGameStatus()!=GameStatus::Draw75Moves &&
           r.game.getGameStatus()!=GameStatus::DrawFivefold &&
           !r.game.getMoveHistory().empty()) {
            const int player=r.game.getCurrentTurn()==Color::White?0:1;
            if(r.remaining[player]>0 && --r.remaining[player]==0) {
                r.outcome=colorName(1-player)+" wins on time.";
            }
            publish(it->second);
        }
        ++it;
    }
}
