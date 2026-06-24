# soft_schablon — шаблон прибора РЖД PTA

Проект шаблона измерительного прибора для РЖД: прошивка MCU, мост ESP32, клиент ROSA/Qt.

## Состав

| Каталог | Описание |
|---------|----------|
| `mcu/` | Прошивка GD32VF103 (PlatformIO): дисплей, JSON-телеметрия, UART → ESP32 |
| `esp32_bridge/` | ESP32: Wi‑Fi AP + TCP :9000, BLE Nordic UART (NUS) |
| `schablon-rzd_rosa/` | Qt/QML клиент для ROSA Mobile и desktop |

## Быстрый старт

### MCU (Longan Nano / целевая плата)

```bash
cd mcu
pio run -e longan_nano -t upload
```

### ESP32 мост

```bash
cd esp32_bridge
pio run -e esp32dev -t upload
```

### Приложение ROSA (desktop)

```bash
cd schablon-rzd_rosa
./packaging/build-host.sh run --windowed --emulator   # debug + имитатор
cmake -B build-release -DRZD_DEBUG_BUILD=OFF
./build-release/schablon-rzd_rosa --windowed --emulator
```

## Протокол

JSON каждые 50 ms по UART / Wi‑Fi / BLE:

```json
{"ktr_mm":1524.0,"bat":78.5,"ax":1.2,"ay":-0.5,"az":91.3}
```
