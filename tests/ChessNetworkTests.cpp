// Qt-ov irakanacvogh local kapov amboxjakan stugumner` senyaki steghtsum, qayler, krknaxagh.
// Gorcarkel ctest-ov ayn hamakargchum, vortex texadrvats e Qt Network-y.
#include "OnlineClient.h"
#include "OnlineServer.h"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QHostAddress>
#include <QJsonObject>
#include <QThread>
#include <cassert>
#include <functional>
#include <iostream>

static bool until(const std::function<bool()>& condition,int timeout=3500) {
    QElapsedTimer timer;timer.start();
    while(!condition() && timer.elapsed()<timeout){
        QCoreApplication::processEvents(QEventLoop::AllEvents,30);
        QThread::msleep(2);
    }
    return condition();
}

int main(int argc,char** argv) {
    QCoreApplication app(argc,argv);
    OnlineServer server;
    assert(server.listen(QHostAddress::LocalHost,0));
    OnlineClient white,black;
    QString room,token;
    QString whiteFen,blackFen;
    QString error;
    bool whiteJoined=false,blackJoined=false;
    bool whiteReady=false,blackReady=false;
    bool gotDraw=false,gotOffer=false;
    white.onMessage=[&](const QJsonObject& m){
        const auto type=m.value("type").toString();
        if(type=="joined") {whiteJoined=true;room=m.value("room").toString();token=m.value("token").toString();}
        if(type=="state") {whiteFen=m.value("fen").toString();whiteReady=m.value("ready").toBool();
            gotDraw=m.value("outcome").toString().contains("Draw by agreement");
            gotOffer=m.value("drawOfferedBy").toInt(-1)==1;}
        if(type=="error")error=m.value("message").toString();
    };
    black.onMessage=[&](const QJsonObject& m){
        if(m.value("type").toString()=="joined") blackJoined=true;
        if(m.value("type").toString()=="state") {blackFen=m.value("fen").toString();blackReady=m.value("ready").toBool();}
    };
    white.connectAndSend("127.0.0.1",server.port(),{{"type","create"},{"name","White Tester"},{"clock",0}});
    assert(until([&]{return whiteJoined;}));
    assert(room.size()==8 && !token.isEmpty());
    black.connectAndSend("127.0.0.1",server.port(),{{"type","join"},{"name","Black Tester"},{"room",room}});
    assert(until([&]{return blackJoined&&whiteReady&&blackReady;}));
    white.send({{"type","move"},{"from","e2"},{"to","e4"}});
    assert(until([&]{return whiteFen.contains("4P3")&&whiteFen==blackFen;}));
    assert(error.isEmpty());
    // Hertic durs qayl. Server-y petq e merzhi spitakneri erkrord hajordakan qayly.
    white.send({{"type","move"},{"from","d2"},{"to","d4"}});
    assert(until([&]{return error.contains("not your turn");}));
    error.clear();
    black.send({{"type","offer_draw"}});
    assert(until([&]{return gotOffer;}));
    white.send({{"type","accept_draw"}});
    assert(until([&]{return gotDraw;}));
    white.send({{"type","rematch"}});
    black.send({{"type","rematch"}});
    assert(until([&]{return whiteFen.startsWith("rnbqkbnr/pppppppp") && whiteFen.contains(" w KQkq ");}));
    // Stipoghakan anjatum. Senyaky pahpanvum e, isk noric miacumy ogtagorcum e gaxtni token-y.
    white.leave();
    assert(until([&]{return !whiteReady;}));
    whiteJoined=false;
    white.connectAndSend("127.0.0.1",server.port(),{{"type","reconnect"},{"room",room},{"token",token}});
    assert(until([&]{return whiteJoined&&whiteReady;}));
    std::cout << "Qt network integration: create, join, move, invalid move, draw, rematch, reconnect OK\n";
}
