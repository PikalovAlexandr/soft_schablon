#pragma once

#include <QString>

struct RzdMeasurement {
    bool valid = false;
    double ktr_mm = 0.0;
    double bat_pct = 0.0;
    double ax = 0.0;
    double ay = 0.0;
    double az = 0.0;
};

class JsonMeasurementParser
{
public:
    void append(const QByteArray &chunk);
    RzdMeasurement takeNext();

private:
    bool parseLine(const QString &line, RzdMeasurement *out) const;

    QString m_buffer;
    RzdMeasurement m_pending;
    bool m_hasPending = false;
};
