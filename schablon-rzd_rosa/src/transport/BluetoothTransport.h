#pragma once



#include "transport/ITransport.h"



#include <QStringList>



#ifdef RZD_HAS_BLUETOOTH

#include <QBluetoothDeviceDiscoveryAgent>

#include <QBluetoothDeviceInfo>

#include <QBluetoothUuid>

#include <QLowEnergyCharacteristic>

#include <QLowEnergyController>

#include <QLowEnergyService>

#include <QList>

#endif



class BluetoothTransport : public ITransport

{

    Q_OBJECT

public:

    explicit BluetoothTransport(QObject *parent = nullptr);

    ~BluetoothTransport() override;



    static bool isCompiledIn();



    QString deviceName() const;

    void setDeviceName(const QString &name);

    QString macAddress() const;

    void setMacAddress(const QString &mac);



    Q_INVOKABLE QStringList pairedDevices() const;

    Q_INVOKABLE QStringList scanResultLabels() const;

    Q_INVOKABLE void startScan();

    Q_INVOKABLE void stopScan();

    Q_INVOKABLE bool isScanning() const;

    Q_INVOKABLE QString adapterStatus() const;

    Q_INVOKABLE void pickScanResult(int index);

    /** Stop scan and tear down an in-flight BLE connect (safe when leaving connection UI). */
    void abortInFlightConnect();

    QString name() const override;

    bool connectDevice(QString *errorOut = nullptr) override;

    void disconnectDevice() override;

    bool isConnected() const override;

    bool writeData(const QByteArray &data, QString *errorOut = nullptr) override;



signals:

    void scanResultsChanged();

    void scanFinished();



private:

#ifdef RZD_HAS_BLUETOOTH

    class ConnectBusyGuard {

    public:

        explicit ConnectBusyGuard(BluetoothTransport &owner) : m_owner(owner) {}

        ~ConnectBusyGuard() { m_owner.m_connectBusy = false; }



    private:

        BluetoothTransport &m_owner;

    };



    struct BleUartProfile {

        QBluetoothUuid serviceUuid;

        QBluetoothUuid readUuid;

        QBluetoothUuid writeUuid;

    };



    QString pairingHint(const QBluetoothAddress &addr) const;

    bool ensureWindowsPairing(const QBluetoothAddress &addr, QString *errorOut);

    bool attemptBleConnect(const QBluetoothDeviceInfo &device, QString *errorOut);

    bool connectBleLink(const QBluetoothDeviceInfo &device,

                        QLowEnergyController::RemoteAddressType addrType,

                        QString *errorOut);

    bool connectBleLinkWin(const QBluetoothDeviceInfo &device, QString *errorOut);

    bool connectBleLinkByAddress(const QBluetoothAddress &address, QString *errorOut);

    bool waitForBleLink(QString *errorOut, const QString &viaLabel);

    void finishScanPhase();

    bool discoverUartProfile(QString *errorOut);

    bool discoverUartProfileUnix(QString *errorOut);

    bool discoverUartProfileWin(QString *errorOut);

    bool runServiceDiscovery(int timeoutMs);

    bool tryKnownUartProfiles(const QList<QBluetoothUuid> &services, QString *errorOut);

    bool acceptScannedDevice(const QBluetoothDeviceInfo &info) const;

    void addScannedDevice(const QBluetoothDeviceInfo &info);

    void enrichScanFromWindows();

    void autoPickKnownMeter();

    bool tryOpenUartProfile(const BleUartProfile &profile);

    bool configureUartService(const BleUartProfile &chosen);

    void teardownController();

    void resetConnection();

    bool enableNotifications();

    void onNotificationEnabled();

    void flushWriteQueue();

    static QList<BleUartProfile> knownProfiles();

    QBluetoothDeviceInfo deviceInfoForConnect() const;



    QLowEnergyController *m_controller = nullptr;

    QLowEnergyService *m_service = nullptr;

    QBluetoothDeviceDiscoveryAgent *m_agent = nullptr;

    QLowEnergyCharacteristic m_readChar;

    QLowEnergyCharacteristic m_writeChar;

    int m_payloadSize = 20;

    bool m_notifyReady = false;

    bool m_connecting = false;

    bool m_connectBusy = false;
    bool m_abortConnect = false;

    QList<QBluetoothDeviceInfo> m_scannedDevices;

    QBluetoothDeviceInfo m_pickedDevice;

    bool m_hasPickedDevice = false;

    bool m_winClassicScanPending = false;

    QList<QByteArray> m_writeQueue;

    bool m_writePending = false;

#endif



    QString m_deviceName;

    QString m_macAddress;

    bool m_connected = false;

};


