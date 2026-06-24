#pragma once

#include "transport/ITransport.h"

#ifdef RZD_HAS_SERIALPORT
#include <QSerialPort>
#endif

class UsbSerialTransport : public ITransport
{
    Q_OBJECT
public:
    explicit UsbSerialTransport(QObject *parent = nullptr);
    ~UsbSerialTransport() override;

    QString portName() const;
    void setPortName(const QString &name);

    Q_INVOKABLE QStringList availablePorts() const;

    QString name() const override;
    bool connectDevice(QString *errorOut = nullptr) override;
    void disconnectDevice() override;
    bool isConnected() const override;
    bool writeData(const QByteArray &data, QString *errorOut = nullptr) override;

private slots:
#ifdef RZD_HAS_SERIALPORT
    void onReadyRead();
    void onError(QSerialPort::SerialPortError error);
#endif

private:
#ifdef RZD_HAS_SERIALPORT
    QSerialPort m_port;
#endif
    QString m_portName;
};
