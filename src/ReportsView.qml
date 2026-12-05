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
            title: qsTr("REPORTS & FINANCIAL INSIGHTS")
        }

        P5Card {
            Layout.fillWidth: true
            implicitHeight: 220
            tokens: root.tokens
            borderColor: root.tokens.borderHard
            tilted: !backend.reducedMotion
            tiltAngle: -0.35

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 8

                Label {
                    text: qsTr("CASH FLOW HISTORY (LAST 6 MONTHS)")
                    font.pixelSize: 14
                    font.bold: true
                    color: root.tokens.inkPrimary
                }

                Repeater {
                    model: backend.monthlyHistory
                    delegate: RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        Label {
                            text: modelData.month
                            Layout.preferredWidth: 90
                            font.bold: true
                            color: root.tokens.inkMuted
                        }
                        Label {
                            text: qsTr("In: %1").arg(rootWin.formatIdr(modelData.income))
                            Layout.fillWidth: true
                            color: root.tokens.statusPositive
                        }
                        Label {
                            text: qsTr("Out: %1").arg(rootWin.formatIdr(modelData.expenses))
                            Layout.fillWidth: true
                            color: root.tokens.statusWarning
                        }
                        Label {
                            text: qsTr("Net: %1").arg(rootWin.formatIdr(modelData.cashFlow))
                            font.bold: true
                            color: modelData.cashFlow >= 0 ? root.tokens.inkPrimary : root.tokens.statusDanger
                        }
                    }
                }
            }
        }

        P5Card {
            Layout.fillWidth: true
            implicitHeight: 200
            tokens: root.tokens
            borderColor: root.tokens.borderSubtle
            tilted: !backend.reducedMotion
            tiltAngle: 0.3

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 8

                Label {
                    text: qsTr("EXPENSE BREAKDOWN (%1)").arg(backend.selectedMonth)
                    font.pixelSize: 14
                    font.bold: true
                    color: root.tokens.inkPrimary
                }

                Repeater {
                    model: backend.categoryBreakdown
                    delegate: RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        Label {
                            text: modelData.category
                            Layout.fillWidth: true
                            color: root.tokens.inkPrimary
                        }
                        Label {
                            text: rootWin.formatIdr(modelData.total)
                            font.bold: true
                            color: root.tokens.accentPrimary
                        }
                    }
                }
            }
        }

        P5Card {
            Layout.fillWidth: true
            implicitHeight: 160
            tokens: root.tokens
            borderColor: root.tokens.accentPrimary
            tilted: !backend.reducedMotion
            tiltAngle: -0.3

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 10

                Label {
                    text: qsTr("FINANCIAL INDEPENDENCE TARGET SIMULATOR")
                    font.pixelSize: 14
                    font.bold: true
                    color: root.tokens.inkPrimary
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12
                    P5MoneyField {
                        id: fiLifestyleField
                        Layout.fillWidth: true
                        tokens: root.tokens
                        hintText: qsTr("Desired Monthly Lifestyle")
                        Component.onCompleted: setAmount(backend.monthlyEssentialExpenses > 0 ? backend.monthlyEssentialExpenses : 3000000)
                    }
                    P5TextField {
                        id: fiRateField
                        Layout.preferredWidth: 160
                        tokens: root.tokens
                        text: "4.0"
                        hintText: qsTr("Withdrawal Rate (%)")
                    }
                }

                Label {
                    readonly property int lifestyle: fiLifestyleField.amountValue
                    readonly property real rate: parseFloat(fiRateField.text) || 4.0
                    text: qsTr("Indicative FI Target: %1").arg(rootWin.formatIdr(backend.computeFiTarget(lifestyle, rate)))
                    font.pixelSize: 18
                    font.bold: true
                    color: root.tokens.accentPrimary
                }
            }
        }

        Item { height: 24 }
    }
}
