import QtQuick 2.15
import QtQuick.Controls 2.15
import RzdTheme 1.0

Item {
    id: control
    implicitWidth: 200
    implicitHeight: rowBox.height

    property var model: []
    property int currentIndex: -1
    property bool expanded: false
    property bool enabled: true

    readonly property string currentText: {
        if (!model || currentIndex < 0 || currentIndex >= model.length)
            return ""
        const item = model[currentIndex]
        return item !== undefined ? String(item) : ""
    }

    signal activated(int index)

    onModelChanged: {
        if (!model || model.length === 0) {
            if (currentIndex !== -1)
                currentIndex = -1
            return
        }
        if (currentIndex < 0 || currentIndex >= model.length)
            currentIndex = 0
    }

    Rectangle {
        id: rowBox
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: Theme.buttonHeightMedium
        radius: Theme.cornerLarge
        color: control.enabled ? Theme.surfaceHigh : Theme.surface
        border.color: Theme.surfaceHigh

        Text {
            anchors.left: parent.left
            anchors.right: indicator.left
            anchors.leftMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            text: control.currentText
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
            color: Theme.fgOnSurface
            elide: Text.ElideRight
        }

        Text {
            id: indicator
            anchors.right: parent.right
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            text: control.expanded ? "\u25B4" : "\u25BE"
            font.pixelSize: Theme.fontBody
            color: Theme.fgOnSecondary
        }

        MouseArea {
            anchors.fill: parent
            enabled: control.enabled
            onClicked: control.expanded = !control.expanded
        }
    }

    Rectangle {
        id: dropPanel
        visible: control.expanded && control.enabled
        z: 2000
        anchors.top: rowBox.bottom
        anchors.topMargin: 2
        anchors.left: parent.left
        anchors.right: parent.right
        height: Math.min(listView.contentHeight + 2, 320)
        radius: Theme.cornerLarge
        color: Theme.surface
        border.color: Theme.surfaceHigh
        clip: true

        ListView {
            id: listView
            anchors.fill: parent
            anchors.margins: 1
            model: control.model
            boundsBehavior: Flickable.StopAtBounds

            delegate: Rectangle {
                width: listView.width
                height: Theme.buttonHeightMedium
                color: index === control.currentIndex ? Theme.surfaceHigh
                     : (rowMouse.containsMouse ? Theme.surfaceHigh : "transparent")

                Text {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    text: modelData
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontBody
                    color: Theme.fgOnSurface
                    elide: Text.ElideRight
                    verticalAlignment: Text.AlignVCenter
                }

                MouseArea {
                    id: rowMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        control.currentIndex = index
                        control.expanded = false
                        control.activated(index)
                    }
                }
            }
        }
    }
}
