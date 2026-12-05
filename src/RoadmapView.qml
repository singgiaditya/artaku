import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Item {
    id: root
    required property var rootWin
    required property var tokens
    property var draftAllocations: ({})

    function getDraftAmount(goalId, fallback) {
        return draftAllocations.hasOwnProperty(goalId) ? draftAllocations[goalId] : fallback
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            P5Header {
                Layout.fillWidth: true
                tokens: root.tokens
                title: qsTr("FINANCIAL ROADMAP & VERSIONS")
            }
            Label {
                text: qsTr("Active: %1 / Budget: %2")
                      .arg(rootWin.formatIdr(backend.totalRoadmapAllocation))
                      .arg(rootWin.formatIdr(backend.availableBudget))
                font.pixelSize: 13
                font.bold: true
                color: backend.roadmapOverBudget ? root.tokens.statusWarning : root.tokens.inkMuted
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: visible ? 40 : 0
            visible: backend.roadmapOverBudget
            radius: root.tokens.radiusCard
            color: "#3B2608"
            border.color: root.tokens.statusWarning
            border.width: 2

            Label {
                anchors.centerIn: parent
                text: qsTr("Warning: Total roadmap allocation exceeds available planning budget.")
                font.pixelSize: 13
                font.bold: true
                color: "#FDE68A"
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 16

            P5Card {
                Layout.fillWidth: true
                Layout.fillHeight: true
                tokens: root.tokens
                borderColor: root.tokens.borderHard
                tilted: !backend.reducedMotion
                tiltAngle: -0.25

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: qsTr("GOAL ALLOCATIONS")
                            font.pixelSize: 14
                            font.bold: true
                            color: root.tokens.inkPrimary
                        }
                        Item { Layout.fillWidth: true }
                        P5TextField {
                            id: reasonField
                            Layout.preferredWidth: 200
                            tokens: root.tokens
                            hintText: qsTr("Reason for change")
                        }
                        P5Button {
                            tokens: root.tokens
                            text: qsTr("Save Version")
                            primary: true
                            onClicked: {
                                var list = []
                                for (var i = 0; i < backend.goals.length; ++i) {
                                    var g = backend.goals[i]
                                    if (g.status === "archived") continue
                                    list.push({
                                        goalId: g.id,
                                        priority: g.priority,
                                        monthlyAllocation: root.getDraftAmount(g.id, g.monthlyTarget || 0)
                                    })
                                }
                                backend.saveRoadmapAllocations(list, reasonField.text.length > 0 ? reasonField.text : qsTr("Manual roadmap update"))
                                reasonField.text = ""
                            }
                        }
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 8
                        model: backend.goals
                        delegate: Item {
                            required property var modelData
                            width: ListView.view.width
                            height: 64
                            Rectangle {
                                anchors.fill: parent
                                radius: root.tokens.radiusChip
                                color: root.tokens.bgSurfaceElevated
                                border.color: root.tokens.borderSubtle
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.margins: 12
                                    spacing: 12
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 2
                                        Label {
                                            Layout.fillWidth: true
                                            text: "#" + modelData.priority + "  " + modelData.name
                                            font.pixelSize: 14
                                            font.bold: true
                                            color: root.tokens.inkPrimary
                                            elide: Text.ElideRight
                                        }
                                        Label {
                                            text: qsTr("Annual: %1").arg(rootWin.formatIdr(root.getDraftAmount(modelData.id, modelData.monthlyTarget || 0) * 12))
                                            font.pixelSize: 11
                                            color: root.tokens.inkMuted
                                        }
                                    }
                                    P5MoneyField {
                                        Layout.preferredWidth: 180
                                        tokens: root.tokens
                                        hintText: qsTr("Monthly")
                                        Component.onCompleted: setAmount(modelData.monthlyTarget || 0)
                                        onAmountEdited: function(newAmount) {
                                            var copy = Object.assign({}, root.draftAllocations)
                                            copy[modelData.id] = newAmount
                                            root.draftAllocations = copy
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            P5Card {
                Layout.preferredWidth: 330
                Layout.fillHeight: true
                tokens: root.tokens
                borderColor: root.tokens.borderSubtle
                tilted: !backend.reducedMotion
                tiltAngle: 0.25

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 10

                    Label {
                        text: qsTr("VERSION HISTORY")
                        font.pixelSize: 14
                        font.bold: true
                        color: root.tokens.inkPrimary
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 8
                        model: backend.roadmapVersions
                        delegate: Item {
                            required property var modelData
                            width: ListView.view.width
                            height: 76
                            Rectangle {
                                anchors.fill: parent
                                radius: root.tokens.radiusChip
                                color: root.tokens.bgSurfaceElevated
                                border.color: modelData.isActive ? root.tokens.accentPrimary : root.tokens.borderSubtle
                                border.width: modelData.isActive ? 2 : 1
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 2
                                        Label {
                                            Layout.fillWidth: true
                                            text: modelData.label + (modelData.isActive ? " (" + qsTr("Active") + ")" : "")
                                            font.pixelSize: 13
                                            font.bold: true
                                            color: root.tokens.inkPrimary
                                            elide: Text.ElideRight
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            text: (modelData.reason || modelData.source) + (modelData.agentName ? " • " + modelData.agentName : "")
                                            font.pixelSize: 11
                                            color: root.tokens.inkMuted
                                            elide: Text.ElideRight
                                        }
                                    }
                                    P5Button {
                                        tokens: root.tokens
                                        text: qsTr("Restore")
                                        visible: !modelData.isActive
                                        primary: false
                                        onClicked: backend.restoreRoadmapVersion(modelData.id)
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
