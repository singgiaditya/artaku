import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ScrollView {
    id: root
    required property var rootWin
    required property var tokens
    contentWidth: availableWidth

    ColumnLayout {
        width: root.availableWidth - 48
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 20

        Item { height: 14 }

        P5Header {
            Layout.fillWidth: true
            tokens: root.tokens
            title: qsTr("SETTINGS & THEME")
        }

        // Dual Theme Mode Card
        P5Card {
            Layout.fillWidth: true
            implicitHeight: 150
            tokens: root.tokens
            borderColor: root.tokens.borderHard
            tilted: !backend.reducedMotion
            tiltAngle: -0.3

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 8

                Label {
                    text: qsTr("APPEARANCE THEME MODE (DUAL THEME)")
                    font.pixelSize: 14
                    font.bold: true
                    color: root.tokens.inkPrimary
                }

                RowLayout {
                    spacing: 16
                    P5RadioButton {
                        tokens: root.tokens
                        text: qsTr("Follow Omarchy Desktop Theme")
                        checked: backend.themeMode === "omarchy"
                        onClicked: backend.setThemeMode("omarchy")
                    }
                    P5RadioButton {
                        tokens: root.tokens
                        text: qsTr("Artaku Signature (Persona 5 Crimson)")
                        checked: backend.themeMode === "artaku"
                        onClicked: backend.setThemeMode("artaku")
                    }
                }

                P5CheckBox {
                    tokens: root.tokens
                    text: qsTr("Reduced Motion (Disable Tilted Cards & Animations)")
                    checked: backend.reducedMotion
                    onToggled: backend.setReducedMotion(checked)
                }
            }
        }

        // Essential Expenses Card
        P5Card {
            Layout.fillWidth: true
            implicitHeight: 100
            tokens: root.tokens
            borderColor: root.tokens.borderSubtle
            tilted: !backend.reducedMotion
            tiltAngle: 0.25

            RowLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 12

                P5MoneyField {
                    id: essentialField
                    Layout.fillWidth: true
                    tokens: root.tokens
                    hintText: qsTr("Monthly Essential Expenses")
                    Component.onCompleted: setAmount(backend.monthlyEssentialExpenses)
                    Connections {
                        target: backend
                        function onSettingsChanged() { essentialField.setAmount(backend.monthlyEssentialExpenses) }
                    }
                }

                P5Button {
                    tokens: root.tokens
                    text: qsTr("Save")
                    primary: true
                    onClicked: backend.setMonthlyEssentialExpenses(essentialField.amountValue)
                }
            }
        }

        // Data Portability
        RowLayout {
            spacing: 14
            P5Button {
                tokens: root.tokens
                text: qsTr("Export JSON Backup (Ctrl+E)")
                primary: true
                onClicked: backend.exportJson()
            }
            P5Button {
                tokens: root.tokens
                text: qsTr("Import JSON Backup")
                primary: false
                onClicked: backend.importBackup()
            }
        }

        Item { height: 24 }
    }
}
