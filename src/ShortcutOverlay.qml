import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Rectangle {
    id: overlay
    required property var rootWin
    required property var tokens
    signal closed()

    color: "#D9000000"

    MouseArea {
        anchors.fill: parent
        onClicked: overlay.closed()
    }

    P5Card {
        anchors.centerIn: parent
        width: 500
        implicitHeight: 370
        tokens: overlay.tokens
        borderColor: overlay.tokens.accentPrimary
        tilted: !backend.reducedMotion
        tiltAngle: -0.6

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 24
            spacing: 12

            P5Header {
                Layout.fillWidth: true
                tokens: overlay.tokens
                title: qsTr("KEYBOARD SHORTCUTS")
            }

            Repeater {
                model: [
                    { key: "1 - 7", desc: qsTr("Switch between views") },
                    { key: "N", desc: qsTr("New transaction or goal") },
                    { key: "Ctrl+Z / Ctrl+Shift+Z", desc: qsTr("Undo / Redo") },
                    { key: "Ctrl+E", desc: qsTr("Export JSON backup") },
                    { key: "?", desc: qsTr("Toggle this shortcut help") },
                    { key: "Q", desc: qsTr("Quit Artaku") }
                ]
                delegate: RowLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    Label {
                        text: modelData.key
                        font.bold: true
                        color: overlay.tokens.accentPrimary
                        Layout.preferredWidth: 190
                    }
                    Label {
                        text: modelData.desc
                        color: overlay.tokens.inkPrimary
                    }
                }
            }

            Item { Layout.fillHeight: true }

            P5Button {
                Layout.alignment: Qt.AlignRight
                tokens: overlay.tokens
                text: qsTr("Close")
                primary: true
                onClicked: overlay.closed()
            }
        }
    }
}
