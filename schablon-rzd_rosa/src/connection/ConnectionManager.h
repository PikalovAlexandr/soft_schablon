#pragma once

#include "transport/TransportTypes.h"
#include "transport/BluetoothTransport.h"
#include "transport/RzdEmulatorTransport.h"
#include "transport/UsbSerialTransport.h"
#include "transport/WifiTransport.h"

#include <QObject>
#include <memory>

class ITransport;
class JsonMeasurementParser;

class ConnectionManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString connectionStatus READ connectionStatus NOTIFY connectionStatusChanged)
    Q_PROPERTY(bool connected READ isConnected NOTIFY connectedChanged)
    Q_PROPERTY(QString transportKind READ transportKindString WRITE setTransportKindString NOTIFY transportKindChanged)
    Q_PROPERTY(QString deviceName READ deviceName WRITE setDeviceName NOTIFY deviceChanged)
    Q_PROPERTY(QString macAddress READ macAddress WRITE setMacAddress NOTIFY deviceChanged)
    Q_PROPERTY(QString usbPort READ usbPort WRITE setUsbPort NOTIFY deviceChanged)
    Q_PROPERTY(QString wifiHost READ wifiHost WRITE setWifiHost NOTIFY deviceChanged)
    Q_PROPERTY(int wifiPort READ wifiPort WRITE setWifiPort NOTIFY deviceChanged)
    Q_PROPERTY(bool bluetoothCompiled READ bluetoothCompiled CONSTANT)
    Q_PROPERTY(QString bluetoothAdapterHint READ bluetoothAdapterHint CONSTANT)
    Q_PROPERTY(QStringList bluetoothScanResults READ bluetoothScanResults NOTIFY deviceChanged)
    Q_PROPERTY(bool bluetoothScanning READ bluetoothScanning NOTIFY deviceChanged)
    Q_PROPERTY(bool debugBuild READ debugBuild CONSTANT)

public:
    explicit ConnectionManager(QObject *parent = nullptr);

    QString connectionStatus() const;
    bool isConnected() const;
    bool debugBuild() const;
    QString transportKindString() const;
    void setTransportKindString(const QString &kind);
    TransportKind transportKind() const { return m_kind; }

    QString deviceName() const;
    void setDeviceName(const QString &name);
    QString macAddress() const;
    void setMacAddress(const QString &mac);
    QString usbPort() const;
    void setUsbPort(const QString &port);
    QString wifiHost() const;
    void setWifiHost(const QString &host);
    int wifiPort() const;
    void setWifiPort(int port);

    void loadSettings();
    void saveSettings();

    Q_INVOKABLE bool connectDevice();
    Q_INVOKABLE void disconnectDevice();
    Q_INVOKABLE QStringList usbPortNames() const;
    Q_INVOKABLE void refreshUsbPorts();
    Q_INVOKABLE void startBluetoothScan();
    Q_INVOKABLE void stopBluetoothScan();
    Q_INVOKABLE void pickBluetoothScanResult(int index);

    bool bluetoothCompiled() const;
    QString bluetoothAdapterHint() const;
    QStringList bluetoothScanResults() const;
    bool bluetoothScanning() const;

    ITransport *activeTransport() const;

signals:
    void connectedChanged();
    void connectionStatusChanged();
    void transportKindChanged();
    void deviceChanged();
    void measurementReceived(double ktr_mm, double bat, double ax, double ay, double az);
    void toastRequested(const QString &message);

private slots:
    void onTransportConnected();
    void onTransportDisconnected();
    void onDataReceived(const QByteArray &data);

private:
    void setStatus(const QString &status);
    void ensureTransport();
    void syncBluetoothPickFromTransport();
    void processIncoming(const QByteArray &chunk);

    TransportKind m_kind = TransportKind::Bluetooth;
    QString m_status;
    bool m_connected = false;

    QString m_deviceName;
    QString m_macAddress;
    QString m_usbPort;
    QString m_wifiHost;
    int m_wifiPort = 9000;

    std::unique_ptr<RzdEmulatorTransport> m_emulator;
    std::unique_ptr<BluetoothTransport> m_bluetooth;
    std::unique_ptr<UsbSerialTransport> m_usb;
    std::unique_ptr<WifiTransport> m_wifi;
    ITransport *m_active = nullptr;

    JsonMeasurementParser *m_parser = nullptr;
};
