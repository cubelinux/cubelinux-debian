import Quickshell
import QtQuick

PanelWindow {
    anchors {
        top: true
        left: true
        right: true
    }

    implicitHeight: 42
    color: "#171b26"

    Text {
        anchors.left: parent.left
        anchors.leftMargin: 20
        anchors.verticalCenter: parent.verticalCenter
        text: "cubelinux"
        color: "#f4f6fb"
        font.pixelSize: 15
        font.bold: true
    }

    Text {
        id: clock
        anchors.centerIn: parent
        text: Qt.formatDateTime(new Date(), "ddd, dd MMM  HH:mm")
        color: "#c5ccda"
        font.pixelSize: 13

        Timer {
            interval: 1000
            running: true
            repeat: true
            onTriggered: clock.text = Qt.formatDateTime(new Date(), "ddd, dd MMM  HH:mm")
        }
    }
}
