/**
 * ESP32 мост для шаблона РЖД PTA.
 *
 * GD32 USART0 (115200) <-> ESP32 UART <-> Wi-Fi TCP :9000
 *                                  <-> BLE Nordic UART (NUS)
 */

#include <Arduino.h>
#include <NimBLEDevice.h>
#include <WiFi.h>

#ifndef MCU_UART_RX
#define MCU_UART_RX 3
#endif
#ifndef MCU_UART_TX
#define MCU_UART_TX 1
#endif
#ifndef WIFI_AP_SSID
#define WIFI_AP_SSID "RZD-PTA"
#endif
#ifndef WIFI_AP_PASS
#define WIFI_AP_PASS ""
#endif
#ifndef BLE_DEVICE_NAME
#define BLE_DEVICE_NAME "RZD-PTA"
#endif
#ifndef TCP_PORT
#define TCP_PORT 9000
#endif

// Nordic UART Service (совместимо с schablon-rzd_rosa / Qt BluetoothTransport)
static const char *kNusServiceUuid = "6E400001-B5A3-F393-E0A9-E50E24DCCA9E";
static const char *kNusRxUuid = "6E400002-B5A3-F393-E0A9-E50E24DCCA9E";
static const char *kNusTxUuid = "6E400003-B5A3-F393-E0A9-E50E24DCCA9E";

static const size_t kMaxTcpClients = 4;
static const size_t kBleTxChunk = 128;
static const uint32_t kUartBaud = 115200U;

HardwareSerial McuSerial(0);
WiFiServer TcpServer(TCP_PORT);
WiFiClient TcpClients[kMaxTcpClients];

NimBLECharacteristic *g_bleTxChar = nullptr;

static void logLine(const char *msg)
{
    Serial.println(msg);
}

class BleServerCallbacks : public NimBLEServerCallbacks {
    void onConnect(NimBLEServer *server, NimBLEConnInfo &connInfo) override
    {
        Serial.printf("BLE: connected %s\n", connInfo.getAddress().toString().c_str());
        server->updateConnParams(connInfo.getConnHandle(), 24, 48, 0, 60);
    }

    void onDisconnect(NimBLEServer *server, NimBLEConnInfo &connInfo, int reason) override
    {
        Serial.printf("BLE: disconnected (%d)\n", reason);
        NimBLEDevice::startAdvertising();
    }
};

class BleRxCallbacks : public NimBLECharacteristicCallbacks {
    void onWrite(NimBLECharacteristic *characteristic, NimBLEConnInfo &connInfo) override
    {
        const std::string &value = characteristic->getValue();
        for (unsigned char byteVal : value)
            McuSerial.write(byteVal);
    }
};

static int findFreeTcpSlot()
{
    for (size_t i = 0; i < kMaxTcpClients; ++i) {
        if (!TcpClients[i] || !TcpClients[i].connected())
            return static_cast<int>(i);
    }
    return -1;
}

static void acceptTcpClients()
{
    WiFiClient incoming = TcpServer.available();
    if (!incoming)
        return;

    const int slot = findFreeTcpSlot();
    if (slot < 0) {
        incoming.stop();
        logLine("TCP: client rejected (max connections)");
        return;
    }

    TcpClients[slot] = incoming;
    logLine("TCP: client connected");
}

static void dropDisconnectedTcpClients()
{
    for (size_t i = 0; i < kMaxTcpClients; ++i) {
        if (TcpClients[i] && !TcpClients[i].connected()) {
            TcpClients[i].stop();
            logLine("TCP: client disconnected");
        }
    }
}

static void forwardTcpToMcu()
{
    for (size_t i = 0; i < kMaxTcpClients; ++i) {
        if (!TcpClients[i] || !TcpClients[i].connected())
            continue;

        while (TcpClients[i].available() > 0) {
            const int byteVal = TcpClients[i].read();
            if (byteVal < 0)
                break;
            McuSerial.write(static_cast<uint8_t>(byteVal));
        }
    }
}

static void broadcastToTcp(uint8_t byteVal)
{
    for (size_t i = 0; i < kMaxTcpClients; ++i) {
        if (TcpClients[i] && TcpClients[i].connected())
            TcpClients[i].write(byteVal);
    }
}

static void flushBleTx(uint8_t *buffer, size_t &length)
{
    if (!g_bleTxChar || length == 0)
        return;
    if (NimBLEDevice::getServer()->getConnectedCount() == 0) {
        length = 0;
        return;
    }

    g_bleTxChar->setValue(buffer, length);
    g_bleTxChar->notify();
    length = 0;
}

static void broadcastFromMcu()
{
    static uint8_t bleBuffer[kBleTxChunk];
    static size_t bleLength = 0;

    while (McuSerial.available() > 0) {
        const int byteVal = McuSerial.read();
        if (byteVal < 0)
            break;

        const uint8_t byteU8 = static_cast<uint8_t>(byteVal);
        broadcastToTcp(byteU8);

        if (bleLength < kBleTxChunk)
            bleBuffer[bleLength++] = byteU8;

        if (byteU8 == '\n' || bleLength >= kBleTxChunk)
            flushBleTx(bleBuffer, bleLength);
    }
}

static void setupWifiAp()
{
    WiFi.mode(WIFI_AP);

    const IPAddress apIp(192, 168, 4, 1);
    const IPAddress gateway(192, 168, 4, 1);
    const IPAddress netmask(255, 255, 255, 0);
    WiFi.softAPConfig(apIp, gateway, netmask);

    const bool apOk = (strlen(WIFI_AP_PASS) > 0) ? WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASS)
                                                 : WiFi.softAP(WIFI_AP_SSID);
    if (!apOk) {
        logLine("Wi-Fi AP: failed to start");
    } else {
        Serial.printf("Wi-Fi AP: %s @ %s\n", WIFI_AP_SSID, WiFi.softAPIP().toString().c_str());
    }

    TcpServer.begin();
    Serial.printf("TCP server: port %d\n", TCP_PORT);
}

static void setupBleNus()
{
    NimBLEDevice::init(BLE_DEVICE_NAME);
    NimBLEDevice::setPower(ESP_PWR_LVL_P9);

    NimBLEServer *server = NimBLEDevice::createServer();
    server->setCallbacks(new BleServerCallbacks());

    NimBLEService *service = server->createService(kNusServiceUuid);

    g_bleTxChar = service->createCharacteristic(
        kNusTxUuid,
        NIMBLE_PROPERTY::NOTIFY);

    NimBLECharacteristic *rxChar = service->createCharacteristic(
        kNusRxUuid,
        NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
    rxChar->setCallbacks(new BleRxCallbacks());

    NimBLEAdvertising *advertising = NimBLEDevice::getAdvertising();
    advertising->addServiceUUID(kNusServiceUuid);
    advertising->enableScanResponse(true);
    advertising->setName(BLE_DEVICE_NAME);
    advertising->start();

    Serial.printf("BLE NUS: %s, service %s\n", BLE_DEVICE_NAME, kNusServiceUuid);
}

void setup()
{
    Serial.begin(115200);
    delay(200);

    McuSerial.begin(kUartBaud, SERIAL_8N1, MCU_UART_RX, MCU_UART_TX);
    Serial.printf("MCU UART: %lu baud, RX=%d TX=%d\n",
                  static_cast<unsigned long>(kUartBaud), MCU_UART_RX, MCU_UART_TX);

    setupWifiAp();
    setupBleNus();
}

void loop()
{
    acceptTcpClients();
    broadcastFromMcu();
    forwardTcpToMcu();
    dropDisconnectedTcpClients();
}
