import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import RzdTheme 1.0
import RzdI18n 1.0
import "../components"

Item {
    property var conn: app.connection
    property bool pageAlive: true

    function transportKindForTab(tabIndex) {
        if (app.debugBuild)
            return ["bluetooth", "usb", "wifi", "emulator"][tabIndex] || "bluetooth"
        return ["bluetooth", "wifi", "emulator"][tabIndex] || "bluetooth"
    }

    function tabIndexForKind(kind) {
        if (app.debugBuild)
            return ["bluetooth", "usb", "wifi", "emulator"].indexOf(kind)
        return ["bluetooth", "wifi", "emulator"].indexOf(kind)
    }

    Component.onDestruction: pageAlive = false

    ColumnLayout {
        anchors.fill: parent
        spacing: Theme.spacingMedium

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingSmall

            Text {
                Layout.fillWidth: true
                text: Strings.connectionTitle
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontTitle
                font.bold: true
                color: Theme.fgOnSurface
            }

            RzdButton {
                text: qsTr("Имитатор")
                primary: true
                onClicked: app.connectEmulator()
            }
        }

        TabBar {
            id: tabs
            Layout.fillWidth: true
            font.family: Theme.fontFamily
            TabButton { text: "Bluetooth" }
            TabButton {
                text: "USB"
                visible: app.debugBuild
            }
            TabButton { text: Strings.tabWifi }
            TabButton {
                text: Strings.tabEmulator
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.minimumHeight: 280
            currentIndex: tabs.currentIndex

            ColumnLayout {
                Layout.fillWidth: true
                Label {
                    Layout.fillWidth: true
                    text: conn.bluetoothAdapterHint
                    wrapMode: Text.WordWrap
                    font.family: Theme.fontFamily
                    color: conn.bluetoothCompiled ? Theme.fgOnSecondary : "#c62828"
                    font.pixelSize: Theme.fontSubtitle
                }
                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: btDeviceRow.implicitHeight
                    z: btDeviceCombo.expanded ? 100 : 0
                    RowLayout {
                        id: btDeviceRow
                        anchors.left: parent.left
                        anchors.right: parent.right
                        RzdComboBox {
                            Layout.fillWidth: true
                            id: btDeviceCombo
                            model: conn.bluetoothScanResults
                            enabled: conn.bluetoothCompiled
                            onActivated: {
                                if (currentIndex >= 0)
                                    conn.pickBluetoothScanResult(currentIndex)
                            }
                        }
                        RzdButton {
                            text: conn.bluetoothScanning ? Strings.btScanStop : Strings.btScanStart
                            enabled: conn.bluetoothCompiled
                            onClicked: {
                                if (conn.bluetoothScanning)
                                    conn.stopBluetoothScan()
                                else
                                    conn.startBluetoothScan()
                            }
                        }
                    }
                }
                Connections {
                    target: conn
                    function onDeviceChanged() {
                        if (!pageAlive)
                            return
                        const results = conn.bluetoothScanResults
                        btDeviceCombo.model = results
                        if (results.length === 0)
                            return
                        const mac = conn.macAddress
                        let idx = -1
                        for (let i = 0; i < results.length; ++i) {
                            if (results[i].indexOf(mac) >= 0) {
                                idx = i
                                break
                            }
                        }
                        if (idx < 0)
                            idx = 0
                        if (btDeviceCombo.currentIndex !== idx)
                            btDeviceCombo.currentIndex = idx
                    }
                }
                Label { text: Strings.deviceNameLabel; font.family: Theme.fontFamily; color: Theme.fgOnSecondary }
                TextField {
                    Layout.fillWidth: true
                    font.family: Theme.fontFamily
                    text: conn.deviceName
                    onTextChanged: conn.deviceName = text
                }
                Label { text: Strings.macLabel; font.family: Theme.fontFamily; color: Theme.fgOnSecondary }
                TextField {
                    Layout.fillWidth: true
                    font.family: Theme.fontFamily
                    text: conn.macAddress
                    placeholderText: "AA:BB:CC:DD:EE:FF"
                    onTextChanged: conn.macAddress = text
                }
            }

            ColumnLayout {
                visible: app.debugBuild
                Label { text: Strings.usbPortLabel; font.family: Theme.fontFamily; color: Theme.fgOnSecondary }
                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: usbPortRow.implicitHeight
                    z: usbPortCombo.expanded ? 100 : 0
                    RowLayout {
                        id: usbPortRow
                        anchors.left: parent.left
                        anchors.right: parent.right
                        RzdComboBox {
                            Layout.fillWidth: true
                            id: usbPortCombo
                            model: conn.usbPortNames()
                            Component.onCompleted: {
                                const idx = model.indexOf(conn.usbPort)
                                if (idx >= 0)
                                    currentIndex = idx
                            }
                            onActivated: conn.usbPort = currentText
                        }
                        RzdButton {
                            text: Strings.usbRefreshPorts
                            onClicked: {
                                conn.refreshUsbPorts()
                                usbPortCombo.model = conn.usbPortNames()
                            }
                        }
                    }
                }
                Label {
                    text: Strings.usbCh340Hint
                    wrapMode: Text.WordWrap
                    font.family: Theme.fontFamily
                    color: Theme.fgOnSecondary
                    font.pixelSize: Theme.fontSubtitle
                }
                TextField {
                    Layout.fillWidth: true
                    font.family: Theme.fontFamily
                    text: conn.usbPort
                    placeholderText: "/dev/ttyUSB0"
                    onTextChanged: conn.usbPort = text
                }
            }

            ColumnLayout {
                Label { text: Strings.wifiHostLabel; font.family: Theme.fontFamily; color: Theme.fgOnSecondary }
                TextField {
                    Layout.fillWidth: true
                    font.family: Theme.fontFamily
                    text: conn.wifiHost
                    placeholderText: "192.168.4.1"
                    onTextChanged: conn.wifiHost = text
                }
                Label { text: Strings.wifiPortLabel; font.family: Theme.fontFamily; color: Theme.fgOnSecondary }
                TextField {
                    Layout.fillWidth: true
                    font.family: Theme.fontFamily
                    text: conn.wifiPort.toString()
                    placeholderText: "9000"
                    inputMethodHints: Qt.ImhDigitsOnly
                    onTextChanged: conn.wifiPort = parseInt(text) || 9000
                }
                Label {
                    text: Strings.wifiTcpHint
                    wrapMode: Text.WordWrap
                    font.family: Theme.fontFamily
                    color: Theme.fgOnSecondary
                    font.pixelSize: Theme.fontSubtitle
                }
            }

            ColumnLayout {
                Label {
                    text: Strings.emulatorHint
                    wrapMode: Text.WordWrap
                    font.family: Theme.fontFamily
                    color: Theme.fgOnSecondary
                }
                RzdButton {
                    Layout.fillWidth: true
                    text: qsTr("Запустить имитатор")
                    primary: true
                    onClicked: {
                        conn.transportKindString = "emulator"
                        app.connectTransport()
                    }
                }
            }
        }

        Text {
            Layout.fillWidth: true
            text: conn.connectionStatus
            font.family: Theme.fontFamily
            color: conn.connected ? Theme.green : Theme.fgOnSecondary
            font.pixelSize: Theme.fontBody
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingSmall
            RzdButton {
                Layout.fillWidth: true
                text: Strings.btnConnect
                primary: true
                onClicked: {
                    conn.transportKindString = transportKindForTab(tabs.currentIndex)
                    app.connectTransport()
                }
            }
            RzdButton {
                Layout.fillWidth: true
                text: Strings.btnDisconnect
                onClicked: app.disconnectTransport()
            }
        }
    }

    Component.onCompleted: {
        const idx = tabIndexForKind(conn.transportKindString)
        if (idx >= 0)
            tabs.currentIndex = idx
    }
}
