#include "transport/BluetoothTransport.h"

#include <QDebug>
#include <QEventLoop>
#include <QTimer>

#if defined(Q_OS_WIN)
#define MIRSH_BT_WIN 1
#else
#define MIRSH_BT_WIN 0
#endif

#ifdef RZD_HAS_BLUETOOTH
#include <QBluetoothAddress>
#include <QBluetoothDeviceDiscoveryAgent>
#include <QBluetoothLocalDevice>
#include <QBluetoothUuid>
#include <QLowEnergyCharacteristic>
#include <QLowEnergyController>
#include <QLowEnergyDescriptor>
#include <QLowEnergyService>
#endif

namespace {

#ifdef RZD_HAS_BLUETOOTH
QString deviceIdentity(const QBluetoothDeviceInfo &info)
{
    if (!info.address().isNull())
        return info.address().toString();
    if (!info.deviceUuid().isNull())
        return info.deviceUuid().toString();
    return QString();
}

QString formatDeviceLabel(const QBluetoothDeviceInfo &info)
{
    const QString name = info.name().trimmed();
    const QString id = deviceIdentity(info);
    if (!name.isEmpty())
        return name + QLatin1String(" (") + id + QLatin1Char(')');
    return id;
}

bool sameBluetoothDevice(const QBluetoothDeviceInfo &a, const QBluetoothDeviceInfo &b)
{
    if (!a.address().isNull() && !b.address().isNull())
        return a.address() == b.address();
    if (!a.deviceUuid().isNull() && !b.deviceUuid().isNull())
        return a.deviceUuid() == b.deviceUuid();
    return false;
}

bool hasWritableProperty(const QLowEnergyCharacteristic &c)
{
    const auto props = c.properties();
    return props.testFlag(QLowEnergyCharacteristic::Write)
           || props.testFlag(QLowEnergyCharacteristic::WriteNoResponse);
}

QString addressTypeLabel(QLowEnergyController::RemoteAddressType t)
{
    return t == QLowEnergyController::RandomAddress ? QStringLiteral("random")
                                                    : QStringLiteral("public");
}

QString normalizeMacInput(QString mac)
{
    mac = mac.trimmed().remove(QLatin1Char(' ')).remove(QLatin1Char('-')).toUpper();
    if (mac.size() == 12) {
        QString formatted;
        formatted.reserve(17);
        for (int i = 0; i < mac.size(); i += 2) {
            if (i > 0)
                formatted += QLatin1Char(':');
            formatted += mac.mid(i, 2);
        }
        return formatted;
    }
    return mac;
}

QBluetoothDeviceInfo makeBleDeviceInfo(const QBluetoothAddress &addr, const QString &name)
{
    QBluetoothDeviceInfo info(addr, name, 0);
    info.setCoreConfigurations(QBluetoothDeviceInfo::LowEnergyCoreConfiguration);
    return info;
}

QBluetoothDeviceInfo makeBleDeviceInfo(const QBluetoothUuid &uuid, const QString &name)
{
    QBluetoothDeviceInfo info(uuid, name, 0);
    info.setCoreConfigurations(QBluetoothDeviceInfo::LowEnergyCoreConfiguration);
    return info;
}
#endif

} // namespace

bool BluetoothTransport::isCompiledIn()
{
#ifdef RZD_HAS_BLUETOOTH
    return true;
#else
    return false;
#endif
}

BluetoothTransport::BluetoothTransport(QObject *parent)
    : ITransport(parent)
{
#ifdef RZD_HAS_BLUETOOTH
    m_agent = new QBluetoothDeviceDiscoveryAgent(this);
    m_agent->setLowEnergyDiscoveryTimeout(MIRSH_BT_WIN ? 20000 : 12000);
    qDebug() << "BLE discovery methods" << m_agent->supportedDiscoveryMethods();
    connect(m_agent, &QBluetoothDeviceDiscoveryAgent::deviceDiscovered, this,
            [this](const QBluetoothDeviceInfo &info) {
                qDebug() << "BLE scan raw:" << info.name()
                         << "addr" << info.address().toString()
                         << "uuid" << info.deviceUuid().toString()
                         << "cfg" << info.coreConfigurations();
                if (!acceptScannedDevice(info))
                    return;
                addScannedDevice(info);
            });
    connect(m_agent, &QBluetoothDeviceDiscoveryAgent::finished, this,
            &BluetoothTransport::finishScanPhase);
    connect(m_agent, &QBluetoothDeviceDiscoveryAgent::canceled, this,
            &BluetoothTransport::finishScanPhase);
    connect(m_agent,
            QOverload<QBluetoothDeviceDiscoveryAgent::Error>::of(
                &QBluetoothDeviceDiscoveryAgent::error),
            this,
            [this](QBluetoothDeviceDiscoveryAgent::Error e) {
                qWarning() << "BLE scan error" << e << m_agent->errorString();
                finishScanPhase();
            });
#endif
}

BluetoothTransport::~BluetoothTransport()
{
    stopScan();
    disconnectDevice();
}

QString BluetoothTransport::deviceName() const { return m_deviceName; }
void BluetoothTransport::setDeviceName(const QString &name) { m_deviceName = name; }
QString BluetoothTransport::macAddress() const { return m_macAddress; }
void BluetoothTransport::setMacAddress(const QString &mac)
{
    m_macAddress = mac;
    m_hasPickedDevice = false;
}

QString BluetoothTransport::adapterStatus() const
{
#ifndef RZD_HAS_BLUETOOTH
    return QString::fromUtf8(
        u8"Qt Bluetooth не установлен. sudo apt install qtconnectivity5-dev, пересоберите.");
#else
    QBluetoothLocalDevice local;
    QString base;
    if (!local.isValid()) {
        return QString::fromUtf8(
            u8"Адаптер Bluetooth не найден. В виртуальной машине подключите USB BT-донгл к гостевой ОС "
            u8"(VirtualBox/VMware: USB passthrough).");
    }

    switch (local.hostMode()) {
    case QBluetoothLocalDevice::HostPoweredOff:
        return QString::fromUtf8(u8"Адаптер Bluetooth выключен (включите в настройках ОС)");
    case QBluetoothLocalDevice::HostConnectable:
    case QBluetoothLocalDevice::HostDiscoverable:
#if MIRSH_BT_WIN
#if defined(MIRSH_BT_WIN32_BACKEND)
        base = QString::fromUtf8(
            u8"Сборка MinGW: Qt не умеет активный BLE-скан как «Параметры → Bluetooth». "
            u8"Несопряжённый COM113 в списке Windows при поиске здесь не появится. "
            u8"Для BLE нужна сборка MSVC (WinRT), либо USB. "
            u8"Включите геолокацию; в VM — USB BT-донгл в гостевую ОС.");
#else
        base = QString::fromUtf8(
            u8"Windows (MSVC/WinRT): сначала сопрягите COM113 в Параметры → Bluetooth, "
            u8"затем Сканировать → COM113 → Подключить. Включите геолокацию.");
#endif
#else
        base = QString::fromUtf8(
            u8"Сканировать → COM113 → Подключить. Сопряжение только в bluetoothctl (pair+trust). "
            u8"Перед подключением: bluetoothctl disconnect <MAC>");
#endif
        break;
    default:
        base = QString::fromUtf8(u8"Состояние адаптера неизвестно");
        break;
    }
    return base;
#endif
}

QStringList BluetoothTransport::pairedDevices() const
{
    return scanResultLabels();
}

QStringList BluetoothTransport::scanResultLabels() const
{
#ifdef RZD_HAS_BLUETOOTH
    QStringList out;
    for (const auto &d : m_scannedDevices)
        out << formatDeviceLabel(d);
    return out;
#else
    return {};
#endif
}

void BluetoothTransport::finishScanPhase()
{
#ifdef RZD_HAS_BLUETOOTH
    if (m_winClassicScanPending) {
        m_winClassicScanPending = false;
        qDebug() << "BLE Win: classic scan phase...";
        m_agent->start(QBluetoothDeviceDiscoveryAgent::ClassicMethod);
        return;
    }
    enrichScanFromWindows();
    autoPickKnownMeter();
#if MIRSH_BT_WIN && defined(MIRSH_BT_WIN32_BACKEND)
    if (m_scannedDevices.isEmpty()) {
        qWarning() << "BLE Win32: scan empty — Qt MinGW lists only devices registered in "
                      "Windows device manager, not live BLE advertisers (use MSVC build)";
    }
#endif
    emit scanFinished();
#endif
}

void BluetoothTransport::startScan()
{
#ifdef RZD_HAS_BLUETOOTH
    if (!m_agent)
        return;
    m_scannedDevices.clear();
    m_hasPickedDevice = false;
    m_winClassicScanPending = MIRSH_BT_WIN;
    emit scanResultsChanged();
    if (m_agent->isActive())
        m_agent->stop();
    const auto methods = m_agent->supportedDiscoveryMethods();
    if (methods & QBluetoothDeviceDiscoveryAgent::LowEnergyMethod) {
        m_agent->start(QBluetoothDeviceDiscoveryAgent::LowEnergyMethod);
    } else if (methods & QBluetoothDeviceDiscoveryAgent::ClassicMethod) {
        m_winClassicScanPending = false;
        m_agent->start(QBluetoothDeviceDiscoveryAgent::ClassicMethod);
    } else {
        qWarning() << "BLE: no supported discovery methods" << methods;
        enrichScanFromWindows();
        emit scanFinished();
    }
#endif
}

void BluetoothTransport::stopScan()
{
#ifdef RZD_HAS_BLUETOOTH
    if (m_agent && m_agent->isActive())
        m_agent->stop();
#endif
}

void BluetoothTransport::abortInFlightConnect()
{
#ifdef RZD_HAS_BLUETOOTH
    stopScan();
    if (!m_connectBusy && !m_connecting)
        return;
    m_abortConnect = true;
    if (m_controller)
        teardownController();
    m_connecting = false;
    m_notifyReady = false;
#endif
}

bool BluetoothTransport::isScanning() const
{
#ifdef RZD_HAS_BLUETOOTH
    return m_agent && m_agent->isActive();
#else
    return false;
#endif
}

bool BluetoothTransport::acceptScannedDevice(const QBluetoothDeviceInfo &info) const
{
    if (!info.isValid())
        return false;
    if (info.address().isNull() && info.deviceUuid().isNull())
        return false;
#if MIRSH_BT_WIN
    const auto cfg = info.coreConfigurations();
    if (cfg == QBluetoothDeviceInfo::BaseRateCoreConfiguration)
        return false;
    return true;
#else
    return info.coreConfigurations() & QBluetoothDeviceInfo::LowEnergyCoreConfiguration;
#endif
}

void BluetoothTransport::addScannedDevice(const QBluetoothDeviceInfo &info)
{
    for (const auto &d : m_scannedDevices) {
        if (sameBluetoothDevice(d, info))
            return;
    }
    m_scannedDevices.append(info);
    emit scanResultsChanged();
    qDebug() << "BLE scan:" << formatDeviceLabel(info) << "cfg" << info.coreConfigurations();
}

void BluetoothTransport::enrichScanFromWindows()
{
#if MIRSH_BT_WIN
    QBluetoothLocalDevice local;
    if (!local.isValid())
        return;
    for (const QBluetoothAddress &addr : local.connectedDevices()) {
        if (acceptScannedDevice(makeBleDeviceInfo(addr, QString())))
            addScannedDevice(makeBleDeviceInfo(addr, QString()));
    }
#endif
}

void BluetoothTransport::autoPickKnownMeter()
{
    static const QStringList hints = {
        QStringLiteral("RZD"), QStringLiteral("PTA"), QStringLiteral("COM113"),
        QStringLiteral("MIR"), QStringLiteral("JDY")};
    for (int i = 0; i < m_scannedDevices.size(); ++i) {
        const QString name = m_scannedDevices.at(i).name();
        for (const QString &hint : hints) {
            if (name.contains(hint, Qt::CaseInsensitive)) {
                pickScanResult(i);
                return;
            }
        }
    }
}

void BluetoothTransport::pickScanResult(int index)
{
#ifdef RZD_HAS_BLUETOOTH
    if (index < 0 || index >= m_scannedDevices.size())
        return;
    const QBluetoothDeviceInfo next = m_scannedDevices.at(index);
    if (m_hasPickedDevice && sameBluetoothDevice(m_pickedDevice, next))
        return;
    m_pickedDevice = next;
    m_hasPickedDevice = true;
    m_macAddress = deviceIdentity(m_pickedDevice);
    m_deviceName = m_pickedDevice.name();
    qDebug() << "BLE picked" << formatDeviceLabel(m_pickedDevice);
#endif
}

QString BluetoothTransport::name() const
{
    if (!m_deviceName.isEmpty())
        return m_deviceName;
    if (!m_macAddress.isEmpty())
        return m_macAddress;
    return QStringLiteral("Bluetooth");
}

#ifdef RZD_HAS_BLUETOOTH
QBluetoothDeviceInfo BluetoothTransport::deviceInfoForConnect() const
{
    if (m_hasPickedDevice && m_pickedDevice.isValid())
        return m_pickedDevice;

    QString mac = normalizeMacInput(m_macAddress);
    for (const auto &d : m_scannedDevices) {
        if (d.address().toString().compare(mac, Qt::CaseInsensitive) == 0)
            return d;
        if (d.deviceUuid().toString().compare(mac, Qt::CaseInsensitive) == 0)
            return d;
    }
    const QBluetoothAddress addr(mac);
    if (!addr.isNull())
        return makeBleDeviceInfo(addr, m_deviceName);
    const QBluetoothUuid devUuid(mac);
    if (!devUuid.isNull())
        return makeBleDeviceInfo(devUuid, m_deviceName);
    return QBluetoothDeviceInfo();
}

void BluetoothTransport::teardownController()
{
    m_writePending = false;
    m_writeQueue.clear();
    m_readChar = QLowEnergyCharacteristic();
    m_writeChar = QLowEnergyCharacteristic();
    if (m_service) {
        m_service->disconnect(this);
        delete m_service;
        m_service = nullptr;
    }
    if (!m_controller)
        return;

    QLowEnergyController *ctrl = m_controller;
    m_controller = nullptr;
    ctrl->disconnect(this);

    if (ctrl->state() != QLowEnergyController::UnconnectedState
        && ctrl->state() != QLowEnergyController::ClosingState) {
        QEventLoop loop;
        QTimer timer;
        timer.setSingleShot(true);
        QObject::connect(ctrl, &QLowEnergyController::disconnected, &loop, &QEventLoop::quit);
        QObject::connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);
        ctrl->disconnectFromDevice();
        timer.start(5000);
        loop.exec();
    }
    ctrl->deleteLater();
}

void BluetoothTransport::resetConnection()
{
    m_notifyReady = false;
    m_connecting = false;
    teardownController();
    m_connected = false;
}

QList<BluetoothTransport::BleUartProfile> BluetoothTransport::knownProfiles()
{
    // Порядок как в Android SerialSocket; JDY-23 (COM113) — CC254x FFE0/FFE1 (см. firmware bluetooth.c)
    return {
        {QBluetoothUuid(QStringLiteral("0000ffe0-0000-1000-8000-00805f9b34fb")),
         QBluetoothUuid(QStringLiteral("0000ffe1-0000-1000-8000-00805f9b34fb")),
         QBluetoothUuid(QStringLiteral("0000ffe1-0000-1000-8000-00805f9b34fb"))},
        {QBluetoothUuid(QStringLiteral("49535343-FE7D-4AE5-8FA9-9FAFD205E455")),
         QBluetoothUuid(QStringLiteral("49535343-1E4D-4BD9-BA61-23C647249616")),
         QBluetoothUuid(QStringLiteral("49535343-8841-43F4-A8D4-ECBE34729BB3"))},
        {QBluetoothUuid(QStringLiteral("6e400001-b5a3-f393-e0a9-e50e24dcca9e")),
         QBluetoothUuid(QStringLiteral("6e400003-b5a3-f393-e0a9-e50e24dcca9e")),
         QBluetoothUuid(QStringLiteral("6e400002-b5a3-f393-e0a9-e50e24dcca9e"))},
    };
}

QString BluetoothTransport::pairingHint(const QBluetoothAddress &addr) const
{
    const QString mac = addr.toString();
#if MIRSH_BT_WIN
#if defined(MIRSH_BT_WIN32_BACKEND)
    return QString::fromUtf8(
               u8"\n\nСборка MinGW: подключение по MAC не работает, пока Windows не "
                 u8"зарегистрировала прибор (обычно после сопряжения). "
                 u8"Несопряжённый COM113, видимый только при поиске в Параметрах, "
                 u8"Qt здесь не увидит. Нужна сборка MSVC (WinRT) или USB-кабель.");
#else
    return QString::fromUtf8(
               u8"\n\nWindows: сопрягите COM113 в Параметры → Bluetooth, "
                 u8"затем Сканировать → Подключить. MAC: ")
           + mac;
#endif
#else
    return QString::fromUtf8(
               u8"\n\nПроверьте в терминале:\n"
               u8"bluetoothctl disconnect ") + mac
           + QString::fromUtf8(u8"\nbluetoothctl pair ") + mac
           + QString::fromUtf8(u8"\nbluetoothctl trust ") + mac
           + QString::fromUtf8(
                 u8"\n(сопряжение в приложении не используется — только GATT)");
#endif
}

bool BluetoothTransport::ensureWindowsPairing(const QBluetoothAddress &addr, QString *errorOut)
{
#if MIRSH_BT_WIN
    QBluetoothLocalDevice local;
    if (!local.isValid()) {
        if (errorOut) {
            *errorOut = QString::fromUtf8(
                u8"Bluetooth-адаптер не найден. В VM подключите USB BT-донгл к Windows.");
        }
        return false;
    }

    const auto status = local.pairingStatus(addr);
    qDebug() << "BLE Win pairingStatus" << addr.toString() << status;
    if (status == QBluetoothLocalDevice::Paired
        || status == QBluetoothLocalDevice::AuthorizedPaired)
        return true;

    if (errorOut) {
        *errorOut = QString::fromUtf8(
            u8"COM113 не сопряжён в Windows.\n"
            u8"Параметры → Bluetooth → добавьте/выберите COM113 и дождитесь «Сопряжено».\n"
            u8"Затем снова нажмите Подключить в приложении.");
    }
    qWarning() << "BLE Win: device not paired — pair in Windows Settings first";
    return false;
#else
    Q_UNUSED(addr)
    Q_UNUSED(errorOut)
    return true;
#endif
}

bool BluetoothTransport::attemptBleConnect(const QBluetoothDeviceInfo &device, QString *errorOut)
{
    QString lastErr;
#if MIRSH_BT_WIN
    // WinRT: connect by scan record first (bare MAC often misses GATT notify).
    if (connectBleLinkWin(device, &lastErr))
        return true;
#endif
    const QList<QLowEnergyController::RemoteAddressType> addrTypes = {
        QLowEnergyController::RandomAddress,
        QLowEnergyController::PublicAddress,
    };
    for (const auto addrType : addrTypes) {
        if (connectBleLink(device, addrType, &lastErr))
            return true;
    }
#if MIRSH_BT_WIN
    if (!device.address().isNull() && connectBleLinkByAddress(device.address(), &lastErr))
        return true;
#endif
    if (errorOut)
        *errorOut = lastErr;
    return false;
}

bool BluetoothTransport::waitForBleLink(QString *errorOut, const QString &viaLabel)
{
    QEventLoop loop;
    QTimer timer;
    timer.setSingleShot(true);
    bool connected = false;
    QString linkError;

    const auto finish = [&](bool success) {
        if (m_abortConnect)
            success = false;
        connected = success;
        loop.quit();
    };

    connect(m_controller, &QLowEnergyController::stateChanged, &loop,
            [&](QLowEnergyController::ControllerState state) {
                if (m_abortConnect) {
                    finish(false);
                    return;
                }
                qDebug() << "BLE state" << state << viaLabel;
                if (state == QLowEnergyController::ConnectedState)
                    finish(true);
                if (state == QLowEnergyController::UnconnectedState && m_controller
                    && m_controller->error() != QLowEnergyController::NoError)
                    finish(false);
            });
    connect(m_controller,
            QOverload<QLowEnergyController::Error>::of(&QLowEnergyController::error),
            &loop,
            [&](QLowEnergyController::Error err) {
                linkError = m_controller ? m_controller->errorString() : QString();
                qWarning() << "BLE link error" << err << linkError << viaLabel;
                finish(false);
            });
    connect(&timer, &QTimer::timeout, &loop, [&]() { finish(false); });
    timer.start(30000);
    loop.exec();

    m_connecting = false;

    if (m_abortConnect) {
        if (errorOut)
            *errorOut = QString::fromUtf8(u8"Подключение прервано");
        teardownController();
        return false;
    }

    if (connected && m_controller
        && m_controller->state() == QLowEnergyController::ConnectedState) {
        qDebug() << "BLE link ok" << viaLabel;
        return true;
    }

    if (errorOut) {
        *errorOut = linkError.isEmpty()
                        ? QString::fromUtf8(u8"Нет соединения BLE (") + viaLabel
                              + QLatin1Char(')')
                        : linkError + QLatin1String(" (") + viaLabel + QLatin1Char(')');
    }
    teardownController();
    return false;
}

bool BluetoothTransport::connectBleLinkByAddress(const QBluetoothAddress &address, QString *errorOut)
{
    teardownController();
    m_connecting = true;

    const QBluetoothDeviceInfo device = makeBleDeviceInfo(address, QString());
    m_controller = QLowEnergyController::createCentral(device, this);
    m_controller->setRemoteAddressType(QLowEnergyController::RandomAddress);
    qDebug() << "BLE Win connect by address" << address.toString();
    m_controller->connectToDevice();
    return waitForBleLink(errorOut, QStringLiteral("win-address"));
}

bool BluetoothTransport::connectBleLinkWin(const QBluetoothDeviceInfo &device, QString *errorOut)
{
    teardownController();
    m_connecting = true;

    m_controller = QLowEnergyController::createCentral(device, this);
    m_controller->setRemoteAddressType(QLowEnergyController::RandomAddress);
    qDebug() << "BLE Win connect by device" << formatDeviceLabel(device);
    m_controller->connectToDevice();
    return waitForBleLink(errorOut, QStringLiteral("win-device"));
}

bool BluetoothTransport::connectBleLink(const QBluetoothDeviceInfo &device,
                                        QLowEnergyController::RemoteAddressType addrType,
                                        QString *errorOut)
{
    teardownController();
    m_connecting = true;

    m_controller = QLowEnergyController::createCentral(device, this);
    m_controller->setRemoteAddressType(addrType);
    qDebug() << "BLE connect" << device.address().toString() << addressTypeLabel(addrType);
    m_controller->connectToDevice();
    return waitForBleLink(errorOut, addressTypeLabel(addrType));
}

bool BluetoothTransport::configureUartService(const BleUartProfile &chosen)
{
    if (!m_service)
        return false;

    const QBluetoothUuid readUuid = chosen.readUuid;
    const QBluetoothUuid writeUuid = chosen.writeUuid;

    connect(m_service, &QLowEnergyService::stateChanged, this,
            [this, readUuid, writeUuid](QLowEnergyService::ServiceState st) {
                if (st != QLowEnergyService::ServiceDiscovered)
                    return;
                m_readChar = m_service->characteristic(readUuid);
                m_writeChar = m_service->characteristic(writeUuid);
                if (!m_writeChar.isValid() || !hasWritableProperty(m_writeChar))
                    m_writeChar = m_readChar;
            });

    connect(m_service, &QLowEnergyService::characteristicChanged, this,
            [this, readUuid](const QLowEnergyCharacteristic &c, const QByteArray &value) {
                qDebug() << "BLE RX notify" << c.uuid().toString() << value.size() << value;
                if (c.uuid() == readUuid || c.uuid() == m_writeChar.uuid())
                    emit dataReceived(value);
            });
#if !MIRSH_BT_WIN
    connect(m_service, &QLowEnergyService::characteristicRead, this,
            [this, readUuid](const QLowEnergyCharacteristic &c, const QByteArray &value) {
                qDebug() << "BLE RX read" << c.uuid().toString() << value.size() << value;
                // Не дублируем поток: notify уже отдаёт те же данные на Linux/BlueZ.
                Q_UNUSED(c);
                Q_UNUSED(value);
                Q_UNUSED(readUuid);
            });
#endif

    connect(m_service, &QLowEnergyService::characteristicWritten, this,
            [this](const QLowEnergyCharacteristic &c, const QByteArray &) {
                if (c.uuid() == m_writeChar.uuid()) {
                    qDebug() << "BLE TX done" << c.uuid().toString();
                    flushWriteQueue();
                }
            });

    m_service->discoverDetails();

    QEventLoop loop;
    QTimer timer;
    timer.setSingleShot(true);
    connect(m_service, &QLowEnergyService::stateChanged, &loop, [&](QLowEnergyService::ServiceState st) {
        if (st == QLowEnergyService::ServiceDiscovered)
            loop.quit();
    });
    connect(m_service,
            QOverload<QLowEnergyService::ServiceError>::of(&QLowEnergyService::error),
            &loop,
            [&](QLowEnergyService::ServiceError err) {
                qWarning() << "BLE service error" << err;
                loop.quit();
            });
    connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);
    timer.start(12000);
    loop.exec();

    return m_readChar.isValid() && m_writeChar.isValid();
}

bool BluetoothTransport::tryOpenUartProfile(const BleUartProfile &profile)
{
    if (m_service) {
        delete m_service;
        m_service = nullptr;
    }
    m_readChar = QLowEnergyCharacteristic();
    m_writeChar = QLowEnergyCharacteristic();

    m_service = m_controller->createServiceObject(profile.serviceUuid, this);
    if (!m_service) {
        qDebug() << "BLE createServiceObject failed" << profile.serviceUuid.toString();
        return false;
    }

    qDebug() << "BLE open service" << profile.serviceUuid.toString();
    return configureUartService(profile);
}

bool BluetoothTransport::runServiceDiscovery(int timeoutMs)
{
    QEventLoop loop;
    QTimer timer;
    timer.setSingleShot(true);
    bool svcDone = false;

    connect(m_controller, &QLowEnergyController::discoveryFinished, &loop, [&]() {
        svcDone = true;
        loop.quit();
    });
    connect(m_controller, &QLowEnergyController::stateChanged, &loop,
            [&](QLowEnergyController::ControllerState state) {
                qDebug() << "BLE controller state" << state;
                if (state == QLowEnergyController::UnconnectedState) {
                    qWarning() << "BLE discover: link lost";
                    loop.quit();
                } else if (state == QLowEnergyController::DiscoveredState) {
                    svcDone = true;
                    loop.quit();
                }
            });
    connect(m_controller, &QLowEnergyController::serviceDiscovered, &loop,
            [&](const QBluetoothUuid &uuid) { qDebug() << "BLE serviceDiscovered" << uuid.toString(); });
    connect(m_controller,
            QOverload<QLowEnergyController::Error>::of(&QLowEnergyController::error),
            &loop,
            [&](QLowEnergyController::Error) {
                qWarning() << "BLE discover error" << m_controller->errorString();
                loop.quit();
            });
    connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);

    m_controller->discoverServices();
    timer.start(timeoutMs);
    loop.exec();
    return svcDone;
}

bool BluetoothTransport::tryKnownUartProfiles(const QList<QBluetoothUuid> &services,
                                              QString *errorOut)
{
    for (const BleUartProfile &profile : knownProfiles()) {
        if (!services.isEmpty() && !services.contains(profile.serviceUuid))
            continue;
        if (tryOpenUartProfile(profile)) {
            qDebug() << "BLE UART ready" << profile.serviceUuid.toString();
            return true;
        }
    }
    if (errorOut) {
        QStringList uuids;
        for (const auto &u : services)
            uuids << u.toString();
        *errorOut = QString::fromUtf8(u8"Не открыт UART FFE1 (JDY-23). Сервисы: ")
                    + (uuids.isEmpty() ? QString::fromUtf8(u8"нет") : uuids.join(QLatin1String(", ")));
    }
    return false;
}

bool BluetoothTransport::discoverUartProfile(QString *errorOut)
{
#if MIRSH_BT_WIN
    return discoverUartProfileWin(errorOut);
#else
    return discoverUartProfileUnix(errorOut);
#endif
}

bool BluetoothTransport::discoverUartProfileUnix(QString *errorOut)
{
    QEventLoop settle;
    QTimer::singleShot(300, &settle, &QEventLoop::quit);
    settle.exec();

    // JDY-23: сразу FFE0/FFE1 без discoverServices (BlueZ часто зависает на полном скане)
    qDebug() << "BLE opening UART direct (JDY-23 FFE0)...";
    for (const BleUartProfile &profile : knownProfiles()) {
        if (tryOpenUartProfile(profile)) {
            qDebug() << "BLE UART ready" << profile.serviceUuid.toString();
            return true;
        }
    }

    qDebug() << "BLE direct open failed, discoverServices fallback...";
    runServiceDiscovery(10000);
    return tryKnownUartProfiles(m_controller->services(), errorOut);
}

bool BluetoothTransport::discoverUartProfileWin(QString *errorOut)
{
    QList<QBluetoothUuid> services;

    for (int attempt = 0; attempt < 3; ++attempt) {
        const int settleMs = attempt == 0 ? 800 : 500;
        QEventLoop settle;
        QTimer::singleShot(settleMs, &settle, &QEventLoop::quit);
        settle.exec();

        qDebug() << "BLE Win: discoverServices..." << (attempt > 0 ? "(retry)" : "");
        runServiceDiscovery(15000);
        services = m_controller->services();
        qDebug() << "BLE Win services count" << services.size() << "attempt" << attempt;

        if (!services.isEmpty() && tryKnownUartProfiles(services, nullptr))
            return true;
    }

    qDebug() << "BLE Win: direct FFE0 fallback...";
    for (const BleUartProfile &profile : knownProfiles()) {
        if (tryOpenUartProfile(profile)) {
            qDebug() << "BLE UART ready" << profile.serviceUuid.toString();
            return true;
        }
    }

    if (errorOut) {
        QStringList uuids;
        for (const auto &u : services)
            uuids << u.toString();
        *errorOut = QString::fromUtf8(u8"Не открыт UART FFE1 (JDY-23). Сервисы: ")
                    + (uuids.isEmpty() ? QString::fromUtf8(u8"нет") : uuids.join(QLatin1String(", ")));
    }
    return false;
}

bool BluetoothTransport::enableNotifications()
{
    if (!m_service || !m_readChar.isValid())
        return false;

    const QLowEnergyDescriptor cccd =
        m_readChar.descriptor(QBluetoothUuid::DescriptorType::ClientCharacteristicConfiguration);
    if (!cccd.isValid()) {
        qWarning() << "BLE CCCD descriptor missing on" << m_readChar.uuid().toString();
        return false;
    }

    const auto props = m_readChar.properties();
    qDebug() << "BLE FFE1 props" << props << "writeChar" << m_writeChar.uuid().toString();

    QByteArray value;
    if (props.testFlag(QLowEnergyCharacteristic::Notify))
        value = QByteArray::fromHex("0100");
    else if (props.testFlag(QLowEnergyCharacteristic::Indicate))
        value = QByteArray::fromHex("0200");
    else {
        qWarning() << "BLE char has no notify/indicate";
        return false;
    }

#if MIRSH_BT_WIN
    QEventLoop settle;
    QTimer::singleShot(300, &settle, &QEventLoop::quit);
    settle.exec();
#endif

    QEventLoop loop;
    QTimer timer;
    timer.setSingleShot(true);
    bool cccdWritten = false;

    QMetaObject::Connection writtenConn = connect(
        m_service, &QLowEnergyService::descriptorWritten, &loop,
        [&](const QLowEnergyDescriptor &d, const QByteArray &written) {
            if (d.uuid()
                != QBluetoothUuid(QBluetoothUuid::DescriptorType::ClientCharacteristicConfiguration))
                return;
            qDebug() << "BLE CCCD written" << written.toHex();
            cccdWritten = true;
            loop.quit();
        });
    QMetaObject::Connection errConn = connect(
        m_service,
        QOverload<QLowEnergyService::ServiceError>::of(&QLowEnergyService::error), &loop,
        [&](QLowEnergyService::ServiceError err) {
            qWarning() << "BLE CCCD write error" << err;
            loop.quit();
        });

    qDebug() << "BLE enabling notify/indicate, CCCD" << value.toHex();
    m_service->writeDescriptor(cccd, value);
    timer.start(8000);
    loop.exec();

    disconnect(writtenConn);
    disconnect(errConn);

    if (!cccdWritten) {
        qWarning() << "BLE CCCD write timeout";
        return false;
    }

    onNotificationEnabled();
    return true;
}

void BluetoothTransport::onNotificationEnabled()
{
    if (m_notifyReady)
        return;
    m_notifyReady = true;
    m_connected = true;
    emit connected();
}

void BluetoothTransport::flushWriteQueue()
{
    if (!m_service || !m_writeChar.isValid()) {
        m_writePending = false;
        return;
    }
    m_writePending = false;
    if (m_writeQueue.isEmpty())
        return;

    const QByteArray chunk = m_writeQueue.takeFirst();
    m_writePending = true;
    QLowEnergyService::WriteMode mode = QLowEnergyService::WriteWithResponse;
    if (m_writeChar.properties().testFlag(QLowEnergyCharacteristic::WriteNoResponse))
        mode = QLowEnergyService::WriteWithoutResponse;
    qDebug() << "BLE TX" << chunk.size() << chunk;
    m_service->writeCharacteristic(m_writeChar, chunk, mode);
}
#endif

bool BluetoothTransport::connectDevice(QString *errorOut)
{
    if (m_macAddress.isEmpty() && m_deviceName.isEmpty()) {
        if (errorOut)
            *errorOut = QString::fromUtf8(u8"Укажите MAC или выберите устройство после сканирования");
        return false;
    }

#ifndef RZD_HAS_BLUETOOTH
    if (errorOut)
        *errorOut = QString::fromUtf8(u8"Нет Qt Bluetooth (qtconnectivity5-dev)");
    return false;
#else
    if (m_connectBusy) {
        if (errorOut)
            *errorOut = QString::fromUtf8(u8"Подключение уже выполняется, подождите…");
        return false;
    }
    if (m_connected && m_notifyReady && m_controller) {
        qDebug() << "BLE connectDevice: already connected, skip";
        return true;
    }
    m_connectBusy = true;
    m_abortConnect = false;
    const ConnectBusyGuard busyGuard(*this);

    stopScan();

    const QBluetoothDeviceInfo device = deviceInfoForConnect();
    if (!device.isValid()) {
        if (errorOut) {
            *errorOut = QString::fromUtf8(
                u8"Укажите MAC (AA:BB:CC:DD:EE:FF) или выберите устройство после сканирования. "
                u8"Для сопряжённого COM113: MAC в свойствах устройства в Параметры → Bluetooth.");
        }
        return false;
    }

    QBluetoothLocalDevice local;
    if (local.hostMode() == QBluetoothLocalDevice::HostPoweredOff)
        local.powerOn();

    qDebug() << "BLE connectDevice" << formatDeviceLabel(device);

#if MIRSH_BT_WIN
    if (!device.address().isNull()) {
        if (!ensureWindowsPairing(device.address(), errorOut))
            return false;
    }
    if (m_scannedDevices.isEmpty()) {
        qDebug() << "BLE Win: connecting to paired/static device" << deviceIdentity(device);
    }
#endif

    QString linkErr;
    if (!attemptBleConnect(device, &linkErr)) {
        if (errorOut) {
            const QBluetoothAddress hintAddr = device.address().isNull()
                                                   ? QBluetoothAddress(m_macAddress)
                                                   : device.address();
            *errorOut = linkErr + pairingHint(hintAddr);
        }
        return false;
    }

    qDebug() << "BLE link established, opening UART (JDY-23 FFE0)...";

    QString profileErr;
    if (!discoverUartProfile(&profileErr)) {
        if (errorOut)
            *errorOut = profileErr;
        resetConnection();
        return false;
    }

    if (!enableNotifications()) {
        if (errorOut)
            *errorOut = QString::fromUtf8(u8"Не включены уведомления BLE (indicate/notify)");
        resetConnection();
        return false;
    }

    m_connected = true;
    qDebug() << "BLE connected" << device.address().toString();
    return true;
#endif
}

void BluetoothTransport::disconnectDevice()
{
#ifdef RZD_HAS_BLUETOOTH
    resetConnection();
#endif
    m_connected = false;
    emit disconnected();
}

bool BluetoothTransport::isConnected() const
{
#ifdef RZD_HAS_BLUETOOTH
    return m_connected && m_notifyReady;
#else
    return false;
#endif
}

bool BluetoothTransport::writeData(const QByteArray &data, QString *errorOut)
{
#ifdef RZD_HAS_BLUETOOTH
    if (!m_connected || !m_service || !m_writeChar.isValid()) {
        if (errorOut)
            *errorOut = QString::fromUtf8(u8"Bluetooth: нет подключения");
        return false;
    }

    int offset = 0;
    while (offset < data.size()) {
        const int chunkLen = qMin(m_payloadSize, data.size() - offset);
        m_writeQueue.append(data.mid(offset, chunkLen));
        offset += chunkLen;
    }
    if (!m_writePending)
        flushWriteQueue();
    return true;
#else
    Q_UNUSED(data);
    if (errorOut)
        *errorOut = QString::fromUtf8(u8"Bluetooth недоступен");
    return false;
#endif
}
