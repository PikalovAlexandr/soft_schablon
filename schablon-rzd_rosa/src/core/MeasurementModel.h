#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVector>

class MeasurementModel : public QObject
{
    Q_OBJECT
    // Legacy device-display (debug / emulator)
    Q_PROPERTY(double ktrMm READ ktrMm NOTIFY valuesChanged)
    Q_PROPERTY(double batPct READ batPct NOTIFY valuesChanged)
    Q_PROPERTY(double ax READ ax NOTIFY valuesChanged)
    Q_PROPERTY(double ay READ ay NOTIFY valuesChanged)
    Q_PROPERTY(double az READ az NOTIFY valuesChanged)
    Q_PROPERTY(QString lineKtr READ lineKtr NOTIFY valuesChanged)
    Q_PROPERTY(QString lineBat READ lineBat NOTIFY valuesChanged)
    Q_PROPERTY(QString lineXY READ lineXY NOTIFY valuesChanged)
    Q_PROPERTY(QString lineZ READ lineZ NOTIFY valuesChanged)
    Q_PROPERTY(bool showSplash READ showSplash NOTIFY splashChanged)
    Q_PROPERTY(QString splashLeft READ splashLeft NOTIFY splashChanged)
    Q_PROPERTY(QString splashSep READ splashSep NOTIFY splashChanged)
    Q_PROPERTY(QString splashRight READ splashRight NOTIFY splashChanged)

    // MainView telemetry (all formatting in C++)
    Q_PROPERTY(double tiltDeg READ tiltDeg NOTIFY dataUpdated)
    Q_PROPERTY(QString tiltText READ tiltText NOTIFY dataUpdated)
    Q_PROPERTY(double trackWidth READ trackWidth NOTIFY dataUpdated)
    Q_PROPERTY(QString trackWidthText READ trackWidthText NOTIFY dataUpdated)
    Q_PROPERTY(double trackWidthNormalized READ trackWidthNormalized NOTIFY dataUpdated)
    Q_PROPERTY(bool trackWidthAlert READ trackWidthAlert NOTIFY dataUpdated)
    Q_PROPERTY(int batteryPercent READ batteryPercent NOTIFY dataUpdated)
    Q_PROPERTY(bool isRecording READ isRecording NOTIFY dataUpdated)
    Q_PROPERTY(QVariantList trackWidthTrend READ trackWidthTrend NOTIFY dataUpdated)
    Q_PROPERTY(QVariantList tiltTrend READ tiltTrend NOTIFY dataUpdated)
    Q_PROPERTY(int markTrendIndex READ markTrendIndex NOTIFY markPointMarked)

public:
    explicit MeasurementModel(QObject *parent = nullptr);

    double ktrMm() const { return m_ktrMm; }
    double batPct() const { return m_batPct; }
    double ax() const { return m_ax; }
    double ay() const { return m_ay; }
    double az() const { return m_az; }
    QString lineKtr() const { return m_lineKtr; }
    QString lineBat() const { return m_lineBat; }
    QString lineXY() const { return m_lineXY; }
    QString lineZ() const { return m_lineZ; }
    bool showSplash() const { return m_showSplash; }
    QString splashLeft() const { return QStringLiteral("RZD"); }
    QString splashSep() const { return QStringLiteral(" - "); }
    QString splashRight() const { return QStringLiteral("PTA"); }

    double tiltDeg() const { return m_tiltDeg; }
    QString tiltText() const { return m_tiltText; }
    double trackWidth() const { return m_trackWidth; }
    QString trackWidthText() const { return m_trackWidthText; }
    double trackWidthNormalized() const { return m_trackWidthNormalized; }
    bool trackWidthAlert() const { return m_trackWidthAlert; }
    int batteryPercent() const { return m_batteryPercent; }
    bool isRecording() const { return m_isRecording; }
    QVariantList trackWidthTrend() const { return m_trackWidthTrend; }
    QVariantList tiltTrend() const { return m_tiltTrend; }
    int markTrendIndex() const { return m_markTrendIndex; }

    Q_INVOKABLE void startSplash();
    Q_INVOKABLE void updateValues(double ktr_mm, double bat, double ax, double ay, double az);
    Q_INVOKABLE void markPoint();
    Q_INVOKABLE void setRecording(bool recording);

    static constexpr double kTiltMin = -10.0;
    static constexpr double kTiltMax = 10.0;
    static constexpr double kTrackWidthVisualMin = 1450.0;
    static constexpr double kTrackWidthVisualMax = 1600.0;
    static constexpr double kTrackWidthAlertAbove = 1550.0;

private:
    void refreshLines();
    void refreshTelemetry();
    void appendTrendSample();

    double m_ktrMm = 0.0;
    double m_batPct = 0.0;
    double m_ax = 0.0;
    double m_ay = 0.0;
    double m_az = 0.0;
    QString m_lineKtr;
    QString m_lineBat;
    QString m_lineXY;
    QString m_lineZ;
    bool m_showSplash = true;

    double m_tiltDeg = 0.0;
    QString m_tiltText;
    double m_trackWidth = 0.0;
    QString m_trackWidthText;
    double m_trackWidthNormalized = 0.5;
    bool m_trackWidthAlert = false;
    int m_batteryPercent = 0;
    bool m_isRecording = false;

    static constexpr int kTrendCapacity = 150;
    QVector<double> m_widthHistory;
    QVector<double> m_tiltHistory;
    QVariantList m_trackWidthTrend;
    QVariantList m_tiltTrend;
    int m_markTrendIndex = -1;

signals:
    void valuesChanged();
    void splashChanged();
    void dataUpdated();
    void markPointMarked();
};
