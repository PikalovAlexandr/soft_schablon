pragma Singleton
import QtQuick 2.15

QtObject {
    readonly property color background: "#111111"
    readonly property color primary: "#FFD900"
    readonly property color fgOnPrimary: "#1C1B17"
    readonly property color fgOnSurface: "#FFD900"
    readonly property color fgOnSecondary: "#A98F0C"
    readonly property color surface: "#1C1B17"
    readonly property color surfaceHigh: "#27251F"
    readonly property color green: "#00D722"
    readonly property color lcdBg: "#000000"
    readonly property color lcdFg: "#FFFFFF"
    readonly property color splashRed: "#FF0000"
    readonly property color splashBlue: "#0088FF"
    readonly property color overlayDim: "#99000000"

    readonly property int spacingSmall: 8
    readonly property int spacingMedium: 16
    readonly property int spacingLarge: 24

    readonly property int buttonHeightMedium: 48
    readonly property int buttonHeightLarge: 56
    readonly property int cornerLarge: 24
    readonly property int cornerMedium: 14

    readonly property int fontBody: 16
    readonly property int fontTitle: 20
    readonly property int fontSubtitle: 14

    readonly property string fontFamily: "DejaVu Sans"
    readonly property string fontMono: "DejaVu Sans Mono"
}
