#include "core/JsonMeasurementParser.h"

#include <QJsonDocument>
#include <QJsonObject>

void JsonMeasurementParser::append(const QByteArray &chunk)
{
    m_buffer += QString::fromUtf8(chunk);
}

RzdMeasurement JsonMeasurementParser::takeNext()
{
    if (m_hasPending) {
        m_hasPending = false;
        return m_pending;
    }

    for (;;) {
        const int nl = m_buffer.indexOf(QLatin1Char('\n'));
        if (nl < 0)
            break;

        const QString line = m_buffer.left(nl).trimmed();
        m_buffer.remove(0, nl + 1);
        if (line.isEmpty())
            continue;

        RzdMeasurement m;
        if (parseLine(line, &m)) {
            m_pending = m;
            m_hasPending = true;
            return takeNext();
        }
    }

    return {};
}

bool JsonMeasurementParser::parseLine(const QString &line, RzdMeasurement *out) const
{
    if (out == nullptr)
        return false;

    const QJsonDocument doc = QJsonDocument::fromJson(line.toUtf8());
    if (!doc.isObject())
        return false;

    const QJsonObject o = doc.object();
    if (!o.contains(QStringLiteral("ktr_mm")))
        return false;

    out->valid = true;
    out->ktr_mm = o.value(QStringLiteral("ktr_mm")).toDouble();
    out->bat_pct = o.value(QStringLiteral("bat")).toDouble();
    out->ax = o.value(QStringLiteral("ax")).toDouble();
    out->ay = o.value(QStringLiteral("ay")).toDouble();
    out->az = o.value(QStringLiteral("az")).toDouble();
    return true;
}
