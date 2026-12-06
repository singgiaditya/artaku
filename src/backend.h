#pragma once

#include "database.h"

#include <QObject>
#include <QProcess>
#include <QString>
#include <QVariantList>
#include <functional>

class FilePicker;

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(qint64 monthlyIncome READ monthlyIncome NOTIFY dataChanged)
    Q_PROPERTY(qint64 monthlyExpenses READ monthlyExpenses NOTIFY dataChanged)
    Q_PROPERTY(qint64 monthlyCashFlow READ monthlyCashFlow NOTIFY dataChanged)
    Q_PROPERTY(qint64 availableBudget READ availableBudget NOTIFY dataChanged)
    Q_PROPERTY(qint64 totalSavings READ totalSavings NOTIFY dataChanged)
    Q_PROPERTY(qint64 emergencyFundBalance READ emergencyFundBalance NOTIFY dataChanged)
    Q_PROPERTY(double emergencyFundCoverage READ emergencyFundCoverage NOTIFY dataChanged)
    Q_PROPERTY(qint64 monthlyEssentialExpenses READ monthlyEssentialExpenses NOTIFY settingsChanged)
    Q_PROPERTY(qint64 cashOnHand READ cashOnHand NOTIFY dataChanged)
    Q_PROPERTY(QString cashOnHandUpdatedAt READ cashOnHandUpdatedAt NOTIFY dataChanged)

    Q_PROPERTY(QString selectedMonth READ selectedMonth WRITE setSelectedMonth NOTIFY periodChanged)
    Q_PROPERTY(QString typeFilter READ typeFilter WRITE setTypeFilter NOTIFY periodChanged)
    Q_PROPERTY(QVariantList transactions READ transactions NOTIFY dataChanged)
    Q_PROPERTY(QVariantList goals READ goals NOTIFY dataChanged)
    Q_PROPERTY(QVariantList activeGoals READ activeGoals NOTIFY dataChanged)
    Q_PROPERTY(QVariantList categories READ categories NOTIFY dataChanged)
    Q_PROPERTY(QVariantList activeRoadmap READ activeRoadmap NOTIFY roadmapChanged)
    Q_PROPERTY(QVariantList roadmapVersions READ roadmapVersions NOTIFY roadmapChanged)
    Q_PROPERTY(qint64 totalRoadmapAllocation READ totalRoadmapAllocation NOTIFY roadmapChanged)
    Q_PROPERTY(bool roadmapOverBudget READ roadmapOverBudget NOTIFY roadmapChanged)
    Q_PROPERTY(QVariantList pendingProposals READ pendingProposals NOTIFY proposalsChanged)
    Q_PROPERTY(QVariantList auditLogs READ auditLogs NOTIFY dataChanged)
    Q_PROPERTY(QVariantList monthlyHistory READ monthlyHistory NOTIFY dataChanged)
    Q_PROPERTY(QVariantList categoryBreakdown READ categoryBreakdown NOTIFY dataChanged)

    Q_PROPERTY(QString themeMode READ themeMode NOTIFY settingsChanged)
    Q_PROPERTY(bool reducedMotion READ reducedMotion NOTIFY settingsChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY historyChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY historyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY errorOccurred)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusChanged)
    Q_PROPERTY(QString aiEndpoint READ aiEndpoint NOTIFY settingsChanged)
    Q_PROPERTY(QString aiModel READ aiModel NOTIFY settingsChanged)
    Q_PROPERTY(QString aiApiKey READ aiApiKey NOTIFY settingsChanged)
    Q_PROPERTY(bool aiBusy READ aiBusy NOTIFY aiStateChanged)
    Q_PROPERTY(QString aiReply READ aiReply NOTIFY aiStateChanged)
    Q_PROPERTY(QString aiStreamingText READ aiStreamingText NOTIFY aiStreamChanged)
    Q_PROPERTY(QVariantList aiSessions READ aiSessions NOTIFY aiStateChanged)
    Q_PROPERTY(qint64 activeAiSessionId READ activeAiSessionId NOTIFY aiStateChanged)
    Q_PROPERTY(QVariantList aiMessages READ aiMessages NOTIFY aiStateChanged)

public:
    explicit Backend(const QString &dbPath = {}, FilePicker *filePicker = nullptr, QObject *parent = nullptr);

    qint64 monthlyIncome() const { return m_monthlyIncome; }
    qint64 monthlyExpenses() const { return m_monthlyExpenses; }
    qint64 monthlyCashFlow() const { return m_monthlyCashFlow; }
    qint64 availableBudget() const { return m_availableBudget; }
    qint64 totalSavings() const { return m_totalSavings; }
    qint64 emergencyFundBalance() const { return m_emergencyFundBalance; }
    double emergencyFundCoverage() const { return m_emergencyFundCoverage; }
    qint64 monthlyEssentialExpenses() const { return m_monthlyEssentialExpenses; }
    qint64 cashOnHand() const { return m_cashOnHand; }
    QString cashOnHandUpdatedAt() const { return m_cashOnHandUpdatedAt; }

    QString selectedMonth() const { return m_selectedMonth; }
    void setSelectedMonth(const QString &month);
    QString typeFilter() const { return m_typeFilter; }
    void setTypeFilter(const QString &filter);

    QVariantList transactions() const { return m_transactions; }
    QVariantList goals() const { return m_goals; }
    QVariantList activeGoals() const { return m_activeGoals; }
    QVariantList categories() const { return m_categories; }
    QVariantList activeRoadmap() const { return m_activeRoadmap; }
    QVariantList roadmapVersions() const { return m_roadmapVersions; }
    qint64 totalRoadmapAllocation() const { return m_totalRoadmapAllocation; }
    bool roadmapOverBudget() const { return m_totalRoadmapAllocation > m_availableBudget; }
    QVariantList pendingProposals() const { return m_pendingProposals; }
    QVariantList auditLogs() const { return m_auditLogs; }
    QVariantList monthlyHistory() const { return m_monthlyHistory; }
    QVariantList categoryBreakdown() const { return m_categoryBreakdown; }

    QString themeMode() const { return m_themeMode; }
    bool reducedMotion() const { return m_reducedMotion; }
    bool canUndo() const { return !m_undoStack.isEmpty(); }
    bool canRedo() const { return !m_redoStack.isEmpty(); }
    QString lastError() const { return m_lastError; }
    QString statusMessage() const { return m_statusMessage; }
    QString aiEndpoint() const { return m_aiEndpoint; }
    QString aiModel() const { return m_aiModel; }
    QString aiApiKey() const { return m_aiApiKey; }
    bool aiBusy() const { return m_aiBusy; }
    QString aiReply() const { return m_aiReply; }
    QString aiStreamingText() const { return m_aiStreamingText; }
    QVariantList aiSessions() const { return m_aiSessions; }
    qint64 activeAiSessionId() const { return m_activeAiSessionId; }
    QVariantList aiMessages() const { return m_aiMessages; }

    // Period Navigation
    Q_INVOKABLE void prevMonth();
    Q_INVOKABLE void nextMonth();

    // Records
    Q_INVOKABLE bool addTransaction(qint64 amount, const QString &txDate, const QString &category,
                                    const QString &description, const QString &txType,
                                    const QString &status = "confirmed", const QString &recurrence = "none",
                                    qint64 goalId = -1, const QString &notes = {});
    Q_INVOKABLE bool updateTransaction(qint64 id, qint64 amount, const QString &txDate, const QString &category,
                                       const QString &description, const QString &txType,
                                       const QString &status = "confirmed", qint64 goalId = -1,
                                       const QString &notes = {});
    Q_INVOKABLE bool deleteTransaction(qint64 id);
    Q_INVOKABLE bool confirmPlannedTransaction(qint64 id);
    Q_INVOKABLE bool updateCashOnHand(qint64 newAmount, bool logAdjustmentRecord = false,
                                      const QString &txDate = {}, const QString &category = {},
                                      const QString &note = {});

    // Goals
    Q_INVOKABLE bool addGoal(const QString &name, const QString &description, const QString &category,
                             qint64 targetAmount, qint64 currentAmount, qint64 monthlyTarget,
                             const QString &targetDate, int priority, const QString &goalType = "purchase");
    Q_INVOKABLE bool updateGoal(qint64 id, const QString &name, const QString &description, const QString &category,
                                qint64 targetAmount, qint64 monthlyTarget, const QString &targetDate, int priority,
                                const QString &goalType = "purchase");
    Q_INVOKABLE bool setGoalStatus(qint64 id, const QString &status);
    Q_INVOKABLE bool contributeToGoal(qint64 goalId, qint64 amount, const QString &txDate, const QString &description);
    Q_INVOKABLE bool completeGoal(qint64 goalId, qint64 paidAmount, bool recordExpense, bool deductCashOnHand,
                                  const QString &txDate, const QString &description);
    Q_INVOKABLE bool withdrawFromGoal(qint64 goalId, qint64 amount, const QString &reason, const QString &txDate,
                                      bool addToCashOnHand, bool logExpense);
    Q_INVOKABLE bool transferBetweenGoals(qint64 fromGoalId, qint64 toGoalId, qint64 amount,
                                          const QString &reason, const QString &txDate);

    // Reports & Insights
    Q_INVOKABLE qint64 computeFiTarget(qint64 monthlyLifestyleExpenses, double withdrawalRatePercent) const;

    // Roadmap & AI Proposals
    Q_INVOKABLE bool saveRoadmapAllocations(const QVariantList &allocations, const QString &reason);
    Q_INVOKABLE bool restoreRoadmapVersion(qint64 versionId);
    Q_INVOKABLE bool approveProposal(qint64 proposalId);
    Q_INVOKABLE bool rejectProposal(qint64 proposalId);

    // Settings & Direct AI
    Q_INVOKABLE bool setThemeMode(const QString &mode);
    Q_INVOKABLE bool setReducedMotion(bool enabled);
    Q_INVOKABLE bool setMonthlyEssentialExpenses(qint64 amount);
    Q_INVOKABLE bool saveAiConfig(const QString &endpoint, const QString &model, const QString &apiKey);
    Q_INVOKABLE void askAiAgent(const QString &prompt, const QString &conversationId = {});
    Q_INVOKABLE qint64 createAiSession(const QString &title);
    Q_INVOKABLE void selectAiSession(qint64 sessionId);
    Q_INVOKABLE void installAgentSkill();

    void processAiStreamChunk(const QByteArray &chunk);

    // Undo / Redo & Export/Import
    Q_INVOKABLE bool undo();
    Q_INVOKABLE bool redo();
    Q_INVOKABLE void exportJson();
    Q_INVOKABLE void importBackup();
    Q_INVOKABLE void reload();

signals:
    void dataChanged();
    void periodChanged();
    void roadmapChanged();
    void proposalsChanged();
    void settingsChanged();
    void historyChanged();
    void errorOccurred();
    void statusChanged();
    void aiStateChanged();
    void aiStreamChanged();

private:
    struct UndoEntry {
        std::function<bool()> undoFn;
        std::function<bool()> redoFn;
    };

    void refreshAll();
    void pushUndo(UndoEntry entry);
    void setError(const QString &msg);
    void setStatus(const QString &msg);

    Database m_db;
    FilePicker *m_filePicker = nullptr;

    QString m_selectedMonth;
    QString m_typeFilter;

    qint64 m_monthlyIncome = 0;
    qint64 m_monthlyExpenses = 0;
    qint64 m_monthlyCashFlow = 0;
    qint64 m_availableBudget = 0;
    qint64 m_totalSavings = 0;
    qint64 m_emergencyFundBalance = 0;
    double m_emergencyFundCoverage = 0.0;
    qint64 m_monthlyEssentialExpenses = 0;
    qint64 m_cashOnHand = 0;
    QString m_cashOnHandUpdatedAt;

    QString m_themeMode = "omarchy";
    bool m_reducedMotion = false;

    QVariantList m_transactions;
    QVariantList m_goals;
    QVariantList m_activeGoals;
    QVariantList m_categories;
    QVariantList m_activeRoadmap;
    QVariantList m_roadmapVersions;
    qint64 m_totalRoadmapAllocation = 0;
    QVariantList m_pendingProposals;
    QVariantList m_auditLogs;
    QVariantList m_monthlyHistory;
    QVariantList m_categoryBreakdown;

    QList<UndoEntry> m_undoStack;
    QList<UndoEntry> m_redoStack;
    QString m_lastError;
    QString m_statusMessage;
    QString m_aiEndpoint;
    QString m_aiModel;
    QString m_aiApiKey;
    bool m_aiBusy = false;
    QString m_aiReply;
    QString m_aiStreamingText;
    QByteArray m_aiStreamBuffer;
    QVariantList m_aiSessions;
    qint64 m_activeAiSessionId = -1;
    QVariantList m_aiMessages;
    QProcess m_aiProcess;
};
