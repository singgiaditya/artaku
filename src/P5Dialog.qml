import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: dlg
    required property var tokens
    required property string title
    property string acceptText: qsTr("Save")
    property int dialogWidth: 460
    property bool openState: false
    default property alias bodyContent: bodyColumn.data

    signal accepted()
    signal rejected()

    function open() { openState = true }
    function close() { openState = false }

    anchors.fill: parent
    visible: openState
    z: 90

    Rectangle {
        anchors.fill: parent
        color: "#CC000000"
        MouseArea {
            anchors.fill: parent
            onClicked: {
                dlg.close()
                dlg.rejected()
            }
        }
    }

    P5Card {
        id: card
        anchors.centerIn: parent
        width: dlg.dialogWidth
        implicitHeight: mainCol.implicitHeight + 44
        tokens: dlg.tokens
        fillColor: dlg.tokens.bgRail
        borderColor: dlg.tokens.accentPrimary
        tilted: !backend.reducedMotion
        tiltAngle: -0.5

        MouseArea {
            anchors.fill: parent
            onPressed: function(mouse) {
                card.forceActiveFocus()
                mouse.accepted = true
            }
        }

        ColumnLayout {
            id: mainCol
            anchors.fill: parent
            anchors.margins: 22
            spacing: 14

            P5Header {
                Layout.fillWidth: true
                tokens: dlg.tokens
                title: dlg.title.toUpperCase()
            }

            ColumnLayout {
                id: bodyColumn
                Layout.fillWidth: true
                spacing: 12
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 6
                spacing: 10
                Item { Layout.fillWidth: true }
                P5Button {
                    tokens: dlg.tokens
                    text: qsTr("Cancel")
                    primary: false
                    onClicked: {
                        dlg.close()
                        dlg.rejected()
                    }
                }
                P5Button {
                    tokens: dlg.tokens
                    text: dlg.acceptText
                    primary: true
                    onClicked: {
                        dlg.close()
                        dlg.accepted()
                    }
                }
            }
        }
    }
}
