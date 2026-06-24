# Шаблон РЖД — прошивка GD32VF103CBT6

Прошивка прибора РЖД на базе GD32VF103CBT6.  
Отладка на **Sipeed Longan Nano**, целевая плата — **SH_V14/SH_V15** с той же распиновкой.

## Структура

```
mcu/
├── platformio.ini          # longan_nano / rzd_target
├── boards/rzd_gd32vf103.json
├── include/
│   ├── board_pins.h        # единая карта выводов
│   └── config.h            # калибровка, тайминги
├── src/
│   ├── main.c
│   ├── board/              # delay, SPI0/SPI1
│   ├── drivers/            # ADC, SCL3300, дисплей, SD, ESP32
│   └── app/                # цикл измерений
├── openocd/
│   └── gd32vf103_rzd.cfg
└── docs/
    ├── PINOUT.md           # таблица выводов
    └── KICAD_CHECKLIST.md  # правки схемы SH_V14
```

## Быстрый старт

```bash
# PlatformIO
pip install platformio

cd soft_schablon/mcu
pio run -e longan_nano
pio run -e longan_nano -t upload
```

**Отладчик:** Sipeed USB-JTAG/TTL → SWD (PA13, PA14, GND, 3.3V, NRST).

## Документация

- [Распиновка](docs/PINOUT.md)
- [Чеклист правок KiCad](docs/KICAD_CHECKLIST.md)

## Периферия

| Устройство | Шина | Выводы |
|------------|------|--------|
| Дисплей CH1115 | SPI0 | PA5-7, PB0-2 |
| SCL3300-D01 | SPI0 | PA4-7 (CS=PA4) |
| microSD | SPI1 | PB12-15 |
| ESP32 WiFi/BT | UART0 | PA9-10, PA8 EN |
| USB Type-C | USB FS | PA11-12 |
| JTAG/SWD | — | PA13-15, PB3-4 |
