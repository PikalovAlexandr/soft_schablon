#pragma once

#include <QStringList>

#ifdef RZD_HAS_SERIALPORT
#include <QSerialPortInfo>
#endif

namespace RzdSerialPorts {

#ifdef RZD_HAS_SERIALPORT
bool isManagementModulePort(const QSerialPortInfo &info);
#endif
QStringList listPorts(bool managementFirst = true);
QStringList managementModulePorts();
QString defaultPort();

} // namespace RzdSerialPorts
