#pragma once

#include "transport/ITransport.h"

#include <QTimer>

class RzdEmulatorTransport : public ITransport
{
    Q_OBJECT
public:
    explicit RzdEmulatorTransport(QObject *parent = nullptr);
    ~RzdEmulatorTransport() override;

    QString name() const override;
    bool connectDevice(QString *errorOut = nullptr) override;
    void disconnectDevice() override;
    bool isConnected() const override;
    bool writeData(const QByteArray &data, QString *errorOut = nullptr) override;

private:
    void emitSample();

    bool m_connected = false;
    QTimer m_timer;
    double m_phase = 0.0;
};
