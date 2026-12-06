import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Item {
    id: root
    required property var rootWin
    required property var tokens
    signal openNewGoal()
    signal openEditGoal(var goal)
    signal openContributeGoal(var goal)
    signal openCompleteGoal(var goal)
    signal openWithdrawGoal(var goal)
    signal openTransferGoal(var goal)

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
                title: qsTr("FINANCIAL GOALS")
            }
            P5Button {
                tokens: root.tokens
                text: qsTr("+ New Goal (N)")
                primary: true
                onClicked: root.openNewGoal()
            }
        }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 12
            model: backend.goals

            delegate: Item {
                required property int index
                required property var modelData
                width: ListView.view.width
                height: 124

                P5Card {
                    anchors.fill: parent
                    anchors.margins: 4
                    tokens: root.tokens
                    borderColor: modelData.status === "completed"
                                 ? root.tokens.statusPositive
                                 : (modelData.status === "paused" ? root.tokens.borderSubtle : root.tokens.borderHard)
                    tilted: !backend.reducedMotion
                    tiltAngle: (index % 2 === 0) ? -0.35 : 0.35

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 8

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10
                            Label {
                                Layout.fillWidth: true
                                text: "#" + modelData.priority + "  " + modelData.name.toUpperCase() + " (" + modelData.category + ")"
                                font.pixelSize: 15
                                font.bold: true
                                color: modelData.status === "completed" ? root.tokens.inkMuted : root.tokens.inkPrimary
                                elide: Text.ElideRight
                            }
                            Rectangle {
                                radius: root.tokens.radiusChip
                                color: modelData.goalType === "reserve" ? root.tokens.statusInfo : root.tokens.bgSurfaceElevated
                                border.color: modelData.goalType === "reserve" ? root.tokens.statusInfo : root.tokens.borderSubtle
                                implicitWidth: typeBadgeLabel.implicitWidth + 12
                                implicitHeight: 22
                                Label {
                                    id: typeBadgeLabel
                                    anchors.centerIn: parent
                                    text: modelData.goalType === "reserve" ? qsTr("RESERVE") : qsTr("PURCHASE")
                                    font.pixelSize: 10
                                    font.bold: true
                                    color: modelData.goalType === "reserve" ? root.tokens.inkOnAccent : root.tokens.inkMuted
                                }
                            }
                            Rectangle {
                                visible: modelData.status === "completed" || modelData.status === "paused"
                                radius: root.tokens.radiusChip
                                color: modelData.status === "completed" ? root.tokens.statusPositive : root.tokens.statusWarning
                                implicitWidth: statusBadgeLabel.implicitWidth + 12
                                implicitHeight: 22
                                Label {
                                    id: statusBadgeLabel
                                    anchors.centerIn: parent
                                    text: modelData.status === "completed" ? qsTr("COMPLETED") : qsTr("PAUSED")
                                    font.pixelSize: 10
                                    font.bold: true
                                    color: root.tokens.inkOnAccent
                                }
                            }
                            Label {
                                text: modelData.status === "completed"
                                      ? qsTr("Purchased / Paid")
                                      : (modelData.estimatedMonths >= 0
                                         ? qsTr("%n months left", "", modelData.estimatedMonths)
                                         : qsTr("No monthly target"))
                                font.pixelSize: 12
                                font.bold: true
                                color: modelData.status === "completed" ? root.tokens.statusPositive : root.tokens.accentPrimary
                            }
                            P5Button {
                                visible: modelData.status !== "completed"
                                tokens: root.tokens
                                text: qsTr("Contribute")
                                primary: true
                                onClicked: root.openContributeGoal(modelData)
                            }
                            P5Button {
                                visible: modelData.status !== "completed" && (modelData.currentAmount || 0) > 0
                                tokens: root.tokens
                                text: qsTr("Withdraw")
                                primary: false
                                onClicked: root.openWithdrawGoal(modelData)
                            }
                            P5Button {
                                visible: modelData.status !== "completed" && (modelData.currentAmount || 0) > 0 && backend.activeGoals.length > 1
                                tokens: root.tokens
                                text: qsTr("Transfer")
                                primary: false
                                onClicked: root.openTransferGoal(modelData)
                            }
                            P5Button {
                                visible: modelData.status !== "completed" && modelData.goalType !== "reserve"
                                tokens: root.tokens
                                text: qsTr("Complete")
                                primary: false
                                onClicked: root.openCompleteGoal(modelData)
                            }
                            P5Button {
                                tokens: root.tokens
                                text: qsTr("Edit")
                                primary: false
                                onClicked: root.openEditGoal(modelData)
                            }
                            P5Button {
                                visible: modelData.status !== "completed"
                                tokens: root.tokens
                                text: modelData.status === "paused" ? qsTr("Resume") : qsTr("Pause")
                                primary: false
                                onClicked: backend.setGoalStatus(modelData.id, modelData.status === "paused" ? "active" : "paused")
                            }
                            P5Button {
                                visible: modelData.status === "completed"
                                tokens: root.tokens
                                text: qsTr("Reopen")
                                primary: false
                                onClicked: backend.setGoalStatus(modelData.id, "active")
                            }
                        }

                        ProgressBar {
                            Layout.fillWidth: true
                            from: 0
                            to: 100
                            value: modelData.progressPercent || 0
                            Material.accent: modelData.status === "completed" ? root.tokens.statusPositive : root.tokens.accentPrimary
                        }

                        Label {
                            Layout.fillWidth: true
                            text: {
                                var base = rootWin.formatIdr(modelData.currentAmount) + " / " + rootWin.formatIdr(modelData.targetAmount) +
                                           " (" + Number(modelData.progressPercent || 0).toLocaleString(Qt.locale(), 'f', 1) + "%)"
                                if (modelData.status === "completed" && (modelData.paidAmount || 0) > 0) {
                                    var diff = (modelData.targetAmount || 0) - modelData.paidAmount
                                    var diffText = diff > 0
                                                   ? qsTr("Saved %1").arg(rootWin.formatIdr(diff))
                                                   : (diff < 0 ? qsTr("Over by %1").arg(rootWin.formatIdr(Math.abs(diff))) : qsTr("Exact match"))
                                    return base + "  •  " + qsTr("Paid: %1").arg(rootWin.formatIdr(modelData.paidAmount)) + " (" + diffText + ")"
                                }
                                return base
                            }
                            font.pixelSize: 12
                            color: root.tokens.inkMuted
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }
    }
}
