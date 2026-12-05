import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1180
    height: 740
    minimumWidth: 880
    minimumHeight: 560
    visible: true
    title: "Artaku"
    color: appTokens.bgCanvas

    DesignTokens {
        id: appTokens
        isSignature: backend.themeMode === "artaku"
        themeAccent: theme.accent
        themeAccentFg: theme.accentForeground
        themeRadius: theme.radius
        reducedMotion: backend.reducedMotion
    }

    Material.theme: Material.Dark
    Material.accent: appTokens.accentPrimary
    Material.roundedScale: appTokens.radiusCard

    property int currentTab: 0
    property bool helpVisible: false

    function formatIdr(amount) {
        var _lang = translator.language
        return "Rp " + Number(amount).toLocaleString(Qt.locale(), 'f', 0)
    }

    Shortcut { sequence: "1"; context: Qt.ApplicationShortcut; onActivated: win.currentTab = 0 }
    Shortcut { sequence: "2"; context: Qt.ApplicationShortcut; onActivated: win.currentTab = 1 }
    Shortcut { sequence: "3"; context: Qt.ApplicationShortcut; onActivated: win.currentTab = 2 }
    Shortcut { sequence: "4"; context: Qt.ApplicationShortcut; onActivated: win.currentTab = 3 }
    Shortcut { sequence: "5"; context: Qt.ApplicationShortcut; onActivated: win.currentTab = 4 }
    Shortcut { sequence: "6"; context: Qt.ApplicationShortcut; onActivated: win.currentTab = 5 }
    Shortcut { sequence: "7"; context: Qt.ApplicationShortcut; onActivated: win.currentTab = 6 }
    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequence: "Q"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }
    Shortcut { sequence: "N"; context: Qt.ApplicationShortcut; onActivated: win.currentTab === 2 ? goalDialog.open() : txDialog.open() }
    Shortcut { sequences: [StandardKey.Undo]; context: Qt.ApplicationShortcut; onActivated: backend.undo() }
    Shortcut { sequences: [StandardKey.Redo]; context: Qt.ApplicationShortcut; onActivated: backend.redo() }
    Shortcut { sequence: "Ctrl+E"; context: Qt.ApplicationShortcut; onActivated: backend.exportJson() }

    Item {
        id: rootContainer
        anchors.fill: parent
        focus: true
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        TapHandler {
            onTapped: rootContainer.forceActiveFocus()
        }

        RowLayout {
            anchors.fill: parent
            spacing: 0

            // Left Angled Rail (Persona 5 Navigation)
            Rectangle {
                Layout.preferredWidth: 244
                Layout.fillHeight: true
                color: appTokens.bgRail

                // Vertical accent slash border
                Rectangle {
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: 3
                    color: appTokens.accentPrimary
                }

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 10

                    // Brand Emblem + Skewed ARTAKU Plate
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Rectangle {
                            width: 48
                            height: 48
                            radius: appTokens.radiusChip
                            color: "#000000"
                            border.color: appTokens.accentPrimary
                            border.width: 2
                            rotation: -2
                            Image {
                                anchors.fill: parent
                                anchors.margins: 2
                                source: "qrc:/logo.png"
                                fillMode: Image.PreserveAspectFit
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            height: 40
                            radius: appTokens.radiusChip
                            color: appTokens.accentPrimary
                            border.color: appTokens.borderHard
                            border.width: 2
                            rotation: -1.5
                            Label {
                                anchors.centerIn: parent
                                text: "ARTAKU"
                                font.pixelSize: 18
                                font.bold: true
                                font.letterSpacing: 2.0
                                color: appTokens.inkOnAccent
                            }
                        }
                    }

                    Item { height: 10 }

                    Repeater {
                        model: [
                            qsTr("Overview"),
                            qsTr("Records"),
                            qsTr("Goals"),
                            qsTr("Roadmap"),
                            qsTr("AI Agents"),
                            qsTr("Reports"),
                            qsTr("Settings")
                        ]
                        delegate: P5NavItem {
                            required property int index
                            required property string modelData
                            Layout.fillWidth: true
                            tokens: appTokens
                            indexNumber: index + 1
                            label: modelData
                            active: win.currentTab === index
                            onClicked: win.currentTab = index
                        }
                    }

                    Item { Layout.fillHeight: true }

                    // Period Selector
                    Rectangle {
                        Layout.fillWidth: true
                        height: 38
                        radius: appTokens.radiusChip
                        color: appTokens.bgSurface
                        border.color: appTokens.borderSubtle
                        border.width: 1

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 6
                            anchors.rightMargin: 6
                            Button {
                                text: "<"
                                flat: true
                                implicitWidth: 32
                                Material.roundedScale: appTokens.radiusChip
                                onClicked: backend.prevMonth()
                            }
                            Label {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignHCenter
                                text: backend.selectedMonth
                                font.pixelSize: 13
                                font.bold: true
                                color: appTokens.inkPrimary
                            }
                            Button {
                                text: ">"
                                flat: true
                                implicitWidth: 32
                                Material.roundedScale: appTokens.radiusChip
                                onClicked: backend.nextMonth()
                            }
                        }
                    }

                    P5Button {
                        Layout.fillWidth: true
                        tokens: appTokens
                        text: qsTr("+ Record (N)")
                        primary: true
                        onClicked: { txDialog.editId = -1; txAmountField.setAmount(0); txDialog.open() }
                    }
                }
            }

            // Right Main Content Area
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0

                // Status / Error Banner
                Rectangle {
                    Layout.fillWidth: true
                    height: visible ? 36 : 0
                    visible: backend.statusMessage.length > 0 || backend.lastError.length > 0
                    color: backend.lastError.length > 0 ? "#4D171D" : "#15241B"
                    border.color: backend.lastError.length > 0 ? appTokens.statusDanger : appTokens.statusPositive
                    border.width: 1

                    Label {
                        anchors.centerIn: parent
                        text: backend.lastError.length > 0 ? backend.lastError : backend.statusMessage
                        font.pixelSize: 12
                        font.bold: true
                        color: appTokens.inkPrimary
                    }
                }

                StackLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    currentIndex: win.currentTab

                    OverviewView { rootWin: win; tokens: appTokens }
                    RecordsView {
                        rootWin: win; tokens: appTokens
                        onOpenNewTx: { txDialog.editId = -1; txAmountField.setAmount(0); txDialog.open() }
                        onOpenEditTx: function(tx) {
                            txDialog.editId = tx.id
                            txTypeBox.currentIndex = Math.max(0, txTypeBox.model.indexOf(tx.txType))
                            txDescField.text = tx.description
                            txAmountField.setAmount(tx.amount)
                            txCategoryField.text = tx.category
                            txDateField.text = tx.txDate
                            txDialog.open()
                        }
                    }
                    GoalsView {
                        rootWin: win; tokens: appTokens
                        onOpenNewGoal: {
                            goalDialog.editId = -1
                            goalCategoryField.setCategory("Emergency Fund")
                            goalTargetField.setAmount(0)
                            goalMonthlyField.setAmount(0)
                            goalPriorityField.text = "1"
                            goalDialog.open()
                        }
                        onOpenEditGoal: function(g) {
                            goalDialog.editId = g.id
                            goalNameField.text = g.name
                            goalCategoryField.setCategory(g.category)
                            goalTargetField.setAmount(g.targetAmount)
                            goalMonthlyField.setAmount(g.monthlyTarget)
                            goalPriorityField.text = String(g.priority || 1)
                            goalDialog.open()
                        }
                        onOpenContributeGoal: function(g) {
                            contributeDialog.goalId = g.id
                            contributeDialog.goalName = g.name
                            contributeAmountField.setAmount(g.monthlyTarget > 0 ? g.monthlyTarget : 100000)
                            contributeDialog.open()
                        }
                    }
                    RoadmapView { rootWin: win; tokens: appTokens }
                    AgentsView { rootWin: win; tokens: appTokens }
                    ReportsView { rootWin: win; tokens: appTokens }
                    SettingsView { rootWin: win; tokens: appTokens }
                }
            }
        }

        ShortcutOverlay {
            anchors.fill: parent
            visible: win.helpVisible
            rootWin: win
            tokens: appTokens
            onClosed: win.helpVisible = false
        }
    }

    P5Dialog {
        id: txDialog
        property var editId: -1
        tokens: appTokens
        title: editId > 0 ? qsTr("Edit Financial Record") : qsTr("New Financial Record")

        P5FormField {
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Transaction Type")
            P5ComboBox {
                id: txTypeBox
                Layout.fillWidth: true
                tokens: appTokens
                model: ["expense", "income", "savings_contribution", "investment_contribution", "debt_payment", "withdrawal"]
            }
        }
        P5FormField {
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Description")
            P5TextField {
                id: txDescField
                Layout.fillWidth: true
                tokens: appTokens
                hintText: qsTr("e.g. Monthly Salary, Lunch")
            }
        }
        P5FormField {
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Amount")
            P5MoneyField {
                id: txAmountField
                Layout.fillWidth: true
                tokens: appTokens
                hintText: qsTr("0")
            }
        }
        P5FormField {
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Category")
            P5TextField {
                id: txCategoryField
                Layout.fillWidth: true
                tokens: appTokens
                hintText: qsTr("e.g. Salary, Food & Living")
            }
        }
        P5FormField {
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Date (YYYY-MM-DD)")
            P5TextField {
                id: txDateField
                Layout.fillWidth: true
                tokens: appTokens
                text: Qt.formatDate(new Date(), "yyyy-MM-dd")
                hintText: qsTr("YYYY-MM-DD")
            }
        }
        P5FormField {
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Recurrence")
            P5ComboBox {
                id: txRecurrenceBox
                Layout.fillWidth: true
                tokens: appTokens
                model: ["none", "monthly", "yearly"]
            }
        }

        onAccepted: {
            var amt = txAmountField.amountValue
            if (amt > 0) {
                if (editId > 0) {
                    backend.updateTransaction(editId, amt, txDateField.text, txCategoryField.text,
                                              txDescField.text, txTypeBox.currentText, "confirmed", -1, "")
                } else {
                    backend.addTransaction(amt, txDateField.text, txCategoryField.text,
                                           txDescField.text, txTypeBox.currentText, "confirmed",
                                           txRecurrenceBox.currentText, -1, "")
                }
                txDescField.text = ""
                txAmountField.setAmount(0)
                txRecurrenceBox.currentIndex = 0
                editId = -1
            }
        }
    }

    P5Dialog {
        id: goalDialog
        property var editId: -1
        tokens: appTokens
        title: editId > 0 ? qsTr("Edit Financial Goal") : qsTr("New Financial Goal")

        P5FormField {
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Goal Name")
            P5TextField {
                id: goalNameField
                Layout.fillWidth: true
                tokens: appTokens
                hintText: qsTr("e.g. Emergency Fund, MacBook")
            }
        }
        P5FormField {
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Category")
            P5CategorySelector {
                id: goalCategoryField
                Layout.fillWidth: true
                tokens: appTokens
            }
        }
        P5FormField {
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Target Amount")
            P5MoneyField {
                id: goalTargetField
                Layout.fillWidth: true
                tokens: appTokens
                hintText: qsTr("0")
            }
        }
        P5FormField {
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Monthly Target")
            P5MoneyField {
                id: goalMonthlyField
                Layout.fillWidth: true
                tokens: appTokens
                hintText: qsTr("0")
            }
        }
        P5FormField {
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Priority (1 = highest)")
            P5TextField {
                id: goalPriorityField
                Layout.fillWidth: true
                tokens: appTokens
                text: "1"
                inputMethodHints: Qt.ImhDigitsOnly
                hintText: qsTr("1")
            }
        }

        onAccepted: {
            var target = goalTargetField.amountValue
            var monthly = goalMonthlyField.amountValue
            var prio = Math.max(1, parseInt(goalPriorityField.text, 10) || 1)
            var cat = goalCategoryField.currentCategory()
            if (editId > 0) {
                backend.updateGoal(editId, goalNameField.text, "", cat, target, monthly, "", prio)
            } else {
                backend.addGoal(goalNameField.text, "", cat, target, 0, monthly, "", prio)
            }
            goalNameField.text = ""
            goalCategoryField.setCategory("Emergency Fund")
            goalTargetField.setAmount(0)
            goalMonthlyField.setAmount(0)
            goalPriorityField.text = "1"
            editId = -1
        }
    }

    P5Dialog {
        id: contributeDialog
        property var goalId: -1
        property string goalName: ""
        tokens: appTokens
        dialogWidth: 420
        title: qsTr("Contribute to %1").arg(goalName)

        P5FormField {
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Contribution Amount")
            P5MoneyField {
                id: contributeAmountField
                Layout.fillWidth: true
                tokens: appTokens
                hintText: qsTr("0")
            }
        }
        P5FormField {
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Description (optional)")
            P5TextField {
                id: contributeNoteField
                Layout.fillWidth: true
                tokens: appTokens
                hintText: qsTr("e.g. Monthly saving")
            }
        }

        onAccepted: {
            var amt = contributeAmountField.amountValue
            if (goalId > 0 && amt > 0) {
                backend.contributeToGoal(goalId, amt, Qt.formatDate(new Date(), "yyyy-MM-dd"), contributeNoteField.text)
                contributeNoteField.text = ""
                contributeAmountField.setAmount(0)
            }
        }
    }
}
