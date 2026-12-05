import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Kirigami.ApplicationWindow {
    id: root
    visible: true
    width: 620
    height: 470
    minimumWidth: 520
    minimumHeight: 400
    title: qsTr("cubelinux Updater")

    pageStack.initialPage: Kirigami.ScrollablePage {
        title: qsTr("System update")
        ColumnLayout {
            width: parent.width
            spacing: Kirigami.Units.largeSpacing

            Kirigami.Heading {
                Layout.fillWidth: true
                level: 1
                text: qsTr("Keep cubelinux up to date")
                wrapMode: Text.Wrap
            }

            Label {
                Layout.fillWidth: true
                text: updateController.statusText
                wrapMode: Text.Wrap
            }

            Label {
                Layout.fillWidth: true
                visible: updateController.installedVersion.length > 0
                text: qsTr("Installed version: %1").arg(updateController.installedVersion)
                wrapMode: Text.Wrap
            }

            Label {
                Layout.fillWidth: true
                visible: updateController.availableVersion.length > 0
                text: qsTr("Update version: %1").arg(updateController.availableVersion)
                wrapMode: Text.Wrap
            }

            ProgressBar {
                Layout.fillWidth: true
                visible: updateController.busy && updateController.progressPercent >= 0
                from: 0
                to: 100
                value: updateController.progressPercent
            }

            BusyIndicator {
                Layout.alignment: Qt.AlignHCenter
                running: updateController.busy && updateController.progressPercent < 0
                visible: running
            }

            Label {
                Layout.fillWidth: true
                visible: updateController.errorDetails.length > 0
                text: updateController.errorDetails
                wrapMode: Text.Wrap
                color: Kirigami.Theme.negativeTextColor
            }

            RowLayout {
                Layout.fillWidth: true
                Button {
                    text: qsTr("Check for updates")
                    enabled: !updateController.busy
                    onClicked: updateController.checkForUpdates()
                }
                Item { Layout.fillWidth: true }
                Button {
                    text: qsTr("Download update")
                    visible: updateController.updateAvailable
                    enabled: !updateController.busy
                    onClicked: updateController.downloadUpdate()
                }
                Button {
                    text: qsTr("Restart to install")
                    visible: updateController.updateStaged
                    enabled: !updateController.busy
                    onClicked: updateController.applyAndReboot()
                }
            }

            Label {
                Layout.fillWidth: true
                visible: updateController.updateAvailable || updateController.updateStaged
                text: qsTr("System updates replace the operating system image. Save your work before restarting.")
                wrapMode: Text.Wrap
                opacity: 0.8
            }

            Label {
                Layout.fillWidth: true
                text: qsTr("<a href=\"https://github.com/cubelinux/cubelinux-debian/releases\">View cubelinux release notes</a>")
                textFormat: Text.RichText
                onLinkActivated: Qt.openUrlExternally(link)
            }
        }
    }
}
