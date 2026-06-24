import QtQuick 2.15
import QtQuick.Layouts 1.15
import RzdTheme 1.0

Item {
    id: root
    implicitHeight: 56

    signal connectRequested()

    property bool bluetoothConnected: false
    property string bluetoothStatus: ""
    property int batteryPercent: 0
    property bool isRecording: false

    Rectangle {
        anchors.fill: parent
        color: Colors.surface
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        spacing: 10

        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 40

            RowLayout {
                anchors.fill: parent
                spacing: 8

                Item {
                    width: 24
                    height: 24
                    Canvas {
                        anchors.fill: parent
                        onPaint: {
                            const ctx = getContext("2d")
                            ctx.reset()
                            ctx.strokeStyle = bluetoothConnected ? Colors.accent : Colors.accentMuted
                            ctx.lineWidth = 2
                            ctx.lineCap = "round"
                            ctx.beginPath()
                            ctx.arc(12, 14, 4, Math.PI * 0.75, Math.PI * 2.25)
                            ctx.stroke()
                            ctx.beginPath()
                            ctx.moveTo(8, 10)
                            ctx.lineTo(16, 18)
                            ctx.moveTo(16, 10)
                            ctx.lineTo(8, 18)
                            ctx.stroke()
                        }
                        Connections {
                            target: root
                            function onBluetoothConnectedChanged() { parent.requestPaint() }
                        }
                    }
                }

                Text {
                    Layout.fillWidth: true
                    text: bluetoothStatus.length > 0
                          ? bluetoothStatus
                          : (bluetoothConnected ? qsTr("Подключено") : qsTr("Нажмите для подключения"))
                    font.family: Colors.fontFamily
                    font.pixelSize: Colors.fontBody
                    color: bluetoothConnected ? Colors.primaryText : Colors.secondaryText
                    elide: Text.ElideRight
                    Behavior on color { ColorAnimation { duration: 200 } }
                }
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: root.connectRequested()
            }
        }

        RowLayout {
            spacing: 12

            Item {
                width: 28
                height: 16
                Rectangle {
                    anchors.fill: parent
                    radius: 3
                    color: "transparent"
                    border.color: Colors.secondaryText
                    border.width: 1
                }
                Rectangle {
                    x: 1
                    y: 1
                    width: Math.max(0, (parent.width - 4) * batteryPercent / 100)
                    height: parent.height - 2
                    radius: 2
                    color: batteryPercent > 20 ? Colors.emerald : Colors.danger
                    Behavior on width { SmoothedAnimation { velocity: 200 } }
                }
                Rectangle {
                    x: parent.width + 1
                    anchors.verticalCenter: parent.verticalCenter
                    width: 3
                    height: 8
                    radius: 1
                    color: Colors.secondaryText
                }
                Text {
                    anchors.centerIn: parent
                    text: batteryPercent
                    font.pixelSize: 9
                    font.family: Colors.fontMono
                    color: Colors.primaryText
                }
            }

            Rectangle {
                width: 10
                height: 10
                radius: 5
                color: Colors.danger
                visible: isRecording

                SequentialAnimation on opacity {
                    running: isRecording
                    loops: Animation.Infinite
                    NumberAnimation { to: 0.2; duration: 600 }
                    NumberAnimation { to: 1.0; duration: 600 }
                }
            }
        }
    }
}
