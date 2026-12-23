#pragma once

#include "Game.h"
#include <QHash>
#include <QHostAddress>
#include <QJsonObject>
#include <QObject>
#include <QTcpServer>
#include <QTimer>
#include <QString>
#include <array>
#include <map>
#include <memory>

class QTcpSocket;

// Erku xaghacoghi senyaknery karavarogh glxavor server, vory kaxvats che Qt Widgets-ic.
// Protokol` amen toghum mek UTF-8 JSON obyekt, yuraqanchyur haxordagrutyuny` minchev 16 KiB.
class OnlineServer : public QObject {
public:
    explicit OnlineServer(QObject* parent = nullptr);
    bool listen(const QHostAddress& address, quint16 port);
    quint16 port() const { return listener_.serverPort(); }
    QString errorString() const { return listener_.errorString(); }

private:
    struct Player {
        QTcpSocket* socket = nullptr;
        QString name;
        QString token;
    };
    struct Room {
        QString code;
        std::array<Player,2> players;
        Game game;
        int initialSeconds = 0;
        std::array<int,2> remaining{{0,0}};
        QString outcome;
        int drawOfferedBy = -1;
        int rematchMask = 0;
        qint64 lastActivity = 0;
    };
    QTcpServer listener_;
    QTimer timer_;
    std::map<QString,std::shared_ptr<Room>> rooms_;
    QHash<QTcpSocket*,std::shared_ptr<Room>> clients_;
    QHash<QTcpSocket*,QByteArray> pending_;

    void acceptClient();
    void receive(QTcpSocket* socket);
    void disconnectClient(QTcpSocket* socket);
    void handle(QTcpSocket* socket, const QJsonObject& data);
    void publish(const std::shared_ptr<Room>& room);
    void send(QTcpSocket* socket, const QJsonObject& data);
    void fail(QTcpSocket* socket, const QString& text);
    void tick();
    static QString roomCode();
    static QString secretToken();
    static bool bothConnected(const Room& room);
    static int playerIndex(const Room& room, QTcpSocket* socket);
};
