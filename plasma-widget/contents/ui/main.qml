import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.kde.plasma.plasmoid
import org.kde.plasma.components as PlasmaComponents
import "../backend" 1.0
PlasmoidItem {
    id: root
    width: 300
    height: 190
    CrosshairManager { id: manager; onLogMessage: message => logMonitor.text = message }
    fullRepresentation: Item {
        anchors.fill: parent
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 15
            spacing: 10
            PlasmaComponents.Label {
                Layout.fillWidth: true
                text: manager.isRunning ? "Overlay is running" : "Overlay is stopped"
                font.bold: true
            }
            PlasmaComponents.Button {
                Layout.fillWidth: true
                text: manager.isRunning ? "Stop overlay" : "Start overlay"
                onClicked: manager.toggleOverlay()
            }
            PlasmaComponents.Button {
                Layout.fillWidth: true
                text: "Open editor"
                onClicked: manager.openEditorApp()
            }
            TextArea {
                id: logMonitor
                Layout.fillWidth: true
                readOnly: true
                wrapMode: TextArea.Wrap
                background: Rectangle { color: "transparent" }
            }
        }
    }
}