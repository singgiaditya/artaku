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

                    OverviewView {
                        rootWin: win; tokens: appTokens
                        onOpenCashOnHand: {
                            cashOnHandAmountField.setAmount(backend.cashOnHand)
                            cashOnHandLogCheck.checked = false
                            cashOnHandCategoryField.text = "Other"
                            cashOnHandNoteField.text = ""
                            cashOnHandDialog.open()
                        }
                    }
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
                        onOpenCashOnHand: {
                            cashOnHandAmountField.setAmount(backend.cashOnHand)
                            cashOnHandLogCheck.checked = false
                            cashOnHandCategoryField.text = "Other"
                            cashOnHandNoteField.text = ""
                            cashOnHandDialog.open()
                        }
                    }
                    GoalsView {
                        rootWin: win; tokens: appTokens
                        onOpenNewGoal: {
                            goalDialog.editId = -1
                            goalCategoryField.setCategory("Emergency Fund")
                            goalTypeBox.currentIndex = 1
                            goalTargetField.setAmount(0)
                            goalMonthlyField.setAmount(0)
                            goalPriorityField.text = "1"
                            goalDialog.open()
                        }
                        onOpenEditGoal: function(g) {
                            goalDialog.editId = g.id
                            goalNameField.text = g.name
                            goalCategoryField.setCategory(g.category)
                            goalTypeBox.currentIndex = (g.goalType === "reserve") ? 1 : 0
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
                        onOpenCompleteGoal: function(g) {
                            completeGoalDialog.goalId = g.id
                            completeGoalDialog.goalName = g.name
                            completeGoalDialog.goalTargetAmount = g.targetAmount || 0
                            completeRecordExpenseCheck.checked = true
                            completeDeductCashCheck.checked = false
                            completeAmountField.setAmount(g.targetAmount > 0 ? g.targetAmount : g.currentAmount)
                            completeNoteField.text = qsTr("Paid: %1").arg(g.name)
                            completeGoalDialog.open()
                        }
                        onOpenWithdrawGoal: function(g) {
                            withdrawGoalDialog.goalId = g.id
                            withdrawGoalDialog.goalName = g.name
                            withdrawGoalDialog.goalCurrentAmount = g.currentAmount || 0
                            withdrawAmountField.setAmount(0)
                            withdrawReasonField.text = ""
                            withdrawLogExpenseCheck.checked = true
                            withdrawAddCashCheck.checked = false
                            withdrawGoalDialog.open()
                        }
                        onOpenTransferGoal: function(g) {
                            transferGoalDialog.fromGoalId = g.id
                            transferGoalDialog.fromGoalName = g.name
                            transferGoalDialog.fromGoalCurrent = g.currentAmount || 0
                            var destList = []
                            for (var i = 0; i < backend.activeGoals.length; ++i) {
                                var ag = backend.activeGoals[i]
                                if (ag.id !== g.id) destList.push(ag)
                            }
                            transferGoalDialog.destGoals = destList
                            transferDestBox.model = destList.map(function(item) { return item.name + " (#" + item.priority + ")" })
                            transferDestBox.currentIndex = 0
                            transferAmountField.setAmount(0)
                            transferReasonField.text = ""
                            transferGoalDialog.open()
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
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Goal Type")
            P5ComboBox {
                id: goalTypeBox
                Layout.fillWidth: true
                tokens: appTokens
                model: ["purchase", "reserve"]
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
            var gtype = goalTypeBox.currentText || "purchase"
            if (editId > 0) {
                backend.updateGoal(editId, goalNameField.text, "", cat, target, monthly, "", prio, gtype)
            } else {
                backend.addGoal(goalNameField.text, "", cat, target, 0, monthly, "", prio, gtype)
            }
            goalNameField.text = ""
            goalCategoryField.setCategory("Emergency Fund")
            goalTypeBox.currentIndex = 0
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

    P5Dialog {
        id: completeGoalDialog
        property var goalId: -1
        property string goalName: ""
        property var goalTargetAmount: 0
        tokens: appTokens
        dialogWidth: 460
        title: qsTr("Complete Goal: %1").arg(goalName)

        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTr("Mark this goal as completed (item, service, or payment has been bought/paid).")
            font.pixelSize: 13
            color: appTokens.inkMuted
        }

        P5FormField {
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Actual Paid Amount")
            P5MoneyField {
                id: completeAmountField
                Layout.fillWidth: true
                tokens: appTokens
                hintText: qsTr("0")
            }
        }

        Label {
            readonly property var diff: completeGoalDialog.goalTargetAmount - completeAmountField.amountValue
            Layout.fillWidth: true
            text: qsTr("Target: %1").arg(win.formatIdr(completeGoalDialog.goalTargetAmount)) + "  •  " +
                  (diff > 0 ? qsTr("Saved %1").arg(win.formatIdr(diff))
                            : (diff < 0 ? qsTr("Over by %1").arg(win.formatIdr(Math.abs(diff))) : qsTr("Exact match")))
            font.pixelSize: 12
            font.bold: true
            color: diff >= 0 ? appTokens.statusPositive : appTokens.statusWarning
        }

        P5CheckBox {
            id: completeRecordExpenseCheck
            Layout.fillWidth: true
            tokens: appTokens
            checked: true
            text: qsTr("Record purchase / payment as expense in Records")
        }

        P5CheckBox {
            id: completeDeductCashCheck
            Layout.fillWidth: true
            tokens: appTokens
            checked: false
            text: qsTr("Deduct paid amount from Cash on Hand")
        }

        P5FormField {
            visible: completeRecordExpenseCheck.checked
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Description (optional)")
            P5TextField {
                id: completeNoteField
                Layout.fillWidth: true
                tokens: appTokens
                hintText: qsTr("e.g. Paid in full")
            }
        }

        onAccepted: {
            if (goalId > 0) {
                backend.completeGoal(goalId, completeAmountField.amountValue, completeRecordExpenseCheck.checked,
                                     completeDeductCashCheck.checked, Qt.formatDate(new Date(), "yyyy-MM-dd"),
                                     completeNoteField.text)
                completeNoteField.text = ""
                completeAmountField.setAmount(0)
            }
        }
    }

    P5Dialog {
        id: withdrawGoalDialog
        property var goalId: -1
        property string goalName: ""
        property var goalCurrentAmount: 0
        tokens: appTokens
        dialogWidth: 460
        title: qsTr("Withdraw from %1").arg(goalName)

        Label {
            Layout.fillWidth: true
            text: qsTr("Available in goal: %1").arg(win.formatIdr(goalCurrentAmount))
            font.pixelSize: 13
            font.bold: true
            color: appTokens.statusInfo
        }

        P5FormField {
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Withdrawal Amount")
            P5MoneyField {
                id: withdrawAmountField
                Layout.fillWidth: true
                tokens: appTokens
                hintText: qsTr("0")
            }
        }

        P5FormField {
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Reason (Required)")
            P5TextField {
                id: withdrawReasonField
                Layout.fillWidth: true
                tokens: appTokens
                hintText: qsTr("e.g. Urgent medical expense")
            }
        }

        P5CheckBox {
            id: withdrawLogExpenseCheck
            Layout.fillWidth: true
            tokens: appTokens
            checked: true
            text: qsTr("Log as expense in Records")
        }

        P5CheckBox {
            id: withdrawAddCashCheck
            visible: !withdrawLogExpenseCheck.checked
            Layout.fillWidth: true
            tokens: appTokens
            checked: false
            text: qsTr("Add withdrawn funds to Cash on Hand")
        }

        onAccepted: {
            if (goalId > 0 && withdrawAmountField.amountValue > 0) {
                backend.withdrawFromGoal(goalId, withdrawAmountField.amountValue, withdrawReasonField.text,
                                         Qt.formatDate(new Date(), "yyyy-MM-dd"),
                                         withdrawAddCashCheck.checked, withdrawLogExpenseCheck.checked)
                withdrawAmountField.setAmount(0)
                withdrawReasonField.text = ""
            }
        }
    }

    P5Dialog {
        id: transferGoalDialog
        property var fromGoalId: -1
        property string fromGoalName: ""
        property var fromGoalCurrent: 0
        property var destGoals: []
        tokens: appTokens
        dialogWidth: 460
        title: qsTr("Transfer from %1").arg(fromGoalName)

        Label {
            Layout.fillWidth: true
            text: qsTr("Available in source goal: %1").arg(win.formatIdr(fromGoalCurrent))
            font.pixelSize: 13
            font.bold: true
            color: appTokens.statusInfo
        }

        P5FormField {
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Destination Goal")
            P5ComboBox {
                id: transferDestBox
                Layout.fillWidth: true
                tokens: appTokens
                model: []
            }
        }

        P5FormField {
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Transfer Amount")
            P5MoneyField {
                id: transferAmountField
                Layout.fillWidth: true
                tokens: appTokens
                hintText: qsTr("0")
            }
        }

        P5FormField {
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Reason (Required)")
            P5TextField {
                id: transferReasonField
                Layout.fillWidth: true
                tokens: appTokens
                hintText: qsTr("e.g. Reprioritize funds")
            }
        }

        onAccepted: {
            if (fromGoalId > 0 && transferDestBox.currentIndex >= 0 && transferDestBox.currentIndex < destGoals.length) {
                var destId = destGoals[transferDestBox.currentIndex].id
                backend.transferBetweenGoals(fromGoalId, destId, transferAmountField.amountValue,
                                             transferReasonField.text, Qt.formatDate(new Date(), "yyyy-MM-dd"))
                transferAmountField.setAmount(0)
                transferReasonField.text = ""
            }
        }
    }

    P5Dialog {
        id: cashOnHandDialog
        tokens: appTokens
        dialogWidth: 460
        title: qsTr("Update Cash on Hand")

        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTr("Current Cash on Hand: %1. This tracks your actual money held now and stays separate from Monthly Budget.")
                  .arg(win.formatIdr(backend.cashOnHand))
            font.pixelSize: 13
            color: appTokens.inkMuted
        }

        P5FormField {
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Actual Cash on Hand Now")
            P5MoneyField {
                id: cashOnHandAmountField
                Layout.fillWidth: true
                tokens: appTokens
                hintText: qsTr("0")
            }
        }

        Label {
            readonly property var diff: cashOnHandAmountField.amountValue - backend.cashOnHand
            Layout.fillWidth: true
            text: qsTr("Difference: ") + (diff >= 0 ? "+" : "-") + win.formatIdr(Math.abs(diff))
            font.pixelSize: 12
            font.bold: true
            color: diff >= 0 ? appTokens.statusPositive : appTokens.statusWarning
        }

        P5CheckBox {
            id: cashOnHandLogCheck
            Layout.fillWidth: true
            tokens: appTokens
            checked: false
            text: qsTr("Also log difference as a Record (expense / income)")
        }

        P5FormField {
            visible: cashOnHandLogCheck.checked
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Category (optional)")
            P5TextField {
                id: cashOnHandCategoryField
                Layout.fillWidth: true
                tokens: appTokens
                hintText: qsTr("e.g. Food & Living, Other")
            }
        }

        P5FormField {
            visible: cashOnHandLogCheck.checked
            Layout.fillWidth: true; tokens: appTokens; label: qsTr("Note (optional)")
            P5TextField {
                id: cashOnHandNoteField
                Layout.fillWidth: true
                tokens: appTokens
                hintText: qsTr("e.g. Weekly cash reconciliation")
            }
        }

        onAccepted: {
            backend.updateCashOnHand(cashOnHandAmountField.amountValue, cashOnHandLogCheck.checked,
                                     Qt.formatDate(new Date(), "yyyy-MM-dd"),
                                     cashOnHandCategoryField.text, cashOnHandNoteField.text)
        }
    }
}
