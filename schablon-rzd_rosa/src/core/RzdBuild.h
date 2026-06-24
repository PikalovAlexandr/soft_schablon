#pragma once

#include "transport/TransportTypes.h"

#include <QtGlobal>

#ifndef RZD_DEBUG_BUILD
#define RZD_DEBUG_BUILD 0
#endif

inline bool rzdIsDebugBuild()
{
#if RZD_DEBUG_BUILD
    return true;
#else
    return false;
#endif
}

inline bool rzdIsTransportAllowed(TransportKind kind)
{
#if RZD_DEBUG_BUILD
    Q_UNUSED(kind);
    return true;
#else
    // Release: эмулятор доступен для просмотра UI; USB — только debug
    return kind != TransportKind::UsbSerial;
#endif
}

inline TransportKind rzdDefaultTransportKind()
{
#if RZD_DEBUG_BUILD
    return TransportKind::Emulator;
#else
    return TransportKind::Bluetooth;
#endif
}
