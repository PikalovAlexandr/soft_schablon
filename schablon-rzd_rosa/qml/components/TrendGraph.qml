import QtQuick 2.15
import RzdTheme 1.0

Rectangle {
    id: root
    color: Colors.surface
    radius: 12
    implicitHeight: 160
    clip: true

    property var widthTrend: []
    property var tiltTrend: []
    property int markIndex: -1

    Canvas {
        id: graphCanvas
        anchors.fill: parent
        anchors.margins: 8

        property var lastWidthLen: -1
        property var lastTiltLen: -1

        function needsRepaint() {
            return widthTrend.length !== lastWidthLen || tiltTrend.length !== lastTiltLen
        }

        Connections {
            target: root
            function onWidthTrendChanged() {
                if (graphCanvas.needsRepaint())
                    graphCanvas.requestPaint()
            }
            function onTiltTrendChanged() {
                if (graphCanvas.needsRepaint())
                    graphCanvas.requestPaint()
            }
        }

        onPaint: {
            lastWidthLen = widthTrend.length
            lastTiltLen = tiltTrend.length

            const ctx = getContext("2d")
            ctx.reset()
            const w = width
            const h = height
            const pad = 4
            const n = Math.max(widthTrend.length, tiltTrend.length)
            if (n < 2)
                return

            function normalizeSeries(series, lo, hi) {
                const out = []
                for (let i = 0; i < series.length; ++i)
                    out.push(pad + (h - 2 * pad) * (1 - (series[i] - lo) / (hi - lo)))
                return out
            }

            const widthLo = 1450
            const widthHi = 1600
            const tiltLo = -10
            const tiltHi = 10

            const wY = normalizeSeries(widthTrend, widthLo, widthHi)
            const tY = normalizeSeries(tiltTrend, tiltLo, tiltHi)

            function drawSeries(yVals, stroke, fillTop) {
                const count = yVals.length
                const step = (w - pad) / Math.max(1, count - 1)
                const x0 = w - step * (count - 1)

                ctx.beginPath()
                ctx.moveTo(x0, yVals[0])
                for (let i = 1; i < count; ++i)
                    ctx.lineTo(x0 + i * step, yVals[i])
                ctx.lineTo(x0 + (count - 1) * step, h)
                ctx.lineTo(x0, h)
                ctx.closePath()
                const grad = ctx.createLinearGradient(0, 0, 0, h)
                grad.addColorStop(0, fillTop)
                grad.addColorStop(1, "transparent")
                ctx.fillStyle = grad
                ctx.fill()

                ctx.beginPath()
                ctx.moveTo(x0, yVals[0])
                for (let i = 1; i < count; ++i)
                    ctx.lineTo(x0 + i * step, yVals[i])
                ctx.strokeStyle = stroke
                ctx.lineWidth = 2
                ctx.stroke()
            }

            drawSeries(wY, Colors.trendWidth, "#400A84FF")
            drawSeries(tY, Colors.trendTilt, "#40FF9F0A")

            if (markIndex >= 0 && markIndex < n) {
                const step = (w - pad) / Math.max(1, n - 1)
                const x0 = w - step * (n - 1)
                const mx = x0 + markIndex * step
                ctx.strokeStyle = Colors.primaryText
                ctx.lineWidth = 1
                ctx.setLineDash([4, 4])
                ctx.beginPath()
                ctx.moveTo(mx, pad)
                ctx.lineTo(mx, h - pad)
                ctx.stroke()
                ctx.setLineDash([])
            }
        }
    }

    Row {
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.margins: 10
        spacing: 16

        Row {
            spacing: 6
            Rectangle { width: 12; height: 3; radius: 1; anchors.verticalCenter: parent.verticalCenter; color: Colors.trendWidth }
            Text { text: qsTr("Колея"); font.pixelSize: Colors.fontCaption; color: Colors.secondaryText; font.family: Colors.fontFamily }
        }
        Row {
            spacing: 6
            Rectangle { width: 12; height: 3; radius: 1; anchors.verticalCenter: parent.verticalCenter; color: Colors.trendTilt }
            Text { text: qsTr("Наклон"); font.pixelSize: Colors.fontCaption; color: Colors.secondaryText; font.family: Colors.fontFamily }
        }
    }
}
