#include "OnlineClient.h"
#include <QJsonDocument>
#include <QJsonParseError>

OnlineClient::OnlineClient(QObject* parent) : QObject(parent) {
    connect(&socket_,&QTcpSocket::connected,this,[this]{send(request_);});
    connect(&socket_,&QTcpSocket::readyRead,this,[this]{
        buffer_+=socket_.readAll();
        if(buffer_.size()>65536){socket_.abort();return;}
        while(true) {
            const int pos=buffer_.indexOf('\n');
            if(pos<0)break;
            const QByteArray line=buffer_.left(pos);
            buffer_.remove(0,pos+1);
            if(line.size()>16384){socket_.abort();return;}
            QJsonParseError e{};
            const auto doc=QJsonDocument::fromJson(line,&e);
            if(e.error==QJsonParseError::NoError && doc.isObject() && onMessage)onMessage(doc.object());
        }
    });
    connect(&socket_,&QTcpSocket::disconnected,this,[this]{
        if(onMessage)onMessage({{"type","disconnected"}});
    });
#if QT_VERSION >= QT_VERSION_CHECK(5,15,0)
    connect(&socket_,&QTcpSocket::errorOccurred,this,[this](QAbstractSocket::SocketError){
#else
    connect(&socket_,QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::error),this,[this](QAbstractSocket::SocketError){
#endif
        if(onMessage)onMessage({{"type","error"},{"message",socket_.errorString()}});
    });
}
void OnlineClient::connectAndSend(const QString& host,quint16 port,const QJsonObject& request) {
    request_=request;buffer_.clear();
    socket_.abort();
    socket_.connectToHost(host,port);
}
void OnlineClient::send(const QJsonObject& data) {
    if(socket_.state()!=QAbstractSocket::ConnectedState)return;
    socket_.write(QJsonDocument(data).toJson(QJsonDocument::Compact)+'\n');
}
void OnlineClient::leave() {socket_.disconnectFromHost();}
bool OnlineClient::isConnected() const {return socket_.state()==QAbstractSocket::ConnectedState;}
