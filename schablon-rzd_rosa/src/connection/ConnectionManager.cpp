#include "connection/ConnectionManager.h"

#include "core/JsonMeasurementParser.h"
#include "core/RzdBuild.h"
#include "core/RzdSerialPorts.h"

#include <QSettings>

static QString rzdTr(const char *utf8)
{
    return QString::fromUtf8(utf8);
}

static TransportKind sanitizeTransportKind(TransportKind kind)
{
    if (!rzdIsTransportAllowed(kind))
        return TransportKind::Bluetooth;
#ifndef RZD_HAS_SERIALPORT
    if (kind == TransportKind::UsbSerial)
        return TransportKind::Bluetooth;
#endif
    return kind;
}

ConnectionManager::ConnectionManager(QObject *parent)
    : QObject(parent)
    , m_parser(new JsonMeasurementParser())
{
    m_emulator = std::make_unique<RzdEmulatorTransport>();
    m_bluetooth = std::make_unique<BluetoothTransport>();
    m_usb = std::make_unique<UsbSerialTransport>();
    m_wifi = std::make_unique<WifiTransport>();

    const auto wire = [this](ITransport *t) {
        connect(t, &ITransport::connected, this, &ConnectionManager::onTransportConnected);
        connect(t, &ITransport::disconnected, this, &ConnectionManager::onTransportDisconnected);
        connect(t, &ITransport::dataReceived, this, &ConnectionManager::onDataReceived);
        connect(t, &ITransport::errorOccurred, this, [this](const QString &msg) {
            emit toastRequested(msg);
            setStatus(msg);
        });
    };
    wire(m_emulator.get());
    wire(m_bluetooth.get());
    wire(m_usb.get());
    wire(m_wifi.get());

    connect(m_bluetooth.get(), &BluetoothTransport::scanResultsChanged, this, &ConnectionManager::deviceChanged);
    connect(m_bluetooth.get(), &BluetoothTransport::scanFinished, this, [this]() {
        syncBluetoothPickFromTransport();
        emit deviceChanged();
    });

    loadSettings();
    ensureTransport();
    setStatus(rzdTr(u8"Отключено"));
}

QString ConnectionManager::connectionStatus() const { return m_status; }
bool ConnectionManager::isConnected() const { return m_connected; }
bool ConnectionManager::debugBuild() const { return rzdIsDebugBuild(); }

QString ConnectionManager::transportKindString() const
{
    return transportKindToString(m_kind);
}

void ConnectionManager::setTransportKindString(const QString &kind)
{
    const TransportKind k = sanitizeTransportKind(transportKindFromString(kind));
    if (m_kind == k)
        return;
    if (m_connected)
        disconnectDevice();
    m_kind = k;
    ensureTransport();
    saveSettings();
    emit transportKindChanged();
}

QString ConnectionManager::deviceName() const { return m_deviceName; }
void ConnectionManager::setDeviceName(const QString &name)
{
    if (m_deviceName == name) return;
    m_deviceName = name;
    m_bluetooth->setDeviceName(name);
    emit deviceChanged();
}

QString ConnectionManager::macAddress() const { return m_macAddress; }
void ConnectionManager::setMacAddress(const QString &mac)
{
    if (m_macAddress == mac) return;
    m_macAddress = mac;
    m_bluetooth->setMacAddress(mac);
    emit deviceChanged();
}

QString ConnectionManager::usbPort() const { return m_usbPort; }
void ConnectionManager::setUsbPort(const QString &port)
{
    if (m_usbPort == port) return;
    m_usbPort = port;
    m_usb->setPortName(port);
    emit deviceChanged();
}

QString ConnectionManager::wifiHost() const { return m_wifiHost; }
void ConnectionManager::setWifiHost(const QString &host)
{
    if (m_wifiHost == host) return;
    m_wifiHost = host;
    m_wifi->setHost(host);
    emit deviceChanged();
}

int ConnectionManager::wifiPort() const { return m_wifiPort; }
void ConnectionManager::setWifiPort(int port)
{
    if (m_wifiPort == port) return;
    m_wifiPort = port;
    m_wifi->setPort(port);
    emit deviceChanged();
}

void ConnectionManager::loadSettings()
{
    QSettings s;
    const QString defaultKind = transportKindToString(rzdDefaultTransportKind());
    m_kind = sanitizeTransportKind(
        transportKindFromString(s.value(QStringLiteral("transport/kind"), defaultKind).toString()));
    m_deviceName = s.value(QStringLiteral("device/name")).toString();
    m_macAddress = s.value(QStringLiteral("device/mac")).toString();
    m_usbPort = s.value(QStringLiteral("usb/port")).toString();
    m_wifiHost = s.value(QStringLiteral("wifi/host"), QStringLiteral("192.168.4.1")).toString();
    m_wifiPort = s.value(QStringLiteral("wifi/port"), 9000).toInt();
    setDeviceName(m_deviceName);
    setMacAddress(m_macAddress);
    setUsbPort(m_usbPort);
    setWifiHost(m_wifiHost);
    setWifiPort(m_wifiPort);

#ifdef RZD_HAS_SERIALPORT
    if (m_usbPort.isEmpty()) {
        const QString def = RzdSerialPorts::defaultPort();
        if (!def.isEmpty())
            setUsbPort(def);
    }
#endif
}

void ConnectionManager::saveSettings()
{
    QSettings s;
    s.setValue(QStringLiteral("transport/kind"), transportKindToString(m_kind));
    s.setValue(QStringLiteral("device/name"), m_deviceName);
    s.setValue(QStringLiteral("device/mac"), m_macAddress);
    s.setValue(QStringLiteral("usb/port"), m_usbPort);
    s.setValue(QStringLiteral("wifi/host"), m_wifiHost);
    s.setValue(QStringLiteral("wifi/port"), m_wifiPort);
}

void ConnectionManager::syncBluetoothPickFromTransport()
{
    const QString mac = m_bluetooth->macAddress();
    if (mac.isEmpty())
        return;
    m_macAddress = mac;
    m_deviceName = m_bluetooth->deviceName();
    saveSettings();
}

void ConnectionManager::ensureTransport()
{
    switch (m_kind) {
    case TransportKind::Bluetooth: m_active = m_bluetooth.get(); break;
    case TransportKind::UsbSerial:
#ifdef RZD_HAS_SERIALPORT
        m_active = m_usb.get();
#else
        m_active = m_bluetooth.get();
#endif
        break;
    case TransportKind::WiFi: m_active = m_wifi.get(); break;
    case TransportKind::Emulator:
#if RZD_DEBUG_BUILD
        m_active = m_emulator.get();
#else
        m_active = m_bluetooth.get();
#endif
        break;
    }
}

ITransport *ConnectionManager::activeTransport() const
{
    return m_active;
}

QStringList ConnectionManager::usbPortNames() const
{
    return m_usb->availablePorts();
}

void ConnectionManager::refreshUsbPorts()
{
    emit deviceChanged();
}

bool ConnectionManager::bluetoothCompiled() const
{
    return BluetoothTransport::isCompiledIn();
}

QString ConnectionManager::bluetoothAdapterHint() const
{
    return m_bluetooth->adapterStatus();
}

QStringList ConnectionManager::bluetoothScanResults() const
{
    return m_bluetooth->scanResultLabels();
}

bool ConnectionManager::bluetoothScanning() const
{
    return m_bluetooth->isScanning();
}

void ConnectionManager::startBluetoothScan()
{
    setStatus(rzdTr(u8"Сканирование BLE…"));
    m_bluetooth->startScan();
    emit deviceChanged();
}

void ConnectionManager::stopBluetoothScan()
{
    m_bluetooth->stopScan();
    emit deviceChanged();
}

void ConnectionManager::pickBluetoothScanResult(int index)
{
    m_bluetooth->pickScanResult(index);
    syncBluetoothPickFromTransport();
    emit deviceChanged();
}

bool ConnectionManager::connectDevice()
{
    ensureTransport();
    if (!m_active)
        return false;
    setStatus(rzdTr(u8"Подключение…"));
    QString err;
    if (!m_active->connectDevice(&err)) {
        setStatus(err.isEmpty() ? rzdTr(u8"Ошибка подключения") : err);
        return false;
    }
    if (!m_connected && m_active->isConnected())
        onTransportConnected();
    return true;
}

void ConnectionManager::disconnectDevice()
{
    if (m_active)
        m_active->disconnectDevice();
    m_connected = false;
    setStatus(rzdTr(u8"Отключено"));
    emit connectedChanged();
}

void ConnectionManager::onTransportConnected()
{
    m_connected = true;
    setStatus(rzdTr(u8"Подключено: ") + (m_active ? m_active->name() : QString()));
    emit connectedChanged();
}

void ConnectionManager::onTransportDisconnected()
{
    m_connected = false;
    setStatus(rzdTr(u8"Отключено"));
    emit connectedChanged();
}

void ConnectionManager::onDataReceived(const QByteArray &data)
{
    processIncoming(data);
}

void ConnectionManager::setStatus(const QString &status)
{
    if (m_status == status)
        return;
    m_status = status;
    emit connectionStatusChanged();
}

void ConnectionManager::processIncoming(const QByteArray &chunk)
{
    m_parser->append(chunk);
    for (;;) {
        const RzdMeasurement m = m_parser->takeNext();
        if (!m.valid)
            break;
        emit measurementReceived(m.ktr_mm, m.bat_pct, m.ax, m.ay, m.az);
    }
}
