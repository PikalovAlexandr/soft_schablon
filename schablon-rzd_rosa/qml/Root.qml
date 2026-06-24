import QtQuick 2.15
import QtQuick.Window 2.15
import QtQuick.Controls 2.15
import RzdTheme 1.0
import RzdI18n 1.0
import "screens"

Window {
    id: window
    visible: true
    title: Strings.appTitle
    color: Colors.background

    readonly property bool kioskMode: app.kioskMode
    readonly property bool useDebugUi: app.debugBuild
    readonly property int designWidth: useDebugUi ? 420 : 960
    readonly property int designHeight: useDebugUi ? 800 : 640

    visibility: kioskMode ? Window.FullScreen : Window.Windowed
    flags: kioskMode
        ? (Qt.Window | Qt.FramelessWindowHint | Qt.MaximizeUsingFullscreenGeometryHint)
        : Qt.Window
    width: kioskMode
        ? (Screen.width > 0 ? Screen.width : designWidth)
        : designWidth
    height: kioskMode
        ? (Screen.height > 0 ? Screen.height : designHeight)
        : designHeight
    minimumWidth: kioskMode ? 0 : (useDebugUi ? 360 : 800)
    minimumHeight: kioskMode ? 0 : (useDebugUi ? 640 : 480)

    Component.onCompleted: {
        if (!kioskMode && Screen.width > 0 && Screen.height > 0) {
            x = Math.max(0, (Screen.width - width) / 2)
            y = Math.max(0, (Screen.height - height) / 2)
        }
    }

    Connections {
        target: app
        function onToastMessageChanged() {
            if (app.toastMessage.length > 0)
                toastLabel.text = app.toastMessage
        }
    }

    MainView {
        anchors.fill: parent
        visible: !useDebugUi
    }

    Flickable {
        anchors.fill: parent
        visible: useDebugUi
        contentWidth: width
        contentHeight: debugColumn.height + 16
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ScrollBar.vertical: ScrollBar {
            policy: parent.contentHeight > parent.height ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff
        }

        Column {
            id: debugColumn
            width: parent.width
            InstrumentPage { width: parent.width }
        }
    }

    Rectangle {
        visible: toastLabel.text.length > 0
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 20
        radius: 24
        color: Colors.surfaceElevated
        border.color: Colors.accent
        width: Math.min(parent.width - 32, toastLabel.implicitWidth + 32)
        height: toastLabel.implicitHeight + 20
        z: 100

        Text {
            id: toastLabel
            anchors.centerIn: parent
            width: parent.width - 24
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            font.family: Colors.fontFamily
            font.pixelSize: Colors.fontBody
            color: Colors.primaryText
        }
    }
}
