#pragma once
#include <QJsonObject>
#include <QObject>
#include <QTcpSocket>
#include <functional>

// GUI-i hamar Qt socket-i patyan e. Sepakan signal-ner kam moc chen pahandjvum.
class OnlineClient : public QObject {
public:
    explicit OnlineClient(QObject* parent=nullptr);
    std::function<void(const QJsonObject&)> onMessage;
    void connectAndSend(const QString& host,quint16 port,const QJsonObject& request);
    void send(const QJsonObject& message);
    void leave();
    bool isConnected() const;
private:
    QTcpSocket socket_;
    QByteArray buffer_;
    QJsonObject request_;
};
