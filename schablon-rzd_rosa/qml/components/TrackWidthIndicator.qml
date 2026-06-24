import QtQuick 2.15
import QtQuick.Layouts 1.15
import RzdTheme 1.0

Rectangle {
    id: root
    color: Colors.surface
    radius: 12
    implicitHeight: 120

    property real trackWidthNormalized: 0.5
    property string trackWidthText: ""
    property bool trackWidthAlert: false

    Behavior on color { ColorAnimation { duration: 150 } }

    SequentialAnimation {
        id: widthAlertAnim
        loops: 2
        PropertyAction { target: root; property: "color"; value: Colors.danger }
        PauseAnimation { duration: 120 }
        PropertyAction { target: root; property: "color"; value: Colors.surface }
        PauseAnimation { duration: 120 }
    }

    property bool _lastAlert: false
    Connections {
        target: root
        function onTrackWidthAlertChanged() {
            if (trackWidthAlert && !_lastAlert)
                widthAlertAnim.start()
            _lastAlert = trackWidthAlert
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 8

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("Ширина колеи")
            font.family: Colors.fontFamily
            font.pixelSize: Colors.fontCaption
            color: Colors.secondaryText
        }

        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 36

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.right: parent.right
                height: 4
                radius: 2
                color: Colors.rail
                opacity: 0.6
            }

            Rectangle {
                id: leftRail
                width: 4
                height: 28
                radius: 2
                color: Colors.primaryText
                anchors.verticalCenter: parent.verticalCenter
                x: (parent.width - railSpan.width) / 2

                Behavior on x { SmoothedAnimation { velocity: 200 } }
            }

            Item {
                id: railSpan
                anchors.verticalCenter: parent.verticalCenter
                x: leftRail.x
                width: Math.max(24, parent.width * 0.15 + trackWidthNormalized * parent.width * 0.55)
                height: 1

                Behavior on width { SmoothedAnimation { velocity: 200 } }
                Behavior on x { SmoothedAnimation { velocity: 200 } }
            }

            Rectangle {
                width: 4
                height: 28
                radius: 2
                color: Colors.primaryText
                anchors.verticalCenter: parent.verticalCenter
                x: leftRail.x + railSpan.width

                Behavior on x { SmoothedAnimation { velocity: 200 } }
            }
        }

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: trackWidthText
            font.family: Colors.fontMono
            font.pixelSize: Colors.fontTrack
            font.bold: true
            color: trackWidthAlert ? Colors.danger : Colors.primaryText

            Behavior on color { ColorAnimation { duration: 200 } }
        }
    }
}
