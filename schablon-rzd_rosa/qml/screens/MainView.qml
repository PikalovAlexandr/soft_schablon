import QtQuick 2.15
import QtQuick.Layouts 1.15
import RzdTheme 1.0
import "../components"

Item {
    id: root

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 12

        StatusBar {
            Layout.fillWidth: true
            Layout.preferredHeight: 56
            bluetoothConnected: app.connection.connected
            bluetoothStatus: app.connection.connectionStatus
            batteryPercent: app.measurement.batteryPercent
            isRecording: app.measurement.isRecording
            onConnectRequested: connDrawer.open()
        }

        AnalogGauge {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 200
            tiltDeg: app.measurement.tiltDeg
            tiltText: app.measurement.tiltText
        }

        TrackWidthIndicator {
            Layout.fillWidth: true
            Layout.preferredHeight: 120
            trackWidthNormalized: app.measurement.trackWidthNormalized
            trackWidthText: app.measurement.trackWidthText
            trackWidthAlert: app.measurement.trackWidthAlert
        }

        TrendGraph {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.max(120, root.height * 0.22)
            widthTrend: app.measurement.trackWidthTrend
            tiltTrend: app.measurement.tiltTrend
            markIndex: app.measurement.markTrendIndex
        }
    }

    // Подсказка при отсутствии данных
    Rectangle {
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 420)
        height: disconnectedCol.implicitHeight + 32
        radius: 16
        color: Colors.surfaceElevated
        border.color: Colors.accent
        visible: !app.connection.connected
        opacity: visible ? 1 : 0
        z: 10

        ColumnLayout {
            id: disconnectedCol
            anchors.centerIn: parent
            width: parent.width - 32
            spacing: 12

            Text {
                Layout.fillWidth: true
                text: qsTr("Нет подключения к прибору")
                font.family: Colors.fontFamily
                font.pixelSize: Colors.fontTitle
                font.bold: true
                color: Colors.primaryText
                horizontalAlignment: Text.AlignHCenter
            }
            Text {
                Layout.fillWidth: true
                text: qsTr("Запустите имитатор, чтобы увидеть наклон, ширину колеи и графики.")
                wrapMode: Text.WordWrap
                font.family: Colors.fontFamily
                font.pixelSize: Colors.fontBody
                color: Colors.secondaryText
                horizontalAlignment: Text.AlignHCenter
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                RzdButton {
                    Layout.fillWidth: true
                    text: qsTr("Подключить имитатор")
                    primary: true
                    onClicked: app.connectEmulator()
                }
                RzdButton {
                    Layout.fillWidth: true
                    text: qsTr("Настройки…")
                    onClicked: connDrawer.open()
                }
            }
        }
    }

    FloatingButton {
        anchors.right: parent.right
        anchors.rightMargin: 20
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 20
        z: 20
        onMarkPoint: app.markPoint()
    }

    ConnectionSheet {
        id: connDrawer
        parent: root
        width: root.width
        height: root.height
    }

    Component.onCompleted: {
        if (app.autoConnectEmulator)
            app.connectEmulator()
    }
}
