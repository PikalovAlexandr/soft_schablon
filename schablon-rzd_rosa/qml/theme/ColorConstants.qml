pragma Singleton
import QtQuick 2.15

QtObject {
    readonly property color background: "#0D0D0F"
    readonly property color surface: "#1C1C1E"
    readonly property color surfaceElevated: "#2C2C2E"
    readonly property color primaryText: "#FFFFFF"
    readonly property color secondaryText: "#8E8E93"
    readonly property color accent: "#0A84FF"
    readonly property color accentMuted: "#636366"
    readonly property color emerald: "#30D158"
    readonly property color danger: "#FF453A"
    readonly property color warning: "#FF9F0A"
    readonly property color trendWidth: "#0A84FF"
    readonly property color trendTilt: "#FF9F0A"
    readonly property color rail: "#636366"
    readonly property color needle: "#FFFFFF"

    readonly property int fontCaption: 12
    readonly property int fontBody: 16
    readonly property int fontTitle: 20
    readonly property int fontGauge: 28
    readonly property int fontTrack: 32

    readonly property string fontFamily: "DejaVu Sans"
    readonly property string fontMono: "DejaVu Sans Mono"
}
