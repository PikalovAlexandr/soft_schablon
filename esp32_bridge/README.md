# ESP32 мост Wi-Fi + BLE (RZD PTA)

Прошивка для **ESP32-WROOM-32-E**: прозрачный мост **UART GD32 ↔ Wi-Fi TCP** и **BLE Nordic UART**.

## Схема

```
GD32 (PA9 TX / PA10 RX, 115200)  ←UART→  ESP32  ←Wi-Fi TCP :9000→  телефон
                                              ←BLE NUS────────→  телефон
```

## Wi-Fi

| Параметр | Значение |
|----------|----------|
| SSID | `RZD-PTA` |
| IP ESP32 | `192.168.4.1` |
| TCP порт | `9000` |

В приложении: вкладка **Wi-Fi**, `192.168.4.1:9000`.

## Bluetooth (BLE)

| Параметр | Значение |
|----------|----------|
| Имя | `RZD-PTA` |
| Сервис | Nordic UART `6E400001-B5A3-F393-E0A9-E50E24DCCA9E` |
| RX (телефон → прибор) | `6E400002-...` |
| TX (прибор → телефон) | `6E400003-...` (notify) |

В приложении: вкладка **Bluetooth**, сканирование → выбрать `RZD-PTA` → подключить.

Совместимо с `BluetoothTransport` в `schablon-rzd_rosa` (тот же NUS, что у ESP32/NimBLE).

## UART (по умолчанию)

| Сигнал | ESP32 GPIO |
|--------|------------|
| RX ← GD32 TX (PA9) | GPIO3 |
| TX → GD32 RX (PA10) | GPIO1 |

Альтернатива: `pio run -e esp32dev_uart2` (GPIO16/17).

## Сборка и прошивка

```bash
cd soft_schablon/esp32_bridge
pio run -e esp32dev
pio run -e esp32dev -t upload
pio device monitor
```

## Протокол

JSON-строки с GD32 каждые 50 мс:

```json
{"ktr_mm":45.0,"bat":72.5,"ax":1.2,"ay":-0.5,"az":90.1}
```

ESP32 пересылает байты UART на все TCP-клиенты и в BLE notify (пакетами до `\n`). Команды с телефона (TCP/BLE → UART) пробрасываются на GD32.

## Отладка

USB Serial ESP32 (115200): статус Wi-Fi AP, TCP и BLE подключений.
