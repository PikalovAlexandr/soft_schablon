#include "transport/RzdEmulatorTransport.h"

#include <QtMath>

static const int kStreamPeriodMs = 50;

RzdEmulatorTransport::RzdEmulatorTransport(QObject *parent)
    : ITransport(parent)
{
    m_timer.setInterval(kStreamPeriodMs);
    connect(&m_timer, &QTimer::timeout, this, &RzdEmulatorTransport::emitSample);
}

RzdEmulatorTransport::~RzdEmulatorTransport()
{
    disconnectDevice();
}

QString RzdEmulatorTransport::name() const
{
    return QStringLiteral("EMU-RZD");
}

bool RzdEmulatorTransport::connectDevice(QString *)
{
    if (m_connected)
        return true;
    m_connected = true;
    m_phase = 0.0;
    m_timer.start();
    QMetaObject::invokeMethod(this, [this]() { emit connected(); }, Qt::QueuedConnection);
    emitSample();
    return true;
}

void RzdEmulatorTransport::disconnectDevice()
{
    m_timer.stop();
    if (!m_connected)
        return;
    m_connected = false;
    emit disconnected();
}

bool RzdEmulatorTransport::isConnected() const
{
    return m_connected;
}

bool RzdEmulatorTransport::writeData(const QByteArray &, QString *)
{
    return m_connected;
}

void RzdEmulatorTransport::emitSample()
{
    if (!m_connected)
        return;

    m_phase += 0.05;

    // Демо-данные под MainView: колея ~1524 мм, наклон ±10°, батарея 60–95 %
    double ktr = 1524.0 + 28.0 * qSin(m_phase);
    if (qSin(m_phase * 0.17) > 0.92)
        ktr = 1562.0;

    const double bat = 78.0 + 17.0 * qSin(m_phase * 0.25);
    const double ax = 2.0 * qSin(m_phase * 0.7);
    const double ay = 2.0 * qCos(m_phase * 0.5);
    const double az = 90.0 + 9.5 * qSin(m_phase * 0.35);

    const QString json = QStringLiteral("{\"ktr_mm\":%1,\"bat\":%2,\"ax\":%3,\"ay\":%4,\"az\":%5}\n")
                             .arg(ktr, 0, 'f', 1)
                             .arg(bat, 0, 'f', 1)
                             .arg(ax, 0, 'f', 2)
                             .arg(ay, 0, 'f', 2)
                             .arg(az, 0, 'f', 2);
    emit dataReceived(json.toUtf8());
}
