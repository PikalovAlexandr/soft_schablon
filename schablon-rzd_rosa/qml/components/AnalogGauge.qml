import QtQuick 2.15
import QtGraphicalEffects 1.15
import RzdTheme 1.0

Item {
    id: root
    implicitHeight: 260

    property real tiltDeg: 0
    property string tiltText: "0.0 °"

    property real displayTilt: tiltDeg
    onTiltDegChanged: displayTilt = tiltDeg
    Behavior on displayTilt { SmoothedAnimation { velocity: 120; maximumEasingTime: 80 } }

    readonly property real minAngle: -10
    readonly property real maxAngle: 10

    function degToRad(deg) { return deg * Math.PI / 180 }

    function gaugeAngleRad(deg) {
        return degToRad(180 - (deg - minAngle) / (maxAngle - minAngle) * 180)
    }

    function angleToPos(deg, radius, cx, cy) {
        const rad = gaugeAngleRad(deg)
        return Qt.point(cx + radius * Math.cos(rad), cy - radius * Math.sin(rad))
    }

    function gaugeColorAt(deg) {
        const t = Math.abs(deg) / maxAngle
        if (t < 0.5) {
            const u = t / 0.5
            return Qt.rgba(
                (48 + u * (255 - 48)) / 255,
                (209 + u * (69 - 209)) / 255,
                (88 + u * (58 - 88)) / 255,
                1)
        }
        const u = (t - 0.5) / 0.5
        return Qt.rgba(1, (159 + u * (69 - 159)) / 255, (10 + u * (58 - 10)) / 255, 1)
    }

    readonly property real pivotX: scaleCanvas.width / 2
    readonly property real pivotY: scaleCanvas.height - 8
    readonly property real gaugeRadius: Math.min(scaleCanvas.width, scaleCanvas.height * 2) * 0.42

    Canvas {
        id: scaleCanvas
        anchors.fill: parent
        anchors.bottomMargin: 24

        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()

        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            const cx = width / 2
            const cy = height - 8
            const radius = Math.min(width, height * 2) * 0.42

            ctx.lineWidth = 14
            ctx.lineCap = "round"
            for (let d = minAngle; d <= maxAngle; d += 0.5) {
                const a0 = angleToPos(d, radius, cx, cy)
                const a1 = angleToPos(d + 0.45, radius, cx, cy)
                ctx.strokeStyle = gaugeColorAt(d)
                ctx.beginPath()
                ctx.moveTo(a0.x, a0.y)
                ctx.lineTo(a1.x, a1.y)
                ctx.stroke()
            }

            for (let d = minAngle; d <= maxAngle; d += 2) {
                const isMajor = (d % 5 === 0)
                const inner = radius - (isMajor ? 22 : 14)
                const outer = radius + 4
                const p0 = angleToPos(d, inner, cx, cy)
                const p1 = angleToPos(d, outer, cx, cy)
                ctx.strokeStyle = Colors.primaryText
                ctx.lineWidth = isMajor ? 2.5 : 1.2
                ctx.globalAlpha = isMajor ? 0.9 : 0.55
                ctx.beginPath()
                ctx.moveTo(p0.x, p0.y)
                ctx.lineTo(p1.x, p1.y)
                ctx.stroke()
            }
            ctx.globalAlpha = 1
        }
    }

    Item {
        id: needleLayer
        anchors.fill: scaleCanvas

        Canvas {
            id: needleCanvas
            anchors.fill: parent

            Connections {
                target: root
                function onDisplayTiltChanged() {
                    needleCanvas.requestPaint()
                }
            }

            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                const cx = width / 2
                const cy = height - 8
                const len = Math.min(width, height * 2) * 0.36
                const rad = gaugeAngleRad(root.displayTilt)
                const tipX = cx + len * Math.cos(rad)
                const tipY = cy - len * Math.sin(rad)
                const perpX = -Math.sin(rad) * 5
                const perpY = -Math.cos(rad) * 5
                const tailX = cx - 12 * Math.cos(rad)
                const tailY = cy + 12 * Math.sin(rad)

                ctx.fillStyle = Colors.needle
                ctx.beginPath()
                ctx.moveTo(tipX, tipY)
                ctx.lineTo(tailX + perpX, tailY + perpY)
                ctx.lineTo(tailX - perpX, tailY - perpY)
                ctx.closePath()
                ctx.fill()

                ctx.beginPath()
                ctx.arc(cx, cy, 8, 0, Math.PI * 2)
                ctx.fillStyle = Colors.surfaceElevated
                ctx.fill()
                ctx.lineWidth = 2
                ctx.strokeStyle = Colors.needle
                ctx.stroke()
            }

            layer.enabled: true
            layer.effect: DropShadow {
                horizontalOffset: 0
                verticalOffset: 4
                radius: 12
                samples: 17
                color: "#80000000"
            }
        }
    }

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: parent.height * 0.52
        text: tiltText
        font.family: Colors.fontMono
        font.pixelSize: Colors.fontGauge
        font.bold: true
        color: Colors.primaryText

        Behavior on text { PropertyAnimation { duration: 120 } }
    }
}
