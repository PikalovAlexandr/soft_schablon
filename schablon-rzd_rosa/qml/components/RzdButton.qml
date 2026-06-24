import QtQuick 2.15
import QtQuick.Controls 2.15
import RzdTheme 1.0

Button {
    id: root
    property bool primary: false

    implicitHeight: primary ? Theme.buttonHeightLarge : Theme.buttonHeightMedium
    font.family: Theme.fontFamily
    font.pixelSize: primary ? Theme.fontTitle : Theme.fontBody
    font.bold: primary

    background: Rectangle {
        radius: Theme.cornerLarge
        color: root.checked || root.highlighted ? Theme.primary
              : (root.pressed ? Theme.surface : Theme.surfaceHigh)
    }

    contentItem: Text {
        text: root.text
        font: root.font
        color: (root.checked || root.highlighted) ? Theme.fgOnPrimary : Theme.fgOnSurface
        opacity: root.pressed ? 0.85 : 1.0
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
