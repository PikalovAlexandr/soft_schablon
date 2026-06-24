import QtQuick 2.15
import QtQuick.Controls 2.15
import RzdTheme 1.0
import "../screens"

Drawer {
    id: root
    edge: Qt.BottomEdge
    height: parent ? Math.min(parent.height * 0.62, 520) : 480
    width: parent ? parent.width : 400
    modal: true
    interactive: true
    dragMargin: 48

    background: Rectangle {
        color: Colors.surface
        radius: 16
        border.color: Colors.surfaceElevated
    }

    ConnectionPanel {
        anchors.fill: parent
        anchors.margins: 12
    }
}
