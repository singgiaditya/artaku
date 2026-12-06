#include "backend.h"
#include "calculator.h"
#include "cli.h"
#include "portalfilepicker.h"

#include <QDate>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QVariantMap>

Backend::Backend(const QString &dbPath, FilePicker *filePicker, QObject *parent)
    : QObject(parent),
      m_db(dbPath),
      m_filePicker(filePicker ? filePicker : new PortalFilePicker(this)),
      m_selectedMonth(QDate::currentDate().toString("yyyy-MM")) {
    if (!m_db.isOpen())
        setError(m_db.lastError());
    else
        m_db.generateRecurringForMonth(m_selectedMonth);
    refreshAll();
}

void Backend::reload() {
    refreshAll();
}

void Backend::refreshAll() {
    if (!m_db.isOpen())
        return;

    const QVariantMap profile = m_db.userProfile();
    m_themeMode = profile.value("themeMode", "omarchy").toString();
    m_reducedMotion = profile.value("reducedMotion", false).toBool();
    m_monthlyEssentialExpenses = profile.value("monthlyEssentialExpenses", 0).toLongLong();
    m_cashOnHand = profile.value("cashOnHand", 0).toLongLong();
    m_cashOnHandUpdatedAt = profile.value("cashOnHandUpdatedAt").toString();
    m_aiEndpoint = profile.value("aiEndpoint").toString();
    m_aiModel = profile.value("aiModel").toString();
    m_aiApiKey = profile.value("aiApiKey").toString();

    const QVariantList allMonthTx = m_db.transactions(m_selectedMonth, {}, true);
    m_transactions = m_typeFilter.isEmpty() ? allMonthTx : m_db.transactions(m_selectedMonth, m_typeFilter, true);
    m_goals = m_db.goals();
    m_categories = m_db.categories();
    m_activeRoadmap = m_db.activeRoadmapAllocations();
    m_roadmapVersions = m_db.roadmapVersions();
    m_pendingProposals = m_db.pendingProposals();
    m_auditLogs = m_db.auditLogs(50);
    m_monthlyHistory = m_db.monthlyHistory(6);
    m_categoryBreakdown = m_db.categoryBreakdown(m_selectedMonth);

    m_totalRoadmapAllocation = 0;
    QHash<qint64, qint64> currentAllocByGoal;
    for (int i = 0; i < m_activeRoadmap.size(); ++i) {
        QVariantMap a = m_activeRoadmap[i].toMap();
        const qint64 alloc = a.value("monthlyAllocation").toLongLong();
        m_totalRoadmapAllocation += alloc;
        currentAllocByGoal.insert(a.value("goalId").toLongLong(), alloc);
        a["estimatedMonths"] = Calculator::estimatedMonthsToGoal(
            a.value("currentAmount").toLongLong(), a.value("targetAmount").toLongLong(), alloc);
        m_activeRoadmap[i] = a;
    }

    QHash<qint64, QString> goalNames;
    for (const QVariant &item : m_goals) {
        const QVariantMap g = item.toMap();
        goalNames.insert(g.value("id").toLongLong(), g.value("name").toString());
    }

    for (int i = 0; i < m_pendingProposals.size(); ++i) {
        QVariantMap p = m_pendingProposals[i].toMap();
        const QJsonDocument doc = QJsonDocument::fromJson(p.value("proposedAllocationsJson").toString().toUtf8());
        QVariantList diffs;
        if (doc.isArray()) {
            const QJsonArray arr = doc.array();
            for (const QJsonValue &v : arr) {
                const QJsonObject obj = v.toObject();
                const qint64 gid = static_cast<qint64>(obj.value("goalId").toDouble());
                const qint64 proposed = static_cast<qint64>(obj.value("monthlyAllocation").toDouble());
                const qint64 current = currentAllocByGoal.value(gid, 0);
                QVariantMap d;
                d["goalId"] = gid;
                d["goalName"] = goalNames.value(gid, QString("Goal #%1").arg(gid));
                d["currentAllocation"] = current;
                d["proposedAllocation"] = proposed;
                d["delta"] = proposed - current;
                d["isOperation"] = false;
                diffs.append(d);
            }
        } else if (doc.isObject()) {
            const QJsonArray ops = doc.object().value("operations").toArray();
            for (const QJsonValue &v : ops) {
                const QJsonObject op = v.toObject();
                const QString type = op.value("type").toString();
                QVariantMap d;
                d["isOperation"] = true;
                d["delta"] = 1;
                if (type == "add_transaction") {
                    d["label"] = QString("[ADD TX] %1 (%2 • Rp %3)")
                                     .arg(op.value("description").toString(),
                                          op.value("txType").toString("expense"))
                                     .arg(static_cast<qint64>(op.value("amount").toDouble()));
                } else if (type == "update_transaction") {
                    d["label"] = QString("[EDIT TX #%1] %2 (Rp %3)")
                                     .arg(static_cast<qint64>(op.value("id").toDouble()))
                                     .arg(op.value("description").toString())
                                     .arg(static_cast<qint64>(op.value("amount").toDouble()));
                } else if (type == "delete_transaction") {
                    d["label"] = QString("[DEL TX #%1]").arg(static_cast<qint64>(op.value("id").toDouble()));
                    d["delta"] = -1;
                } else if (type == "confirm_planned") {
                    d["label"] = QString("[CONFIRM PLANNED #%1]").arg(static_cast<qint64>(op.value("id").toDouble()));
                } else if (type == "add_goal") {
                    d["label"] = QString("[ADD GOAL] %1 (Target: Rp %2)")
                                     .arg(op.value("name").toString())
                                     .arg(static_cast<qint64>(op.value("targetAmount").toDouble()));
                } else if (type == "update_goal") {
                    d["label"] = QString("[EDIT GOAL #%1] %2")
                                     .arg(static_cast<qint64>(op.value("id").toDouble()))
                                     .arg(op.value("name").toString());
                } else if (type == "contribute_goal") {
                    d["label"] = QString("[CONTRIBUTE GOAL #%1] +Rp %2")
                                     .arg(static_cast<qint64>(op.value("goalId").toDouble()))
                                     .arg(static_cast<qint64>(op.value("amount").toDouble()));
                } else if (type == "complete_goal") {
                    d["label"] = QString("[COMPLETE GOAL #%1] Rp %2")
                                     .arg(static_cast<qint64>(op.value("goalId").toDouble()))
                                     .arg(static_cast<qint64>(op.value("paidAmount").toDouble()));
                } else if (type == "withdraw_goal") {
                    d["label"] = QString("[WITHDRAW GOAL #%1] -Rp %2 (%3)")
                                     .arg(static_cast<qint64>(op.value("goalId").toDouble()))
                                     .arg(static_cast<qint64>(op.value("amount").toDouble()))
                                     .arg(op.value("reason").toString());
                    d["delta"] = -1;
                } else if (type == "transfer_goal") {
                    d["label"] = QString("[TRANSFER GOAL #%1 -> #%2] Rp %3 (%4)")
                                     .arg(static_cast<qint64>(op.value("fromGoalId").toDouble()))
                                     .arg(static_cast<qint64>(op.value("toGoalId").toDouble()))
                                     .arg(static_cast<qint64>(op.value("amount").toDouble()))
                                     .arg(op.value("reason").toString());
                } else if (type == "update_cash_on_hand") {
                    d["label"] = QString("[CASH ON HAND] -> Rp %1")
                                     .arg(static_cast<qint64>(op.value("newAmount").toDouble()));
                } else if (type == "set_goal_status") {
                    d["label"] = QString("[GOAL #%1 STATUS] -> %2")
                                     .arg(static_cast<qint64>(op.value("id").toDouble()))
                                     .arg(op.value("status").toString());
                } else if (type == "set_essential_expenses") {
                    d["label"] = QString("[ESSENTIAL EXPENSES] -> Rp %1")
                                     .arg(static_cast<qint64>(op.value("amount").toDouble()));
                } else if (type == "save_roadmap") {
                    d["label"] = QString("[ROADMAP] %1 (%2 goals)")
                                     .arg(op.value("reason").toString("Update"))
                                     .arg(op.value("allocations").toArray().size());
                } else {
                    d["label"] = type;
                }
                diffs.append(d);
            }
        }
        p["diffs"] = diffs;
        m_pendingProposals[i] = p;
    }

    // Enrich goals with deterministic progress % for QML convenience
    m_activeGoals.clear();
    for (int i = 0; i < m_goals.size(); ++i) {
        QVariantMap g = m_goals[i].toMap();
        g["progressPercent"] = Calculator::goalProgressPercent(
            g.value("currentAmount").toLongLong(), g.value("targetAmount").toLongLong());
        g["estimatedMonths"] = Calculator::estimatedMonthsToGoal(
            g.value("currentAmount").toLongLong(), g.value("targetAmount").toLongLong(),
            g.value("monthlyTarget").toLongLong());
        m_goals[i] = g;
        const QString status = g.value("status").toString();
        if (status != "completed" && status != "archived")
            m_activeGoals.append(g);
    }

    const FinancialSummary summary = Calculator::summarizeMonth(
        allMonthTx, m_goals, m_selectedMonth, m_monthlyEssentialExpenses);
    m_monthlyIncome = summary.monthlyIncome;
    m_monthlyExpenses = summary.monthlyExpenses;
    m_monthlyCashFlow = summary.monthlyCashFlow;
    m_availableBudget = summary.availableBudget;
    m_totalSavings = summary.totalSavings;
    m_emergencyFundBalance = summary.emergencyFundBalance;
    m_emergencyFundCoverage = summary.emergencyFundCoverage;

    emit settingsChanged();
    emit dataChanged();
    emit roadmapChanged();
    emit proposalsChanged();

    m_aiSessions = m_db.aiSessions();
    if (m_activeAiSessionId < 0 && !m_aiSessions.isEmpty())
        m_activeAiSessionId = m_aiSessions.first().toMap().value("id").toLongLong();
    m_aiMessages = m_activeAiSessionId > 0 ? m_db.aiMessages(m_activeAiSessionId) : QVariantList();
    emit aiStateChanged();
}

void Backend::setSelectedMonth(const QString &month) {
    if (month == m_selectedMonth)
        return;
    m_selectedMonth = month;
    m_db.generateRecurringForMonth(m_selectedMonth);
    emit periodChanged();
    refreshAll();
}

void Backend::setTypeFilter(const QString &filter) {
    if (filter == m_typeFilter)
        return;
    m_typeFilter = filter;
    emit periodChanged();
    refreshAll();
}

void Backend::prevMonth() {
    const QDate dt = QDate::fromString(m_selectedMonth + "-01", "yyyy-MM-dd");
    if (dt.isValid())
        setSelectedMonth(dt.addMonths(-1).toString("yyyy-MM"));
}

void Backend::nextMonth() {
    const QDate dt = QDate::fromString(m_selectedMonth + "-01", "yyyy-MM-dd");
    if (dt.isValid())
        setSelectedMonth(dt.addMonths(1).toString("yyyy-MM"));
}

bool Backend::addTransaction(qint64 amount, const QString &txDate, const QString &category,
                             const QString &description, const QString &txType,
                             const QString &status, const QString &recurrence,
                             qint64 goalId, const QString &notes) {
    if (amount <= 0 || description.trimmed().isEmpty()) {
        setError(tr("Amount must be positive and description is required."));
        return false;
    }
    const qint64 id = m_db.addTransaction(amount, txDate, category, description.trimmed(),
                                          txType, status, recurrence, goalId, notes);
    if (id < 0) {
        setError(m_db.lastError());
        return false;
    }

    pushUndo({
        [this, id]() { return m_db.deleteTransaction(id); },
        [this, amount, txDate, category, description, txType, status, recurrence, goalId, notes]() {
            return m_db.addTransaction(amount, txDate, category, description.trimmed(),
                                       txType, status, recurrence, goalId, notes) > 0;
        }
    });

    setStatus(tr("Transaction recorded."));
    refreshAll();
    return true;
}

bool Backend::updateTransaction(qint64 id, qint64 amount, const QString &txDate, const QString &category,
                                const QString &description, const QString &txType,
                                const QString &status, qint64 goalId, const QString &notes) {
    if (amount <= 0 || description.trimmed().isEmpty()) {
        setError(tr("Amount must be positive and description is required."));
        return false;
    }
    if (!m_db.updateTransaction(id, amount, txDate, category, description.trimmed(), txType, status, goalId, notes)) {
        setError(tr("Failed to update transaction."));
        return false;
    }
    setStatus(tr("Transaction updated."));
    refreshAll();
    return true;
}

bool Backend::deleteTransaction(qint64 id) {
    QVariantMap snapshot;
    for (const QVariant &item : m_db.transactions({}, {}, true)) {
        const QVariantMap m = item.toMap();
        if (m.value("id").toLongLong() == id) {
            snapshot = m;
            break;
        }
    }
    if (snapshot.isEmpty() || !m_db.deleteTransaction(id)) {
        setError(tr("Could not delete transaction."));
        return false;
    }

    pushUndo({
        [this, snapshot]() {
            return m_db.addTransaction(
                snapshot.value("amount").toLongLong(), snapshot.value("txDate").toString(),
                snapshot.value("category").toString(), snapshot.value("description").toString(),
                snapshot.value("txType").toString(), snapshot.value("status").toString(),
                snapshot.value("recurrence").toString(), snapshot.value("goalId").toLongLong(),
                snapshot.value("notes").toString()) > 0;
        },
        [this, id]() { return m_db.deleteTransaction(id); }
    });

    setStatus(tr("Transaction deleted."));
    refreshAll();
    return true;
}

bool Backend::confirmPlannedTransaction(qint64 id) {
    if (!m_db.confirmPlannedTransaction(id)) {
        setError(tr("Failed to confirm planned transaction."));
        return false;
    }
    setStatus(tr("Planned transaction confirmed."));
    refreshAll();
    return true;
}

bool Backend::addGoal(const QString &name, const QString &description, const QString &category,
                      qint64 targetAmount, qint64 currentAmount, qint64 monthlyTarget,
                      const QString &targetDate, int priority, const QString &goalType) {
    if (name.trimmed().isEmpty()) {
        setError(tr("Goal name is required."));
        return false;
    }
    const qint64 id = m_db.addGoal(name.trimmed(), description, category, targetAmount,
                                   currentAmount, monthlyTarget, targetDate, priority, goalType);
    if (id < 0) {
        setError(m_db.lastError());
        return false;
    }
    setStatus(tr("Goal created."));
    refreshAll();
    return true;
}

bool Backend::updateGoal(qint64 id, const QString &name, const QString &description, const QString &category,
                         qint64 targetAmount, qint64 monthlyTarget, const QString &targetDate, int priority,
                         const QString &goalType) {
    if (name.trimmed().isEmpty()) {
        setError(tr("Goal name is required."));
        return false;
    }
    if (!m_db.updateGoal(id, name.trimmed(), description, category, targetAmount, monthlyTarget, targetDate, priority, goalType)) {
        setError(tr("Failed to update goal."));
        return false;
    }
    setStatus(tr("Goal updated."));
    refreshAll();
    return true;
}

bool Backend::setGoalStatus(qint64 id, const QString &status) {
    if (!m_db.setGoalStatus(id, status)) {
        setError(tr("Failed to update goal status."));
        return false;
    }
    setStatus(tr("Goal updated."));
    refreshAll();
    return true;
}

bool Backend::contributeToGoal(qint64 goalId, qint64 amount, const QString &txDate, const QString &description) {
    if (!m_db.addGoalContribution(goalId, amount, txDate, description.isEmpty() ? tr("Goal contribution") : description)) {
        setError(tr("Failed to record goal contribution."));
        return false;
    }
    setStatus(tr("Contribution added to goal."));
    refreshAll();
    return true;
}

bool Backend::completeGoal(qint64 goalId, qint64 paidAmount, bool recordExpense, bool deductCashOnHand,
                           const QString &txDate, const QString &description) {
    if (paidAmount < 0 || (recordExpense && paidAmount <= 0)) {
        setError(tr("Paid amount must be greater than zero when recording an expense."));
        return false;
    }
    if (!m_db.completeGoal(goalId, paidAmount, recordExpense, deductCashOnHand, txDate, description)) {
        setError(tr("Failed to complete goal."));
        return false;
    }
    setStatus(tr("Goal marked as completed."));
    refreshAll();
    return true;
}

bool Backend::withdrawFromGoal(qint64 goalId, qint64 amount, const QString &reason, const QString &txDate,
                               bool addToCashOnHand, bool logExpense) {
    if (amount <= 0) {
        setError(tr("Withdrawal amount must be greater than zero."));
        return false;
    }
    if (reason.trimmed().isEmpty()) {
        setError(tr("Withdrawal reason is required."));
        return false;
    }
    if (!m_db.withdrawFromGoal(goalId, amount, reason, txDate, addToCashOnHand, logExpense)) {
        setError(m_db.lastError().isEmpty() ? tr("Failed to withdraw from goal.") : m_db.lastError());
        return false;
    }
    setStatus(tr("Funds withdrawn from goal."));
    refreshAll();
    return true;
}

bool Backend::transferBetweenGoals(qint64 fromGoalId, qint64 toGoalId, qint64 amount,
                                   const QString &reason, const QString &txDate) {
    if (fromGoalId <= 0 || toGoalId <= 0 || fromGoalId == toGoalId) {
        setError(tr("Select a different destination goal."));
        return false;
    }
    if (amount <= 0) {
        setError(tr("Transfer amount must be greater than zero."));
        return false;
    }
    if (reason.trimmed().isEmpty()) {
        setError(tr("Transfer reason is required."));
        return false;
    }
    if (!m_db.transferBetweenGoals(fromGoalId, toGoalId, amount, reason, txDate)) {
        setError(m_db.lastError().isEmpty() ? tr("Failed to transfer funds between goals.") : m_db.lastError());
        return false;
    }
    setStatus(tr("Funds transferred between goals."));
    refreshAll();
    return true;
}

bool Backend::updateCashOnHand(qint64 newAmount, bool logAdjustmentRecord,
                               const QString &txDate, const QString &category, const QString &note) {
    if (newAmount < 0) {
        setError(tr("Cash on hand cannot be negative."));
        return false;
    }
    if (!m_db.updateCashOnHand(newAmount, logAdjustmentRecord, txDate, category, note)) {
        setError(tr("Failed to update cash on hand."));
        return false;
    }
    setStatus(tr("Cash on hand updated."));
    refreshAll();
    return true;
}

qint64 Backend::computeFiTarget(qint64 monthlyLifestyleExpenses, double withdrawalRatePercent) const {
    return Calculator::financialIndependenceTarget(monthlyLifestyleExpenses, withdrawalRatePercent);
}

bool Backend::saveRoadmapAllocations(const QVariantList &allocations, const QString &reason) {
    if (!m_db.saveRoadmapVersion(allocations, reason, "user")) {
        setError(tr("Failed to save roadmap version."));
        return false;
    }
    setStatus(tr("New roadmap version saved."));
    refreshAll();
    return true;
}

bool Backend::restoreRoadmapVersion(qint64 versionId) {
    if (!m_db.restoreRoadmapVersion(versionId)) {
        setError(tr("Failed to restore roadmap version."));
        return false;
    }
    setStatus(tr("Roadmap version restored."));
    refreshAll();
    return true;
}

bool Backend::approveProposal(qint64 proposalId) {
    if (!m_db.decideProposal(proposalId, true)) {
        setError(tr("Failed to approve AI proposal."));
        return false;
    }
    setStatus(tr("AI proposal approved and new roadmap version created."));
    refreshAll();
    return true;
}

bool Backend::rejectProposal(qint64 proposalId) {
    if (!m_db.decideProposal(proposalId, false)) {
        setError(tr("Failed to reject AI proposal."));
        return false;
    }
    setStatus(tr("AI proposal rejected."));
    refreshAll();
    return true;
}

bool Backend::setThemeMode(const QString &mode) {
    if (!m_db.setThemeMode(mode))
        return false;
    m_themeMode = mode;
    emit settingsChanged();
    setStatus(mode == "artaku" ? tr("Theme set to Artaku Signature.") : tr("Theme set to follow Omarchy."));
    return true;
}

bool Backend::setReducedMotion(bool enabled) {
    if (!m_db.setReducedMotion(enabled))
        return false;
    m_reducedMotion = enabled;
    emit settingsChanged();
    return true;
}

bool Backend::setMonthlyEssentialExpenses(qint64 amount) {
    if (!m_db.setMonthlyEssentialExpenses(amount))
        return false;
    refreshAll();
    setStatus(tr("Essential expenses updated."));
    return true;
}

bool Backend::saveAiConfig(const QString &endpoint, const QString &model, const QString &apiKey) {
    if (!m_db.setAiConfig(endpoint, model, apiKey)) {
        setError(tr("Failed to save AI configuration."));
        return false;
    }
    refreshAll();
    setStatus(tr("AI configuration saved."));
    return true;
}

qint64 Backend::createAiSession(const QString &title) {
    const qint64 id = m_db.createAiSession(title);
    if (id > 0) {
        m_activeAiSessionId = id;
        m_aiSessions = m_db.aiSessions();
        m_aiMessages = m_db.aiMessages(id);
        emit aiStateChanged();
    }
    return id;
}

void Backend::selectAiSession(qint64 sessionId) {
    if (sessionId <= 0)
        return;
    m_activeAiSessionId = sessionId;
    m_aiMessages = m_db.aiMessages(sessionId);
    emit aiStateChanged();
}

void Backend::askAiAgent(const QString &prompt, const QString &conversationId) {
    if (prompt.trimmed().isEmpty()) {
        setError(tr("Prompt cannot be empty."));
        return;
    }
    if (m_aiProcess.state() != QProcess::NotRunning) {
        setError(tr("Antigravity session is already running."));
        return;
    }

    if (m_activeAiSessionId <= 0)
        m_activeAiSessionId = m_db.createAiSession("Financial Planning");

    m_db.addAiMessage(m_activeAiSessionId, "user", prompt.trimmed());
    m_aiSessions = m_db.aiSessions();
    m_aiMessages = m_db.aiMessages(m_activeAiSessionId);

    QString agyBin = QStandardPaths::findExecutable("agy");
    if (agyBin.isEmpty()) {
        const QString miseShim = QDir::homePath() + "/.local/share/mise/shims/agy";
        if (QFileInfo::exists(miseShim))
            agyBin = miseShim;
    }
    if (agyBin.isEmpty()) {
        m_aiBusy = false;
        emit aiStateChanged();
        setError(tr("Antigravity CLI (agy) not found."));
        return;
    }

    m_aiBusy = true;
    m_aiStreamingText.clear();
    m_aiStreamBuffer.clear();
    emit aiStateChanged();
    emit aiStreamChanged();

    // Build recent session history so each named session continues coherently
    QString historyText;
    const int startIdx = qMax(0, m_aiMessages.size() - 8);
    for (int i = startIdx; i < m_aiMessages.size() - 1; ++i) {
        const QVariantMap msg = m_aiMessages.at(i).toMap();
        historyText += (msg.value("sender").toString() == "user" ? "User: " : "Advisor: ")
                       + msg.value("content").toString() + "\n";
    }

    // Data minimization: pass deterministic summary, goals, active roadmap, and month transactions (no personal notes).
    QJsonObject context;
    context["month"] = m_selectedMonth;
    context["monthlyIncome"] = static_cast<qint64>(m_monthlyIncome);
    context["monthlyExpenses"] = static_cast<qint64>(m_monthlyExpenses);
    context["monthlyCashFlow"] = static_cast<qint64>(m_monthlyCashFlow);
    context["availableBudget"] = static_cast<qint64>(m_availableBudget);
    context["cashOnHand"] = static_cast<qint64>(m_cashOnHand);
    context["cashOnHandUpdatedAt"] = m_cashOnHandUpdatedAt;
    context["monthlyEssentialExpenses"] = static_cast<qint64>(m_monthlyEssentialExpenses);
    context["goals"] = QJsonArray::fromVariantList(m_goals);
    context["activeRoadmap"] = QJsonArray::fromVariantList(m_activeRoadmap);
    context["transactions"] = QJsonArray::fromVariantList(m_db.transactions(m_selectedMonth, {}, false));

    const QString fullPrompt =
        "Follow the artaku skill guidelines (deterministic math, human-in-the-loop, data minimization). "
        "Format your response cleanly in Markdown (headings, bullet points, bold numbers). "
        "You can propose actions across the app (transactions, goals, roadmap, settings) for user approval by including ONE ```json block: "
        "{\"summary\":\"...\",\"operations\":[{\"type\":\"add_transaction\",\"amount\":50000,\"txDate\":\"2026-12-05\",\"category\":\"Food & Living\",\"description\":\"Lunch\",\"txType\":\"expense\"}]} "
        "(supported types: add_transaction, update_transaction, delete_transaction, confirm_planned, add_goal, update_goal, contribute_goal, complete_goal, withdraw_goal, transfer_goal, set_goal_status, update_cash_on_hand, set_essential_expenses, save_roadmap). "
        "Analyze this Artaku context and answer:\n\n"
        "Context:\n" + QString::fromUtf8(QJsonDocument(context).toJson(QJsonDocument::Compact)) +
        (historyText.isEmpty() ? QString() : ("\n\nSession History:\n" + historyText)) +
        "\n\nUser Request:\n" + prompt.trimmed();

    QStringList args;
    args << "--output-format" << "stream-json";
    if (!conversationId.trimmed().isEmpty()) {
        args << "--resume" << conversationId.trimmed();
    }
    args << ("--print=" + fullPrompt);

    const qint64 targetSessionId = m_activeAiSessionId;
    disconnect(&m_aiProcess, nullptr, this, nullptr);
    connect(&m_aiProcess, &QProcess::readyReadStandardOutput, this, [this]() {
        processAiStreamChunk(m_aiProcess.readAllStandardOutput());
    });
    connect(&m_aiProcess, &QProcess::finished, this, [this, targetSessionId](int exitCode, QProcess::ExitStatus status) {
        processAiStreamChunk(m_aiProcess.readAllStandardOutput());
        m_aiBusy = false;
        const QString err = QString::fromUtf8(m_aiProcess.readAllStandardError()).trimmed();
        if (exitCode != 0 || status != QProcess::NormalExit) {
            m_aiStreamingText.clear();
            emit aiStreamChanged();
            setError(err.isEmpty() ? tr("Antigravity session failed.") : err);
            emit aiStateChanged();
            return;
        }

        const QString finalText = m_aiStreamingText.trimmed().isEmpty()
                                      ? tr("No response from Antigravity.")
                                      : m_aiStreamingText.trimmed();
        m_aiReply = finalText;
        m_aiStreamingText.clear();
        m_db.addAiMessage(targetSessionId, "assistant", finalText);
        m_aiSessions = m_db.aiSessions();
        if (m_activeAiSessionId == targetSessionId)
            m_aiMessages = m_db.aiMessages(targetSessionId);
        emit aiStreamChanged();
        emit aiStateChanged();

        static const QRegularExpression jsonBlock(R"re(```json\s*(\{[\s\S]*?\})\s*```)re");
        const auto match = jsonBlock.match(finalText);
        if (match.hasMatch()) {
            const QJsonObject prop = QJsonDocument::fromJson(match.captured(1).toUtf8()).object();
            const QJsonArray ops = prop.value("operations").toArray();
            const QJsonArray allocs = prop.value("allocations").toArray();
            if (!ops.isEmpty()) {
                QJsonObject payload;
                payload["operations"] = ops;
                m_db.createProposal(
                    "Antigravity",
                    prop.value("summary").toString(tr("Antigravity Action Proposal")),
                    finalText.left(300), "{}",
                    QString::fromUtf8(QJsonDocument(payload).toJson(QJsonDocument::Compact)));
                refreshAll();
                setStatus(tr("Antigravity created a pending action proposal for your approval."));
            } else if (!allocs.isEmpty()) {
                m_db.createProposal(
                    "Antigravity",
                    prop.value("summary").toString(tr("Antigravity Roadmap Proposal")),
                    finalText.left(300), "{}",
                    QString::fromUtf8(QJsonDocument(allocs).toJson(QJsonDocument::Compact)));
                refreshAll();
                setStatus(tr("Antigravity created a pending roadmap proposal for review."));
            }
        }
    });

    m_aiProcess.start(agyBin, args);
}

void Backend::processAiStreamChunk(const QByteArray &chunk) {
    if (chunk.isEmpty())
        return;
    m_aiStreamBuffer.append(chunk);
    bool updated = false;

    while (true) {
        const int nl = m_aiStreamBuffer.indexOf('\n');
        if (nl < 0)
            break;
        const QByteArray line = m_aiStreamBuffer.left(nl).trimmed();
        m_aiStreamBuffer.remove(0, nl + 1);
        if (line.isEmpty())
            continue;

        const QJsonDocument doc = QJsonDocument::fromJson(line);
        if (!doc.isObject())
            continue;
        const QJsonObject obj = doc.object();
        const QString event = obj.value("event").toString();
        if (event == "step_update") {
            const QJsonObject step = obj.value("step_update").toObject();
            if (step.value("step_type").toString() == "agent_response") {
                const QString delta = step.value("text_delta").toString();
                if (!delta.isEmpty()) {
                    m_aiStreamingText += delta;
                    updated = true;
                }
            }
        } else if (event == "result") {
            const QString full = obj.value("result").toObject().value("response").toString();
            if (!full.isEmpty()) {
                m_aiStreamingText = full;
                updated = true;
            }
        }
    }

    if (updated)
        emit aiStreamChanged();
}

void Backend::installAgentSkill() {
    if (Cli::run({"artaku", "skill", "install"}) == 0)
        setStatus(tr("Installed artaku agent skill to ~/.gemini/config/skills/artaku/SKILL.md"));
    else
        setError(tr("Failed to install agent skill."));
}

void Backend::pushUndo(UndoEntry entry) {
    m_undoStack.append(std::move(entry));
    m_redoStack.clear();
    emit historyChanged();
}

bool Backend::undo() {
    if (m_undoStack.isEmpty())
        return false;
    UndoEntry entry = m_undoStack.takeLast();
    if (!entry.undoFn()) {
        setError(tr("Undo failed."));
        return false;
    }
    m_redoStack.append(std::move(entry));
    emit historyChanged();
    setStatus(tr("Undone."));
    refreshAll();
    return true;
}

bool Backend::redo() {
    if (m_redoStack.isEmpty())
        return false;
    UndoEntry entry = m_redoStack.takeLast();
    if (!entry.redoFn()) {
        setError(tr("Redo failed."));
        return false;
    }
    m_undoStack.append(std::move(entry));
    emit historyChanged();
    setStatus(tr("Redone."));
    refreshAll();
    return true;
}

void Backend::exportJson() {
    const QString defaultName = QString("artaku-backup-%1.json").arg(QDate::currentDate().toString("yyyy-MM-dd"));
    m_filePicker->pickSaveFile(tr("Export Financial Data"), defaultName, [this](const QString &path) {
        if (path.isEmpty())
            return;
        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly)) {
            setError(tr("Cannot open file for writing: %1").arg(file.errorString()));
            return;
        }
        const QByteArray data = QJsonDocument(m_db.exportSnapshot()).toJson(QJsonDocument::Indented);
        if (file.write(data) != data.size() || !file.commit()) {
            setError(tr("Failed to save export file."));
            return;
        }
        m_db.logAudit("user", "export_json", path);
        setStatus(tr("Exported financial data to %1").arg(path));
    });
}

void Backend::importBackup() {
    m_filePicker->pickOpenFile(tr("Import Financial Backup"), [this](const QString &path) {
        if (path.isEmpty())
            return;
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            setError(tr("Cannot read backup file."));
            return;
        }
        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        if (!doc.isObject() || !m_db.importSnapshot(doc.object())) {
            setError(tr("Invalid backup format."));
            return;
        }
        setStatus(tr("Imported financial backup."));
        refreshAll();
    });
}

void Backend::setError(const QString &msg) {
    m_lastError = msg;
    emit errorOccurred();
}

void Backend::setStatus(const QString &msg) {
    m_statusMessage = msg;
    emit statusChanged();
}
