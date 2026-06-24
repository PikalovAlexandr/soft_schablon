import QtQuick 2.15
import RzdTheme 1.0

Item {
    id: root
    width: 56
    height: 56

    signal markPoint()

    Rectangle {
        id: fab
        anchors.fill: parent
        radius: width / 2
        color: Colors.accent
        scale: fabMouse.pressed ? 0.94 : 1.0
        Behavior on scale { NumberAnimation { duration: 80 } }

        Canvas {
            anchors.centerIn: parent
            width: 24
            height: 24
            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                ctx.strokeStyle = Colors.primaryText
                ctx.fillStyle = Colors.primaryText
                ctx.lineWidth = 2
                ctx.beginPath()
                ctx.moveTo(4, 20)
                ctx.lineTo(4, 6)
                ctx.lineTo(16, 6)
                ctx.stroke()
                ctx.beginPath()
                ctx.moveTo(16, 6)
                ctx.lineTo(20, 10)
                ctx.lineTo(16, 14)
                ctx.fill()
            }
        }

        MouseArea {
            id: fabMouse
            anchors.fill: parent
            onClicked: {
                ripple1.restart()
                ripple2.restart()
                ripple3.restart()
                root.markPoint()
            }
        }
    }

    Rectangle {
        id: r1
        anchors.centerIn: parent
        width: root.width
        height: root.height
        radius: width / 2
        color: "transparent"
        border.color: Colors.accent
        border.width: 2
        opacity: 0
        SequentialAnimation {
            id: ripple1
            PropertyAction { target: r1; property: "opacity"; value: 0.55 }
            PropertyAction { target: r1; property: "scale"; value: 1 }
            ParallelAnimation {
                NumberAnimation { target: r1; property: "scale"; to: 2.2; duration: 650; easing.type: Easing.OutQuad }
                NumberAnimation { target: r1; property: "opacity"; to: 0; duration: 650 }
            }
        }
    }
    Rectangle {
        id: r2
        anchors.centerIn: parent
        width: root.width
        height: root.height
        radius: width / 2
        color: "transparent"
        border.color: Colors.accent
        border.width: 2
        opacity: 0
        SequentialAnimation {
            id: ripple2
            PauseAnimation { duration: 120 }
            PropertyAction { target: r2; property: "opacity"; value: 0.45 }
            PropertyAction { target: r2; property: "scale"; value: 1 }
            ParallelAnimation {
                NumberAnimation { target: r2; property: "scale"; to: 2.2; duration: 650; easing.type: Easing.OutQuad }
                NumberAnimation { target: r2; property: "opacity"; to: 0; duration: 650 }
            }
        }
    }
    Rectangle {
        id: r3
        anchors.centerIn: parent
        width: root.width
        height: root.height
        radius: width / 2
        color: "transparent"
        border.color: Colors.accent
        border.width: 2
        opacity: 0
        SequentialAnimation {
            id: ripple3
            PauseAnimation { duration: 240 }
            PropertyAction { target: r3; property: "opacity"; value: 0.35 }
            PropertyAction { target: r3; property: "scale"; value: 1 }
            ParallelAnimation {
                NumberAnimation { target: r3; property: "scale"; to: 2.2; duration: 650; easing.type: Easing.OutQuad }
                NumberAnimation { target: r3; property: "opacity"; to: 0; duration: 650 }
            }
        }
    }
}
