#pragma once

#include <QByteArray>
#include <QObject>
#include <QString>

class ITransport : public QObject
{
    Q_OBJECT
public:
    explicit ITransport(QObject *parent = nullptr);
    ~ITransport() override = default;

    virtual QString name() const = 0;
    virtual bool connectDevice(QString *errorOut = nullptr) = 0;
    virtual void disconnectDevice() = 0;
    virtual bool isConnected() const = 0;
    virtual bool writeData(const QByteArray &data, QString *errorOut = nullptr) = 0;

signals:
    void connected();
    void disconnected();
    void dataReceived(const QByteArray &data);
    void errorOccurred(const QString &message);
};
