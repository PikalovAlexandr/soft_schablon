import QtQuick 2.15
import QtQuick.Layouts 1.15
import RzdTheme 1.0
import RzdI18n 1.0
import "../components"

ColumnLayout {
    id: root
    width: parent ? parent.width : 400
    spacing: Theme.spacingLarge
    Layout.margins: Theme.spacingMedium

    property var conn: app.connection
    property var meas: app.measurement

    Text {
        Layout.fillWidth: true
        Layout.topMargin: Theme.spacingMedium
        text: Strings.instrumentTitle
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontTitle
        font.bold: true
        color: Theme.fgOnSurface
        horizontalAlignment: Text.AlignHCenter
    }

    Rectangle {
        Layout.alignment: Qt.AlignHCenter
        Layout.preferredWidth: deviceDisplay.width + Theme.spacingLarge * 2
        Layout.preferredHeight: deviceDisplay.height + Theme.spacingLarge * 2
        radius: Theme.cornerMedium
        color: Theme.surface
        border.color: Theme.surfaceHigh

        DeviceDisplay {
            id: deviceDisplay
            anchors.centerIn: parent
        }
    }

    Text {
        Layout.fillWidth: true
        text: Strings.displayCaption
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSubtitle
        color: Theme.fgOnSecondary
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
    }

    Text {
        Layout.fillWidth: true
        Layout.topMargin: Theme.spacingSmall
        text: Strings.valuesCaption
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontBody
        font.bold: true
        color: Theme.fgOnSurface
    }

    GridLayout {
        Layout.fillWidth: true
        columns: 2
        columnSpacing: Theme.spacingMedium
        rowSpacing: Theme.spacingSmall

        Repeater {
            model: [
                { label: "KTR", value: meas.lineKtr },
                { label: "BAT", value: meas.lineBat },
                { label: "XY", value: meas.lineXY },
                { label: "Z", value: meas.lineZ }
            ]
            delegate: Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 56
                radius: Theme.cornerMedium
                color: Theme.surfaceHigh
                Column {
                    anchors.centerIn: parent
                    spacing: 2
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: modelData.label
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSubtitle
                        color: Theme.fgOnSecondary
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: modelData.value
                        font.family: Theme.fontMono
                        font.pixelSize: Theme.fontBody
                        color: Theme.fgOnSurface
                    }
                }
            }
        }
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.preferredHeight: 1
        color: Theme.surfaceHigh
    }

    Loader {
        Layout.fillWidth: true
        source: "ConnectionPanel.qml"
    }

    Item {
        Layout.fillWidth: true
        Layout.preferredHeight: Theme.spacingLarge
    }
}
