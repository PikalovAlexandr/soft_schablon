import QtQuick 2.15
import RzdTheme 1.0

// Виртуальный дисплей прибора 160×80 (масштаб scale).
Item {
    id: root
    property var meas: app.measurement
    property int lcdWidth: 160
    property int lcdHeight: 80
    property real scale: 2.5

    width: lcdWidth * scale
    height: lcdHeight * scale

    Rectangle {
        anchors.fill: parent
        color: Theme.lcdBg
        radius: Theme.cornerMedium
        border.color: Theme.surfaceHigh
        border.width: 2

        Item {
            id: lcd
            width: root.lcdWidth
            height: root.lcdHeight
            anchors.centerIn: parent
            scale: root.scale
            transformOrigin: Item.Center

            // Заставка RZD - PTA
            Row {
                visible: meas.showSplash
                anchors.centerIn: parent
                spacing: 0
                Text {
                    text: meas.splashLeft
                    font.family: Theme.fontMono
                    font.pixelSize: 12
                    font.bold: true
                    color: Theme.splashRed
                }
                Text {
                    text: meas.splashSep
                    font.family: Theme.fontMono
                    font.pixelSize: 12
                    color: Theme.lcdFg
                }
                Text {
                    text: meas.splashRight
                    font.family: Theme.fontMono
                    font.pixelSize: 12
                    font.bold: true
                    color: Theme.splashBlue
                }
            }

            Column {
                visible: !meas.showSplash
                anchors.fill: parent
                anchors.margins: 2
                spacing: 0

                Repeater {
                    model: [meas.lineKtr, meas.lineBat, meas.lineXY, meas.lineZ]
                    delegate: Text {
                        width: lcd.width
                        height: 16
                        text: modelData
                        font.family: Theme.fontMono
                        font.pixelSize: 12
                        font.bold: true
                        color: Theme.lcdFg
                        verticalAlignment: Text.AlignVCenter
                    }
                }
            }
        }
    }
}
