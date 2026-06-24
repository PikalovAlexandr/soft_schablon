pragma Singleton
import QtQuick 2.15

QtObject {
    readonly property string appTitle: "\u0428\u0430\u0431\u043B\u043E\u043D \u0420\u0416\u0414 PTA"
    readonly property string instrumentTitle: "\u041F\u0440\u0438\u0431\u043E\u0440"
    readonly property string connectionTitle: "\u041F\u043E\u0434\u043A\u043B\u044E\u0447\u0435\u043D\u0438\u0435"
    readonly property string tabWifi: "Wi-Fi"
    readonly property string tabEmulator: "\u042D\u043C\u0443\u043B\u044F\u0442\u043E\u0440"
    readonly property string btnConnect: "\u041F\u043E\u0434\u043A\u043B\u044E\u0447\u0438\u0442\u044C"
    readonly property string btnDisconnect: "\u041E\u0442\u043A\u043B\u044E\u0447\u0438\u0442\u044C"
    readonly property string btScanStart: "\u0421\u043A\u0430\u043D\u0438\u0440\u043E\u0432\u0430\u0442\u044C"
    readonly property string btScanStop: "\u0421\u0442\u043E\u043F"
    readonly property string usbPortLabel: "\u041F\u043E\u0441\u043B\u0435\u0434\u043E\u0432\u0430\u0442\u0435\u043B\u044C\u043D\u044B\u0439 \u043F\u043E\u0440\u0442"
    readonly property string usbRefreshPorts: "\u041E\u0431\u043D\u043E\u0432\u0438\u0442\u044C"
    readonly property string usbCh340Hint: "CH340/FTDI, /dev/ttyUSB*"
    readonly property string wifiHostLabel: "IP \u043F\u0440\u0438\u0431\u043E\u0440\u0430"
    readonly property string wifiPortLabel: "\u041F\u043E\u0440\u0442 TCP"
    readonly property string wifiTcpHint: "ESP32 AP: 192.168.4.1:9000, JSON \u043A\u0430\u0436\u0434\u044B\u0435 50 \u043C\u0441"
    readonly property string emulatorHint: "\u0421\u0438\u043D\u0442\u0435\u0442\u0438\u0447\u0435\u0441\u043A\u0438\u0439 JSON \u043A\u0430\u043A \u043D\u0430 MCU"
    readonly property string deviceNameLabel: "\u0418\u043C\u044F \u0443\u0441\u0442\u0440\u043E\u0439\u0441\u0442\u0432\u0430"
    readonly property string macLabel: "MAC"
    readonly property string displayCaption: "160\u00D780, \u043A\u0430\u043A \u043D\u0430 \u0434\u0438\u0441\u043F\u043B\u0435\u0435 \u043F\u0440\u0438\u0431\u043E\u0440\u0430"
    readonly property string valuesCaption: "\u0422\u0435\u043A\u0443\u0449\u0438\u0435 \u0437\u043D\u0430\u0447\u0435\u043D\u0438\u044F"
}
