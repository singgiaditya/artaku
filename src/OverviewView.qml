import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ScrollView {
    id: root
    required property var rootWin
    required property var tokens
    signal openCashOnHand()
    contentWidth: availableWidth

    ColumnLayout {
        width: root.availableWidth - 48
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 20

        Item { height: 14 }

        P5Header {
            Layout.fillWidth: true
            tokens: root.tokens
            title: qsTr("FINANCIAL COMMAND CENTER")
            subtitle: backend.selectedMonth
        }

        // Actual Cash-on-Hand Card (kept distinct from Monthly Budget)
        P5Card {
            Layout.fillWidth: true
            implicitHeight: 92
            tokens: root.tokens
            accentStripeColor: root.tokens.statusInfo
            borderColor: root.tokens.borderHard
            tilted: !backend.reducedMotion
            tiltAngle: 0.25

            RowLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 16

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4
                    Label {
                        text: qsTr("CASH ON HAND (ACTUAL BALANCE)")
                        font.pixelSize: 11
                        font.bold: true
                        font.letterSpacing: 0.8
                        color: root.tokens.inkMuted
                    }
                    Label {
                        text: rootWin.formatIdr(backend.cashOnHand)
                        font.pixelSize: 24
                        font.bold: true
                        color: root.tokens.inkPrimary
                    }
                }

                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: backend.cashOnHandUpdatedAt.length > 0
                          ? qsTr("Last updated: %1 • Separate from Monthly Budget").arg(backend.cashOnHandUpdatedAt)
                          : qsTr("Actual money held now • Separate from Monthly Budget")
                    font.pixelSize: 12
                    color: root.tokens.inkMuted
                }

                P5Button {
                    tokens: root.tokens
                    text: qsTr("Update Cash on Hand")
                    primary: false
                    onClicked: root.openCashOnHand()
                }
            }
        }

        // 6 Alternating-Tilt KPI Cards
        GridLayout {
            Layout.fillWidth: true
            columns: 3
            columnSpacing: 18
            rowSpacing: 18

            Repeater {
                model: [
                    { title: qsTr("MONTHLY INCOME"), value: rootWin.formatIdr(backend.monthlyIncome), accent: root.tokens.statusPositive, tilt: -0.8 },
                    { title: qsTr("MONTHLY EXPENSES"), value: rootWin.formatIdr(backend.monthlyExpenses), accent: root.tokens.statusWarning, tilt: 0.6 },
                    { title: qsTr("MONTHLY CASH FLOW"), value: rootWin.formatIdr(backend.monthlyCashFlow), accent: root.tokens.accentPrimary, tilt: -0.6 },
                    { title: qsTr("AVAILABLE BUDGET"), value: rootWin.formatIdr(backend.availableBudget), accent: root.tokens.accentPrimary, tilt: 0.5 },
                    { title: qsTr("TOTAL SAVINGS"), value: rootWin.formatIdr(backend.totalSavings), accent: root.tokens.statusPositive, tilt: -0.7 },
                    { title: qsTr("EMERGENCY COVERAGE"), value: Number(backend.emergencyFundCoverage).toLocaleString(Qt.locale(), 'f', 1) + " " + qsTr("months"), accent: root.tokens.statusInfo, tilt: 0.6 }
                ]
                delegate: P5Card {
                    required property var modelData
                    Layout.fillWidth: true
                    implicitHeight: 108
                    tokens: root.tokens
                    accentStripeColor: modelData.accent
                    borderColor: root.tokens.borderHard
                    tilted: !backend.reducedMotion
                    tiltAngle: modelData.tilt

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 6

                        Label {
                            Layout.fillWidth: true
                            text: modelData.title
                            font.pixelSize: 11
                            font.bold: true
                            font.letterSpacing: 0.8
                            color: root.tokens.inkMuted
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            text: modelData.value
                            font.pixelSize: 22
                            font.bold: true
                            color: root.tokens.inkPrimary
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }

        Label {
            text: qsTr("ACTIVE GOALS // ROADMAP TARGETS")
            font.pixelSize: 15
            font.bold: true
            font.letterSpacing: 1.2
            color: root.tokens.inkPrimary
        }

        Repeater {
            model: backend.activeGoals
            delegate: P5Card {
                required property int index
                required property var modelData
                Layout.fillWidth: true
                implicitHeight: 88
                tokens: root.tokens
                borderColor: index === 0 ? root.tokens.borderHard : root.tokens.borderSubtle
                tilted: !backend.reducedMotion
                tiltAngle: (index % 2 === 0) ? -0.4 : 0.4

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 8

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12
                        Label {
                            Layout.fillWidth: true
                            text: "#" + modelData.priority + "  " + modelData.name.toUpperCase()
                            font.pixelSize: 14
                            font.bold: true
                            color: root.tokens.inkPrimary
                            elide: Text.ElideRight
                        }
                        Label {
                            text: (modelData.estimatedMonths >= 0
                                   ? qsTr("%n months left", "", modelData.estimatedMonths)
                                   : qsTr("No monthly target"))
                                  + "  •  " + rootWin.formatIdr(modelData.currentAmount)
                                  + " / " + rootWin.formatIdr(modelData.targetAmount)
                                  + " (" + Number(modelData.progressPercent || 0).toLocaleString(Qt.locale(), 'f', 0) + "%)"
                            font.pixelSize: 12
                            font.bold: true
                            color: root.tokens.inkMuted
                            elide: Text.ElideLeft
                        }
                    }

                    ProgressBar {
                        Layout.fillWidth: true
                        from: 0
                        to: 100
                        value: modelData.progressPercent || 0
                        Material.accent: root.tokens.accentPrimary
                    }
                }
            }
        }

        Item { height: 24 }
    }
}
