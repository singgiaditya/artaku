import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Item {
    id: root
    required property var rootWin
    required property var tokens
    property bool showAudit: false

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            P5Header {
                Layout.fillWidth: true
                tokens: root.tokens
                title: qsTr("ANTIGRAVITY CHAT ROOM")
            }
            P5Button {
                tokens: root.tokens
                text: root.showAudit ? qsTr("Chat Room") : qsTr("Audit Log")
                primary: false
                onClicked: root.showAudit = !root.showAudit
            }
            P5Button {
                tokens: root.tokens
                text: qsTr("Install Skill")
                primary: false
                onClicked: backend.installAgentSkill()
            }
        }

        // Main Workspace: Sessions Panel (Left) + Chat Room & Proposals (Right)
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 16
            visible: !root.showAudit

            // Sessions Panel
            P5Card {
                Layout.preferredWidth: 236
                Layout.fillHeight: true
                tokens: root.tokens
                borderColor: root.tokens.borderSubtle
                showStripe: false

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        P5TextField {
                            id: newSessionTitleField
                            Layout.fillWidth: true
                            tokens: root.tokens
                            hintText: qsTr("Session title...")
                            onAccepted: {
                                backend.createAiSession(newSessionTitleField.text)
                                newSessionTitleField.text = ""
                            }
                        }
                        P5Button {
                            tokens: root.tokens
                            text: "+"
                            implicitWidth: 40
                            primary: true
                            onClicked: {
                                backend.createAiSession(newSessionTitleField.text)
                                newSessionTitleField.text = ""
                            }
                        }
                    }

                    Label {
                        text: qsTr("SESSIONS")
                        font.pixelSize: 11
                        font.bold: true
                        font.letterSpacing: 1
                        color: root.tokens.inkMuted
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 8
                        model: backend.aiSessions
                        delegate: Item {
                            required property var modelData
                            readonly property bool isSelected: modelData.id === backend.activeAiSessionId
                            width: ListView.view.width
                            height: 58

                            Rectangle {
                                anchors.fill: parent
                                radius: root.tokens.radiusChip
                                color: isSelected ? root.tokens.bgSurfaceElevated : root.tokens.bgRail
                                border.color: isSelected ? root.tokens.accentPrimary : root.tokens.borderSubtle
                                border.width: isSelected ? 2 : 1

                                ColumnLayout {
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    spacing: 2
                                    Label {
                                        Layout.fillWidth: true
                                        text: modelData.title
                                        font.pixelSize: 13
                                        font.bold: isSelected
                                        color: root.tokens.inkPrimary
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        text: qsTr("%n msgs", "", modelData.messageCount)
                                        font.pixelSize: 10
                                        color: isSelected ? root.tokens.accentPrimary : root.tokens.inkMuted
                                    }
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: backend.selectAiSession(modelData.id)
                                }
                            }
                        }
                    }
                }
            }

            // Right: Chat Thread + Pending Proposals + Composer
            P5Card {
                Layout.fillWidth: true
                Layout.fillHeight: true
                tokens: root.tokens
                borderColor: root.tokens.borderHard
                showStripe: false

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 10

                    // Pending Proposals Banner/List (if any)
                    Repeater {
                        model: backend.pendingProposals
                        delegate: P5Card {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 145 + (modelData.diffs ? modelData.diffs.length * 22 : 0)
                            tokens: root.tokens
                            fillColor: root.tokens.bgSurfaceElevated
                            borderColor: root.tokens.accentPrimary
                            tilted: !backend.reducedMotion
                            tiltAngle: -0.3

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 6

                                RowLayout {
                                    Layout.fillWidth: true
                                    Label {
                                        Layout.fillWidth: true
                                        text: modelData.agentName.toUpperCase() + " — " + modelData.summary
                                        font.pixelSize: 14
                                        font.bold: true
                                        color: root.tokens.inkPrimary
                                        elide: Text.ElideRight
                                    }
                                    P5Button {
                                        tokens: root.tokens
                                        text: qsTr("Reject")
                                        primary: false
                                        onClicked: backend.rejectProposal(modelData.id)
                                    }
                                    P5Button {
                                        tokens: root.tokens
                                        text: qsTr("Approve")
                                        primary: true
                                        onClicked: backend.approveProposal(modelData.id)
                                    }
                                }

                                Label {
                                    Layout.fillWidth: true
                                    text: modelData.reasoning
                                    font.pixelSize: 12
                                    color: root.tokens.inkMuted
                                    wrapMode: Text.WordWrap
                                    maximumLineCount: 2
                                    elide: Text.ElideRight
                                }

                                Repeater {
                                    model: modelData.diffs || []
                                    delegate: RowLayout {
                                        required property var modelData
                                        Layout.fillWidth: true
                                        Label {
                                            Layout.fillWidth: true
                                            text: modelData.isOperation
                                                  ? ("• " + modelData.label)
                                                  : ("• " + modelData.goalName)
                                            font.pixelSize: 12
                                            font.bold: true
                                            color: modelData.isOperation
                                                   ? (modelData.delta < 0 ? root.tokens.statusWarning : root.tokens.statusPositive)
                                                   : root.tokens.inkPrimary
                                            elide: Text.ElideRight
                                        }
                                        Label {
                                            visible: !modelData.isOperation
                                            text: rootWin.formatIdr(modelData.currentAllocation) + "  ->  " + rootWin.formatIdr(modelData.proposedAllocation)
                                            font.pixelSize: 12
                                            font.bold: true
                                            color: modelData.delta >= 0 ? root.tokens.statusPositive : root.tokens.statusWarning
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // Chat Messages Thread (Markdown + Live Streaming Footer + Smart Auto-Scroll)
                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        ListView {
                            id: chatList
                            anchors.fill: parent
                            clip: true
                            boundsBehavior: Flickable.StopAtBounds
                            spacing: 10
                            model: backend.aiMessages

                            property bool autoScroll: true
                            property bool hasUnread: false
                            readonly property real distanceFromBottom: (originY + contentHeight) - (contentY + height)
                            readonly property bool nearBottom: atYEnd || contentHeight <= height || distanceFromBottom <= 40
                            readonly property bool farFromBottom: !atYEnd && contentHeight > height && distanceFromBottom > 160

                            onVisibleChanged: {
                                if (visible && autoScroll)
                                    Qt.callLater(positionViewAtEnd)
                            }
                            onHeightChanged: {
                                if (autoScroll && height > 0)
                                    Qt.callLater(positionViewAtEnd)
                            }
                            onContentYChanged: {
                                if (dragging || flicking)
                                    autoScroll = nearBottom
                                if (nearBottom)
                                    hasUnread = false
                            }
                            onMovementEnded: {
                                autoScroll = nearBottom
                                if (autoScroll)
                                    hasUnread = false
                            }
                            onCountChanged: {
                                if (autoScroll)
                                    Qt.callLater(positionViewAtEnd)
                                else
                                    hasUnread = true
                            }

                            delegate: Item {
                                required property var modelData
                                readonly property bool isUser: modelData.sender === "user"
                                width: ListView.view.width
                                height: msgCol.implicitHeight + 24

                                Rectangle {
                                    width: Math.min(parent.width * 0.85, Math.max(220, msgCol.implicitWidth + 28))
                                    height: msgCol.implicitHeight + 18
                                    anchors.right: isUser ? parent.right : undefined
                                    anchors.left: isUser ? undefined : parent.left
                                    radius: root.tokens.radiusChip
                                    color: isUser ? root.tokens.bgSurfaceElevated : root.tokens.bgRail
                                    border.color: isUser ? root.tokens.accentPrimary : root.tokens.borderHard
                                    border.width: 2

                                    ColumnLayout {
                                        id: msgCol
                                        anchors.fill: parent
                                        anchors.margins: 10
                                        spacing: 4
                                        Label {
                                            text: isUser ? qsTr("YOU") : qsTr("ANTIGRAVITY // ADVISOR")
                                            font.pixelSize: 10
                                            font.bold: true
                                            color: root.tokens.accentPrimary
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            text: modelData.content
                                            textFormat: Text.MarkdownText
                                            linkColor: root.tokens.accentPrimary
                                            font.pixelSize: 13
                                            color: root.tokens.inkPrimary
                                            wrapMode: Text.WordWrap
                                        }
                                    }
                                }
                            }

                            footer: Item {
                                width: chatList.width
                                height: backend.aiBusy ? (streamCol.implicitHeight + 28) : 0
                                visible: backend.aiBusy

                                Rectangle {
                                    width: Math.min(parent.width * 0.85, Math.max(240, streamCol.implicitWidth + 28))
                                    height: streamCol.implicitHeight + 18
                                    anchors.left: parent.left
                                    anchors.top: parent.top
                                    anchors.topMargin: 8
                                    radius: root.tokens.radiusChip
                                    color: root.tokens.bgRail
                                    border.color: root.tokens.accentPrimary
                                    border.width: 2

                                    ColumnLayout {
                                        id: streamCol
                                        anchors.fill: parent
                                        anchors.margins: 10
                                        spacing: 4
                                        Label {
                                            text: qsTr("ANTIGRAVITY // STREAMING...")
                                            font.pixelSize: 10
                                            font.bold: true
                                            color: root.tokens.accentPrimary
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            text: backend.aiStreamingText.length > 0 ? backend.aiStreamingText : "..."
                                            textFormat: Text.MarkdownText
                                            linkColor: root.tokens.accentPrimary
                                            font.pixelSize: 13
                                            color: root.tokens.inkPrimary
                                            wrapMode: Text.WordWrap
                                            onTextChanged: {
                                                if (chatList.autoScroll)
                                                    Qt.callLater(chatList.positionViewAtEnd)
                                                else if (backend.aiStreamingText.length > 0)
                                                    chatList.hasUnread = true
                                            }
                                        }
                                    }
                                }
                            }

                            WheelHandler {
                                onWheel: function(event) {
                                    if (event.angleDelta.y > 0)
                                        chatList.autoScroll = false
                                    else
                                        Qt.callLater(function() {
                                            if (chatList.nearBottom) {
                                                chatList.autoScroll = true
                                                chatList.hasUnread = false
                                            }
                                        })
                                }
                            }
                        }

                        // Jump-to-bottom button: shown only when far from bottom or unread message arrives
                        P5Button {
                            anchors.right: parent.right
                            anchors.bottom: parent.bottom
                            anchors.margins: 12
                            visible: chatList.farFromBottom || chatList.hasUnread
                            tokens: root.tokens
                            text: chatList.hasUnread ? ("v " + qsTr("New message")) : ("v " + qsTr("Bottom"))
                            primary: true
                            onClicked: {
                                chatList.autoScroll = true
                                chatList.hasUnread = false
                                chatList.positionViewAtEnd()
                            }
                        }
                    }

                    // Bottom Multiline Chat Composer (Enter = Send, Shift+Enter = Newline)
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: Math.min(120, Math.max(46, aiPromptField.contentHeight + 18))
                            radius: root.tokens.radiusChip
                            color: root.tokens.bgSurfaceElevated
                            border.color: aiPromptField.activeFocus ? root.tokens.accentPrimary : root.tokens.borderSubtle
                            border.width: aiPromptField.activeFocus ? 2 : 1

                            ScrollView {
                                anchors.fill: parent
                                anchors.margins: 4
                                TextArea {
                                    id: aiPromptField
                                    placeholderText: (activeFocus || text.length > 0) ? "" : qsTr("Ask Antigravity...")
                                    placeholderTextColor: root.tokens.inkMuted
                                    wrapMode: TextEdit.Wrap
                                    color: root.tokens.inkPrimary
                                    font.pixelSize: 13
                                    background: Item {}
                                    Keys.onEscapePressed: focus = false
                                    Keys.onReturnPressed: function(event) {
                                        if (event.modifiers & Qt.ShiftModifier) {
                                            event.accepted = false
                                        } else {
                                            event.accepted = true
                                            if (!backend.aiBusy && text.trim().length > 0) {
                                                chatList.autoScroll = true
                                                chatList.hasUnread = false
                                                backend.askAiAgent(text)
                                                text = ""
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        P5Button {
                            Layout.alignment: Qt.AlignBottom
                            tokens: root.tokens
                            text: backend.aiBusy ? qsTr("Thinking...") : qsTr("Send")
                            enabled: !backend.aiBusy
                            primary: true
                            onClicked: {
                                if (aiPromptField.text.trim().length > 0) {
                                    chatList.autoScroll = true
                                    chatList.hasUnread = false
                                    backend.askAiAgent(aiPromptField.text)
                                    aiPromptField.text = ""
                                }
                            }
                        }
                    }
                }
            }
        }

        // Audit Log Panel (when toggled)
        P5Card {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.showAudit
            tokens: root.tokens
            borderColor: root.tokens.borderSubtle

            ListView {
                anchors.fill: parent
                anchors.margins: 16
                clip: true
                spacing: 8
                model: backend.auditLogs
                delegate: Item {
                    required property var modelData
                    width: ListView.view.width
                    height: 54
                    Rectangle {
                        anchors.fill: parent
                        radius: root.tokens.radiusChip
                        color: root.tokens.bgSurfaceElevated
                        border.color: root.tokens.borderSubtle
                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            Label {
                                Layout.fillWidth: true
                                text: modelData.actor + "  •  " + modelData.action + (modelData.detail ? "  (" + modelData.detail + ")" : "")
                                font.pixelSize: 12
                                font.bold: true
                                color: root.tokens.inkPrimary
                                elide: Text.ElideRight
                            }
                            Label {
                                text: modelData.createdAt
                                font.pixelSize: 11
                                color: root.tokens.inkMuted
                            }
                        }
                    }
                }
            }
        }
    }
}
