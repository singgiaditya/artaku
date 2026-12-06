import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Item {
    id: root
    required property var rootWin
    required property var tokens
    signal openNewTx()
    signal openEditTx(var tx)
    signal openCashOnHand()

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 16

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            P5Header {
                Layout.fillWidth: true
                tokens: root.tokens
                title: qsTr("FINANCIAL RECORDS")
            }
            P5ComboBox {
                Layout.preferredWidth: 190
                tokens: root.tokens
                model: ["", "income", "expense", "savings_contribution", "investment_contribution", "debt_payment"]
                onCurrentTextChanged: backend.typeFilter = currentText
            }
            P5Button {
                tokens: root.tokens
                text: qsTr("Update Cash on Hand")
                primary: false
                onClicked: root.openCashOnHand()
            }
            P5Button {
                tokens: root.tokens
                text: qsTr("+ Add Record (N)")
                primary: true
                onClicked: root.openNewTx()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            P5Card {
                Layout.fillWidth: true
                implicitHeight: 62
                tokens: root.tokens
                accentStripeColor: root.tokens.statusInfo
                borderColor: root.tokens.borderSubtle
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("CASH ON HAND (ACTUAL)")
                        font.pixelSize: 11
                        font.bold: true
                        color: root.tokens.inkMuted
                    }
                    Label {
                        text: rootWin.formatIdr(backend.cashOnHand)
                        font.pixelSize: 16
                        font.bold: true
                        color: root.tokens.statusInfo
                    }
                }
            }

            P5Card {
                Layout.fillWidth: true
                implicitHeight: 62
                tokens: root.tokens
                accentStripeColor: root.tokens.accentPrimary
                borderColor: root.tokens.borderSubtle
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("AVAILABLE BUDGET (MONTHLY)")
                        font.pixelSize: 11
                        font.bold: true
                        color: root.tokens.inkMuted
                    }
                    Label {
                        text: rootWin.formatIdr(backend.availableBudget)
                        font.pixelSize: 16
                        font.bold: true
                        color: root.tokens.inkPrimary
                    }
                }
            }
        }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 10
            model: backend.transactions

            delegate: Item {
                required property int index
                required property var modelData
                width: ListView.view.width
                height: 76

                P5Card {
                    anchors.fill: parent
                    anchors.margins: 4
                    tokens: root.tokens
                    accentStripeColor: modelData.status === "planned"
                                       ? root.tokens.statusWarning
                                       : (modelData.txType === "income" ? root.tokens.statusPositive : root.tokens.accentPrimary)
                    borderColor: modelData.status === "planned" ? root.tokens.statusWarning : root.tokens.borderSubtle
                    tilted: !backend.reducedMotion
                    tiltAngle: (index % 2 === 0) ? -0.25 : 0.25

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 16
                        anchors.rightMargin: 14
                        spacing: 12

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label {
                                Layout.fillWidth: true
                                text: modelData.description + (modelData.status === "planned" ? "  [" + qsTr("PLANNED") + "]" : "")
                                font.pixelSize: 14
                                font.bold: true
                                color: root.tokens.inkPrimary
                                elide: Text.ElideRight
                            }
                            Label {
                                Layout.fillWidth: true
                                text: modelData.txDate + "  •  " + modelData.category + "  •  " + modelData.txType
                                font.pixelSize: 12
                                color: root.tokens.inkMuted
                                elide: Text.ElideRight
                            }
                        }

                        Label {
                            text: rootWin.formatIdr(modelData.amount)
                            font.pixelSize: 15
                            font.bold: true
                            color: modelData.txType === "income" ? root.tokens.statusPositive : root.tokens.inkPrimary
                        }

                        P5Button {
                            tokens: root.tokens
                            text: qsTr("Confirm")
                            visible: modelData.status === "planned"
                            primary: true
                            onClicked: backend.confirmPlannedTransaction(modelData.id)
                        }
                        P5Button {
                            tokens: root.tokens
                            text: qsTr("Edit")
                            primary: false
                            onClicked: root.openEditTx(modelData)
                        }
                        P5Button {
                            tokens: root.tokens
                            text: qsTr("Del")
                            primary: false
                            onClicked: backend.deleteTransaction(modelData.id)
                        }
                    }
                }
            }
        }
    }
}
