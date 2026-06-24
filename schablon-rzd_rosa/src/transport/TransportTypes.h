#pragma once

#include <QString>

enum class TransportKind {
    Emulator,
    Bluetooth,
    UsbSerial,
    WiFi
};

inline QString transportKindToString(TransportKind kind)
{
    switch (kind) {
    case TransportKind::Emulator: return QStringLiteral("emulator");
    case TransportKind::Bluetooth: return QStringLiteral("bluetooth");
    case TransportKind::UsbSerial: return QStringLiteral("usb");
    case TransportKind::WiFi: return QStringLiteral("wifi");
    }
    return QStringLiteral("unknown");
}

inline TransportKind transportKindFromString(const QString &s)
{
    if (s == QLatin1String("bluetooth")) return TransportKind::Bluetooth;
    if (s == QLatin1String("usb")) return TransportKind::UsbSerial;
    if (s == QLatin1String("wifi")) return TransportKind::WiFi;
    return TransportKind::Emulator;
}
