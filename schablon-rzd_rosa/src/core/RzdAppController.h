#pragma once

#include "connection/ConnectionManager.h"
#include "core/MeasurementModel.h"

#include <QObject>
#include <QString>

class RzdAppController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(ConnectionManager *connection READ connection CONSTANT)
    Q_PROPERTY(MeasurementModel *measurement READ measurement CONSTANT)
    Q_PROPERTY(QString toastMessage READ toastMessage NOTIFY toastMessageChanged)
    Q_PROPERTY(bool debugBuild READ debugBuild CONSTANT)
    Q_PROPERTY(bool kioskMode READ kioskMode WRITE setKioskMode NOTIFY kioskModeChanged)
    Q_PROPERTY(bool autoConnectEmulator READ autoConnectEmulator WRITE setAutoConnectEmulator NOTIFY autoConnectEmulatorChanged)

public:
    explicit RzdAppController(QObject *parent = nullptr);

    ConnectionManager *connection() { return &m_connection; }
    MeasurementModel *measurement() { return &m_measurement; }
    QString toastMessage() const { return m_toastMessage; }
    bool debugBuild() const;
    bool kioskMode() const { return m_kioskMode; }
    void setKioskMode(bool kiosk);
    bool autoConnectEmulator() const { return m_autoConnectEmulator; }
    void setAutoConnectEmulator(bool on);

    Q_INVOKABLE void connectTransport();
    Q_INVOKABLE void connectEmulator();
    Q_INVOKABLE void disconnectTransport();
    Q_INVOKABLE void showToast(const QString &message);
    Q_INVOKABLE void markPoint();

signals:
    void toastMessageChanged();
    void kioskModeChanged();
    void autoConnectEmulatorChanged();

private:
    ConnectionManager m_connection;
    MeasurementModel m_measurement;
    QString m_toastMessage;
    bool m_kioskMode = false;
    bool m_autoConnectEmulator = false;
};
