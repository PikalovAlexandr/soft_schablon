#include "transport/WifiTransport.h"

#include <QEventLoop>
#include <QTimer>

WifiTransport::WifiTransport(QObject *parent)
    : ITransport(parent)
{
    connect(&m_socket, &QTcpSocket::connected, this, &ITransport::connected);
    connect(&m_socket, &QTcpSocket::disconnected, this, &ITransport::disconnected);
    connect(&m_socket, &QTcpSocket::readyRead, this, [this]() {
        emit dataReceived(m_socket.readAll());
    });
    connect(&m_socket, &QTcpSocket::errorOccurred, this, [this]() {
        emit errorOccurred(m_socket.errorString());
    });
}

WifiTransport::~WifiTransport()
{
    disconnectDevice();
}

QString WifiTransport::host() const { return m_host; }
void WifiTransport::setHost(const QString &host) { m_host = host; }
int WifiTransport::port() const { return m_port; }
void WifiTransport::setPort(int port) { m_port = port; }

QString WifiTransport::name() const
{
    return QStringLiteral("Wi-Fi %1:%2").arg(m_host).arg(m_port);
}

bool WifiTransport::connectDevice(QString *errorOut)
{
    if (m_host.trimmed().isEmpty()) {
        if (errorOut)
            *errorOut = QString::fromUtf8(u8"Wi-Fi: укажите IP-адрес прибора");
        return false;
    }

    if (m_socket.state() != QAbstractSocket::UnconnectedState)
        m_socket.abort();

    m_socket.connectToHost(m_host.trimmed(), static_cast<quint16>(m_port));

    QEventLoop loop;
    QTimer timer;
    timer.setSingleShot(true);
    bool ok = false;
    connect(&m_socket, &QTcpSocket::connected, &loop, [&]() {
        ok = true;
        loop.quit();
    });
    connect(&m_socket, &QTcpSocket::errorOccurred, &loop, &QEventLoop::quit);
    connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);
    timer.start(10000);
    loop.exec();

    if (!ok || m_socket.state() != QAbstractSocket::ConnectedState) {
        if (errorOut)
            *errorOut = m_socket.errorString().isEmpty()
                            ? QString::fromUtf8(u8"Wi-Fi: не удалось подключиться")
                            : m_socket.errorString();
        return false;
    }
    return true;
}

void WifiTransport::disconnectDevice()
{
    if (m_socket.state() != QAbstractSocket::UnconnectedState)
        m_socket.disconnectFromHost();
    if (m_socket.state() != QAbstractSocket::UnconnectedState)
        m_socket.abort();
}

bool WifiTransport::isConnected() const
{
    return m_socket.state() == QAbstractSocket::ConnectedState;
}

bool WifiTransport::writeData(const QByteArray &data, QString *errorOut)
{
    if (!isConnected()) {
        if (errorOut)
            *errorOut = QString::fromUtf8(u8"Wi-Fi: нет подключения");
        return false;
    }
    const qint64 n = m_socket.write(data);
    if (n < 0) {
        if (errorOut)
            *errorOut = m_socket.errorString();
        return false;
    }
    m_socket.flush();
    return true;
}
