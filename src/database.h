#pragma once

#include <QJsonObject>
#include <QSqlDatabase>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

class Database {
public:
    explicit Database(const QString &dbPath = {});
    ~Database();

    bool isOpen() const { return m_db.isOpen(); }
    QString lastError() const { return m_lastError; }
    QString dbPath() const { return m_dbPath; }

    // User profile & settings
    QVariantMap userProfile();
    bool setThemeMode(const QString &mode);
    bool setReducedMotion(bool enabled);
    bool setMonthlyEssentialExpenses(qint64 amount);
    bool setAiConfig(const QString &endpoint, const QString &model, const QString &apiKey);

    // Categories
    QVariantList categories();

    // Transactions
    QVariantList transactions(const QString &monthPrefix = {}, const QString &typeFilter = {},
                              bool includeNotes = true);
    qint64 addTransaction(qint64 amount, const QString &txDate, const QString &categoryName,
                          const QString &description, const QString &txType,
                          const QString &status = "confirmed", const QString &recurrence = "none",
                          qint64 goalId = -1, const QString &notes = {});
    bool updateTransaction(qint64 id, qint64 amount, const QString &txDate, const QString &categoryName,
                           const QString &description, const QString &txType,
                           const QString &status, qint64 goalId, const QString &notes);
    bool deleteTransaction(qint64 id);
    bool confirmPlannedTransaction(qint64 id);
    int generateRecurringForMonth(const QString &targetMonth);

    // Goals
    QVariantList goals();
    qint64 addGoal(const QString &name, const QString &description, const QString &category,
                   qint64 targetAmount, qint64 currentAmount, qint64 monthlyTarget,
                   const QString &targetDate, int priority);
    bool updateGoal(qint64 id, const QString &name, const QString &description, const QString &category,
                    qint64 targetAmount, qint64 monthlyTarget, const QString &targetDate, int priority);
    bool setGoalStatus(qint64 id, const QString &status);
    bool addGoalContribution(qint64 goalId, qint64 amount, const QString &txDate, const QString &description);

    // Roadmap & AI Proposals (Phase 2 & 3 foundation)
    QVariantList activeRoadmapAllocations();
    QVariantList roadmapVersions();
    bool saveRoadmapVersion(const QVariantList &allocations, const QString &reason,
                            const QString &source = "user", const QString &agentName = {});
    bool restoreRoadmapVersion(qint64 versionId);

    QVariantList pendingProposals();
    qint64 createProposal(const QString &agentName, const QString &summary, const QString &reasoning,
                          const QString &assumptionsJson, const QString &proposedAllocationsJson);
    bool decideProposal(qint64 proposalId, bool approve);

    // AI Chat Room Sessions
    QVariantList aiSessions();
    qint64 createAiSession(const QString &title);
    QVariantList aiMessages(qint64 sessionId);
    qint64 addAiMessage(qint64 sessionId, const QString &sender, const QString &content);

    // Portability & Audit
    QJsonObject exportSnapshot();
    bool importSnapshot(const QJsonObject &root);
    bool logAudit(const QString &actor, const QString &action, const QString &detailJson = {});
    QVariantList auditLogs(int limit = 50);

    // Reports & Insights (Phase 4)
    QVariantList monthlyHistory(int monthsCount = 6);
    QVariantList categoryBreakdown(const QString &monthPrefix);

private:
    bool initSchema();
    bool seedDefaults();
    qint64 ensureCategory(const QString &name, const QString &kind);
    QString nowIso() const;

    QString m_connectionName;
    QString m_dbPath;
    QSqlDatabase m_db;
    QString m_lastError;
};
