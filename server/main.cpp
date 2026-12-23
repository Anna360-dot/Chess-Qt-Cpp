#include "OnlineServer.h"
#include <QCoreApplication>
#include <QHostAddress>
#include <QTextStream>
#include <QStringList>
#include <cstdio>

int main(int argc,char** argv) {
    QCoreApplication app(argc,argv);
    // Lrayn` miayn localhost. LAN-i kam artqin serveri hamar bacahayt nshanakum enq 0.0.0.0.
    QString address="127.0.0.1";
    quint16 port=45881;
    const QStringList args=app.arguments();
    if(args.size()>=2)address=args[1];
    if(args.size()>=3){bool ok=false;const uint value=args[2].toUInt(&ok);if(!ok||value>65535||value==0){
        std::fprintf(stderr,"Invalid port.\n");return 1;}port=static_cast<quint16>(value);}
    OnlineServer server;
    if(!server.listen(QHostAddress(address),port)){
        std::fprintf(stderr,"Cannot listen: %s\n",server.errorString().toUtf8().constData());return 1;
    }
    std::printf("CHESS multiplayer server listening on %s:%u\n",address.toUtf8().constData(),server.port());
    std::fflush(stdout);
    return app.exec();
}
