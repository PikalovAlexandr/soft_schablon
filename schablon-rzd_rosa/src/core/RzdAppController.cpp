#include "core/RzdAppController.h"

#include "core/RzdBuild.h"

#include <QTimer>

RzdAppController::RzdAppController(QObject *parent)
    : QObject(parent)
{
    connect(&m_connection, &ConnectionManager::measurementReceived, this,
            [this](double ktr, double bat, double ax, double ay, double az) {
                m_measurement.updateValues(ktr, bat, ax, ay, az);
            });
    connect(&m_connection, &ConnectionManager::toastRequested, this, &RzdAppController::showToast);
}

bool RzdAppController::debugBuild() const
{
    return rzdIsDebugBuild();
}

void RzdAppController::setKioskMode(bool kiosk)
{
    if (m_kioskMode == kiosk)
        return;
    m_kioskMode = kiosk;
    emit kioskModeChanged();
}

void RzdAppController::setAutoConnectEmulator(bool on)
{
    if (m_autoConnectEmulator == on)
        return;
    m_autoConnectEmulator = on;
    emit autoConnectEmulatorChanged();
}

void RzdAppController::connectTransport()
{
    if (!m_connection.connectDevice())
        showToast(m_connection.connectionStatus());
}

void RzdAppController::disconnectTransport()
{
    m_connection.disconnectDevice();
    m_measurement.setRecording(false);
}

void RzdAppController::markPoint()
{
    m_measurement.markPoint();
}

void RzdAppController::connectEmulator()
{
    m_connection.setTransportKindString(QStringLiteral("emulator"));
    m_connection.saveSettings();
    connectTransport();
}

void RzdAppController::showToast(const QString &message)
{
    m_toastMessage = message;
    emit toastMessageChanged();
    QTimer::singleShot(2500, this, [this]() {
        m_toastMessage.clear();
        emit toastMessageChanged();
    });
}
