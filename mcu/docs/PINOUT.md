# Распиновка GD32VF103CBT6 — Шаблон РЖД

**Эталон:** Sipeed Longan Nano  
**Источник в прошивке:** `include/board_pins.h`  
**Схема:** SH_V14 → SH_V15 (см. `KICAD_CHECKLIST.md`)

---

## Сводная таблица

| Функция | Сигнал | MCU | LQFP | Longan | Примечание |
|---------|--------|-----|------|--------|------------|
| **SPI0** | SCK | PA5 | 15 | TFT SCL | Общая шина |
| | MISO | PA6 | 16 | — | SCL3300 |
| | MOSI | PA7 | 17 | TFT SDA | |
| **Дисплей** | CS | PB2 | 20 | TFT CS | CH1115, P1 |
| | DC | PB0 | 18 | TFT RS | |
| | RST | PB1 | 19 | TFT RST | |
| **SCL3300** | CS | PA4 | 14 | свободен | |
| **SPI1 / SD** | CS | PB12 | 25 | TF CS | |
| | SCK | PB13 | 26 | TF CLK | |
| | MISO | PB14 | 27 | TF MISO | |
| | MOSI | PB15 | 28 | TF MOSI | |
| **ADC** | Батарея | PA0 | 10 | A0 | ADC0 |
| | KTR 4–20 мА | PA1 | 11 | LED* | ADC1 |
| **ESP32** | TX | PA9 | 30 | UART TX | → ESP RX |
| | RX | PA10 | 31 | UART RX | ← ESP TX |
| | EN | PA8 | 29 | BOOT | reset ESP32 |
| | IO0 | PB10 | 21 | — | boot ESP32 |
| | STAT | PB6 | 42 | I2C SCL | WiFi ready |
| | PWRC | PB7 | 43 | I2C SDA | power ctrl |
| **USB-C** | D− | PA11 | 32 | USB D− | |
| | D+ | PA12 | 33 | USB D+ | |
| **SWD** | SWDIO | PA13 | 34 | JTMS | не GPIO |
| | SWCLK | PA14 | 37 | JTCK | не GPIO |
| **JTAG** | TDI | PA15 | 38 | JTDI | |
| | TDO | PB3 | 39 | JTDO | |
| | nTRST | PB4 | 40 | JTAG RST | не ESP! |
| **Reset** | NRST | NRST | 7 | RESET | |
| **BOOT** | BOOT0 | PB8 | 44 | — | pull-down |
| | BOOT1 | PB2 | 20 | = DISP CS | pull-up |

\* На Longan PA1 — зелёный LED; для ADC KTR на отладочной плате можно временно использовать PA3.

---

## Диаграмма периферии

```
                    ┌─────────────────────────────────┐
                    │        GD32VF103CBT6            │
                    │                                 │
   KTR 4-20mA ──────┤ PA0 (ADC0)  Батарея            │
   Батарея ─────────┤ PA1 (ADC1)  KTR                 │
                    │                                 │
   ┌─ SPI0 ─────────┤ PA5 SCK, PA6 MISO, PA7 MOSI    │
   │  CS_DISP=PB2   │ PB0 DC, PB1 RST                │
   │  CS_SCL=PA4    │                                 │
   │                │                                 │
   ├─ SPI1 ─────────┤ PB12-15  microSD               │
   │                │                                 │
   ├─ USART0 ───────┤ PA9/PA10  ESP32 UART           │
   │                │ PA8 EN, PB6 STAT, PB7 PWRC     │
   │                │                                 │
   ├─ USB FS ───────┤ PA11/PA12  Type-C              │
   │                │                                 │
   └─ SWD/JTAG ─────┤ PA13/14 SWD, PA15/PB3/PB4 JTAG│
                    └─────────────────────────────────┘
```

---

## Разъёмы целевой платы

| Ref | Тип | Назначение |
|-----|-----|------------|
| X2 → X_DBG | 2×5 pin 1.27 mm | JTAG/SWD |
| X3 (P1) | PLS-07 | Дисплей CH1115 |
| — | microSD | Лог + firmware.bin |
| — | USB Type-C | ПЭВМ + зарядка АКБ |
| X1, X6 | PW10 | Датчики / питание (существующие) |

---

## Сборка и прошивка

```bash
cd soft_schablon/mcu

# Отладка на Longan Nano
pio run -e longan_nano
pio run -e longan_nano -t upload

# Целевая плата (после изготовления)
pio run -e rzd_target
pio run -e rzd_target -t upload
```

**Отладчик:** Sipeed USB-JTAG/TTL (или CMSIS-DAP).  
**OpenOCD:** `openocd -f openocd/gd32vf103_rzd.cfg`
