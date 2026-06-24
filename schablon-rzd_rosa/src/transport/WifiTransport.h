#pragma once

#include "transport/ITransport.h"

#include <QTcpSocket>

class WifiTransport : public ITransport
{
    Q_OBJECT
public:
    explicit WifiTransport(QObject *parent = nullptr);
    ~WifiTransport() override;

    QString host() const;
    void setHost(const QString &host);
    int port() const;
    void setPort(int port);

    QString name() const override;
    bool connectDevice(QString *errorOut = nullptr) override;
    void disconnectDevice() override;
    bool isConnected() const override;
    bool writeData(const QByteArray &data, QString *errorOut = nullptr) override;

private:
    QString m_host = QStringLiteral("192.168.1.1");
    int m_port = 9000;
    QTcpSocket m_socket;
};
