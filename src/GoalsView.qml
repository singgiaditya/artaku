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
                    borderColor: root.tokens.borderHard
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
                                color: root.tokens.inkPrimary
                                elide: Text.ElideRight
                            }
                            Label {
                                text: modelData.estimatedMonths >= 0
                                      ? qsTr("%n months left", "", modelData.estimatedMonths)
                                      : qsTr("No monthly target")
                                font.pixelSize: 12
                                font.bold: true
                                color: root.tokens.accentPrimary
                            }
                            P5Button {
                                tokens: root.tokens
                                text: qsTr("Contribute")
                                primary: true
                                onClicked: root.openContributeGoal(modelData)
                            }
                            P5Button {
                                tokens: root.tokens
                                text: qsTr("Edit")
                                primary: false
                                onClicked: root.openEditGoal(modelData)
                            }
                            P5Button {
                                tokens: root.tokens
                                text: modelData.status === "paused" ? qsTr("Resume") : qsTr("Pause")
                                primary: false
                                onClicked: backend.setGoalStatus(modelData.id, modelData.status === "paused" ? "active" : "paused")
                            }
                        }

                        ProgressBar {
                            Layout.fillWidth: true
                            from: 0
                            to: 100
                            value: modelData.progressPercent || 0
                            Material.accent: root.tokens.accentPrimary
                        }

                        Label {
                            Layout.fillWidth: true
                            text: rootWin.formatIdr(modelData.currentAmount) + " / " + rootWin.formatIdr(modelData.targetAmount) +
                                  " (" + Number(modelData.progressPercent || 0).toLocaleString(Qt.locale(), 'f', 1) + "%)"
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
