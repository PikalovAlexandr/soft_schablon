#include "transport/UsbSerialTransport.h"

#include "core/RzdSerialPorts.h"

#ifdef RZD_HAS_SERIALPORT
#include <QSerialPortInfo>
#endif

UsbSerialTransport::UsbSerialTransport(QObject *parent)
    : ITransport(parent)
{
#ifdef RZD_HAS_SERIALPORT
    connect(&m_port, &QSerialPort::readyRead, this, &UsbSerialTransport::onReadyRead);
    connect(&m_port, &QSerialPort::errorOccurred, this, &UsbSerialTransport::onError);
#endif
}

UsbSerialTransport::~UsbSerialTransport()
{
    disconnectDevice();
}

QString UsbSerialTransport::portName() const { return m_portName; }
void UsbSerialTransport::setPortName(const QString &name) { m_portName = name; }

QStringList UsbSerialTransport::availablePorts() const
{
    return RzdSerialPorts::listPorts(true);
}

QString UsbSerialTransport::name() const
{
    return m_portName.isEmpty() ? QStringLiteral("USB serial") : m_portName;
}

bool UsbSerialTransport::connectDevice(QString *errorOut)
{
#ifdef RZD_HAS_SERIALPORT
    if (m_portName.isEmpty()) {
        m_portName = RzdSerialPorts::defaultPort();
        if (m_portName.isEmpty()) {
            if (errorOut)
                *errorOut = QString::fromUtf8(u8"USB: \u043F\u043E\u0440\u0442\u044B \u043D\u0435 \u043D\u0430\u0439\u0434\u0435\u043D\u044B");
            return false;
        }
    }

    if (m_port.isOpen())
        m_port.close();

    m_port.setPortName(m_portName);
    m_port.setBaudRate(115200);
    m_port.setDataBits(QSerialPort::Data8);
    m_port.setParity(QSerialPort::NoParity);
    m_port.setStopBits(QSerialPort::OneStop);
    m_port.setFlowControl(QSerialPort::NoFlowControl);

    if (!m_port.open(QIODevice::ReadWrite)) {
        if (errorOut)
            *errorOut = m_port.errorString();
        return false;
    }
    emit connected();
    return true;
#else
    if (errorOut)
        *errorOut = QString::fromUtf8(u8"USB: \u0441\u0431\u043E\u0440\u043A\u0430 \u0431\u0435\u0437 Qt SerialPort");
    return false;
#endif
}

void UsbSerialTransport::disconnectDevice()
{
#ifdef RZD_HAS_SERIALPORT
    if (m_port.isOpen())
        m_port.close();
#endif
    emit disconnected();
}

bool UsbSerialTransport::isConnected() const
{
#ifdef RZD_HAS_SERIALPORT
    return m_port.isOpen();
#else
    return false;
#endif
}

bool UsbSerialTransport::writeData(const QByteArray &data, QString *errorOut)
{
#ifdef RZD_HAS_SERIALPORT
    if (!m_port.isOpen()) {
        if (errorOut)
            *errorOut = QString::fromUtf8(u8"USB: \u043D\u0435\u0442 \u043F\u043E\u0434\u043A\u043B\u044E\u0447\u0435\u043D\u0438\u044F");
        return false;
    }
    const qint64 n = m_port.write(data);
    if (n != data.size()) {
        if (errorOut)
            *errorOut = m_port.errorString();
        return false;
    }
    return true;
#else
    Q_UNUSED(data)
    if (errorOut)
        *errorOut = QString::fromUtf8(u8"USB: \u0441\u0431\u043E\u0440\u043A\u0430 \u0431\u0435\u0437 Qt SerialPort");
    return false;
#endif
}

#ifdef RZD_HAS_SERIALPORT
void UsbSerialTransport::onReadyRead()
{
    emit dataReceived(m_port.readAll());
}

void UsbSerialTransport::onError(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::NoError)
        return;
    emit errorOccurred(m_port.errorString());
    if (error == QSerialPort::ResourceError)
        disconnectDevice();
}
#endif
