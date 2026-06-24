#include "core/RzdSerialPorts.h"

#ifdef RZD_HAS_SERIALPORT
#include <QDir>
#endif

namespace RzdSerialPorts {

#ifdef RZD_HAS_SERIALPORT
struct UsbVidPid {
    quint16 vid;
    quint16 pid;
};

static const UsbVidPid kManagementModules[] = {
    {0x0403, 0xada1},
    {0x1a86, 0x7523},
    {0x1a86, 0x5523},
};

bool isManagementModulePort(const QSerialPortInfo &info)
{
    const quint16 vid = info.vendorIdentifier();
    const quint16 pid = info.productIdentifier();
    for (const UsbVidPid &usb : kManagementModules) {
        if (vid == usb.vid && pid == usb.pid)
            return true;
    }
    if (vid == 0 && pid == 0) {
        const QString desc = info.description().toLower();
        if (desc.contains(QStringLiteral("ch340")) || desc.contains(QStringLiteral("ch341")))
            return true;
    }
    return false;
}

#ifndef _WIN32
static void appendRfcommPorts(QStringList *out)
{
    const QDir devDir(QStringLiteral("/dev"));
    const QStringList names = devDir.entryList(QStringList() << QStringLiteral("rfcomm*"), QDir::System);
    for (const QString &name : names) {
        const QString path = QStringLiteral("/dev/") + name;
        if (!out->contains(path))
            out->append(path);
    }
}
#endif
#endif

QStringList listPorts(bool managementFirst)
{
#ifdef RZD_HAS_SERIALPORT
    QStringList preferred;
    QStringList other;
    for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts()) {
        const QString name = info.portName();
        if (isManagementModulePort(info))
            preferred << name;
        else
            other << name;
    }
#ifndef _WIN32
    appendRfcommPorts(&preferred);
#endif

    QStringList result;
    if (managementFirst) {
        result = preferred + other;
    } else {
        result = other + preferred;
    }
    return result;
#else
    Q_UNUSED(managementFirst)
    return {};
#endif
}

QStringList managementModulePorts()
{
#ifdef RZD_HAS_SERIALPORT
    QStringList result;
    for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts()) {
        if (isManagementModulePort(info))
            result << info.portName();
    }
    return result;
#else
    return {};
#endif
}

QString defaultPort()
{
    const QStringList ports = listPorts(true);
    return ports.isEmpty() ? QString() : ports.first();
}

} // namespace RzdSerialPorts
