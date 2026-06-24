#include "core/MeasurementModel.h"

#include <QTimer>
#include <QtMath>

namespace {

double clamp(double v, double lo, double hi)
{
    return qBound(lo, v, hi);
}

} // namespace

MeasurementModel::MeasurementModel(QObject *parent)
    : QObject(parent)
{
    startSplash();
}

void MeasurementModel::startSplash()
{
    m_showSplash = true;
    emit splashChanged();
    QTimer::singleShot(3000, this, [this]() {
        m_showSplash = false;
        emit splashChanged();
    });
}

void MeasurementModel::setRecording(bool recording)
{
    if (m_isRecording == recording)
        return;
    m_isRecording = recording;
    emit dataUpdated();
}

void MeasurementModel::markPoint()
{
    if (m_widthHistory.isEmpty())
        return;
    m_markTrendIndex = m_widthHistory.size() - 1;
    emit markPointMarked();
    emit dataUpdated();
}

void MeasurementModel::updateValues(double ktr_mm, double bat, double ax, double ay, double az)
{
    m_ktrMm = ktr_mm;
    m_batPct = bat;
    m_ax = ax;
    m_ay = ay;
    m_az = az;
    refreshLines();
    refreshTelemetry();
    appendTrendSample();
    m_isRecording = true;
    emit valuesChanged();
    emit dataUpdated();
}

void MeasurementModel::refreshLines()
{
    m_lineKtr = QStringLiteral("KTR%1mm").arg(m_ktrMm, 0, 'f', 0);
    m_lineBat = QStringLiteral("BAT%1%").arg(m_batPct, 0, 'f', 0);
    m_lineXY = QStringLiteral("X%1 Y%2").arg(m_ax, 0, 'f', 0).arg(m_ay, 0, 'f', 0);
    m_lineZ = QStringLiteral("Z%1").arg(m_az, 0, 'f', 0);
}

void MeasurementModel::refreshTelemetry()
{
    m_trackWidth = m_ktrMm;
    m_trackWidthText = QString::number(qRound(m_trackWidth)) + QStringLiteral(" \u043C\u043C");
    m_trackWidthNormalized = clamp(
        (m_trackWidth - kTrackWidthVisualMin) / (kTrackWidthVisualMax - kTrackWidthVisualMin),
        0.0,
        1.0);
    m_trackWidthAlert = m_trackWidth > kTrackWidthAlertAbove;

    // Наклон: отклонение Z от вертикали (≈90°), в пределах ±10°
    m_tiltDeg = clamp(m_az - 90.0, kTiltMin, kTiltMax);
    const QString sign = m_tiltDeg >= 0.0 ? QStringLiteral("+") : QString();
    m_tiltText = sign + QString::number(m_tiltDeg, 'f', 1) + QStringLiteral(" \u00B0");

    m_batteryPercent = qBound(0, qRound(m_batPct), 100);
}

void MeasurementModel::appendTrendSample()
{
    m_widthHistory.append(m_trackWidth);
    m_tiltHistory.append(m_tiltDeg);
    while (m_widthHistory.size() > kTrendCapacity) {
        m_widthHistory.removeFirst();
        m_tiltHistory.removeFirst();
        if (m_markTrendIndex >= 0)
            --m_markTrendIndex;
    }

    m_trackWidthTrend.clear();
    m_tiltTrend.clear();
    m_trackWidthTrend.reserve(m_widthHistory.size());
    m_tiltTrend.reserve(m_tiltHistory.size());
    for (double v : m_widthHistory)
        m_trackWidthTrend.append(v);
    for (double v : m_tiltHistory)
        m_tiltTrend.append(v);
}
