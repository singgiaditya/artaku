#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

#include "backend.h"
#include "calculator.h"
#include "cli.h"
#include "filepicker.h"
#include "theme.h"
#include "translator.h"

class FakeFilePicker : public FilePicker {
public:
    QString nextSavePath;
    explicit FakeFilePicker(QObject *parent = nullptr) : FilePicker(parent) {}
    void pickSaveFile(const QString &, const QString &, std::function<void(const QString &)> cb) override {
        if (cb) cb(nextSavePath);
    }
    void pickOpenFile(const QString &, std::function<void(const QString &)> cb) override {
        if (cb) cb(QString());
    }
};

class ArtakuTests : public QObject {
    Q_OBJECT

private slots:
    void calculatorHandlesCashFlowAndGoals() {
        QCOMPARE(Calculator::goalProgressPercent(6000000, 15000000), 40.0);
        QCOMPARE(Calculator::goalProgressPercent(100, 0), 0.0);
        QCOMPARE(Calculator::estimatedMonthsToGoal(6000000, 15000000, 600000), 15);
        QCOMPARE(Calculator::estimatedMonthsToGoal(100, 100, 50), 0);
        QCOMPARE(Calculator::estimatedMonthsToGoal(0, 100, 0), -1);
        QCOMPARE(Calculator::emergencyFundCoverage(6000000, 2000000), 3.0);
        QCOMPARE(Calculator::financialIndependenceTarget(4000000, 4.0), qint64(1200000000));
    }

    void backendRecordsUndoRedoAndGoals() {
        QTemporaryDir dir;
        auto *picker = new FakeFilePicker();
        Backend backend(dir.filePath("artaku.db"), picker);

        const QString month = backend.selectedMonth();
        const QString date = month + "-01";
        QVERIFY(backend.addTransaction(4500000, date, "Salary", "Monthly Salary", "income"));
        QVERIFY(backend.addTransaction(2890000, date, "Food & Living", "Living Expenses", "expense"));

        QCOMPARE(backend.monthlyIncome(), qint64(4500000));
        QCOMPARE(backend.monthlyExpenses(), qint64(2890000));
        QCOMPARE(backend.monthlyCashFlow(), qint64(1610000));

        QVERIFY(backend.undo());
        QCOMPARE(backend.monthlyExpenses(), qint64(0));
        QVERIFY(backend.redo());
        QCOMPARE(backend.monthlyExpenses(), qint64(2890000));

        QVERIFY(backend.addGoal("Emergency Fund", "Safety net", "Emergency Fund", 15000000, 3000000, 600000, "", 1));
        QVERIFY(backend.setMonthlyEssentialExpenses(2000000));
        QCOMPARE(backend.totalSavings(), qint64(3000000));
        QCOMPARE(backend.emergencyFundCoverage(), 1.5);

        const qint64 txId = backend.transactions().first().toMap().value("id").toLongLong();
        QVERIFY(backend.updateTransaction(txId, 2500000, date, "Food & Living", "Updated Living", "expense"));
        QCOMPARE(backend.monthlyExpenses(), qint64(2500000));

        const qint64 goalId = backend.goals().first().toMap().value("id").toLongLong();
        QVERIFY(backend.updateGoal(goalId, "Emergency Fund v2", "Updated", "Emergency Fund", 18000000, 750000, "", 1));
        QCOMPARE(backend.goals().first().toMap().value("targetAmount").toLongLong(), qint64(18000000));
        QCOMPARE(backend.monthlyHistory().size(), 1);
        QCOMPARE(backend.categoryBreakdown().size(), 1);
    }

    void backendPersistsThemeModeAndExportsAtomically() {
        QTemporaryDir dir;
        auto *picker = new FakeFilePicker();
        picker->nextSavePath = dir.filePath("backup.json");

        Backend backend(dir.filePath("artaku.db"), picker);
        QCOMPARE(backend.themeMode(), QString("omarchy"));
        QVERIFY(backend.setThemeMode("artaku"));
        QCOMPARE(backend.themeMode(), QString("artaku"));

        backend.exportJson();
        QFile exported(picker->nextSavePath);
        QVERIFY(exported.exists());
        QVERIFY(exported.open(QIODevice::ReadOnly));
        const QJsonObject obj = QJsonDocument::fromJson(exported.readAll()).object();
        QCOMPARE(obj.value("profile").toObject().value("themeMode").toString(), QString("artaku"));
    }

    void cliProposeAndApproveWorkflow() {
        QTemporaryDir dir;
        const QString dbPath = dir.filePath("artaku.db");
        {
            Backend backend(dbPath, new FakeFilePicker());
            QVERIFY(backend.addGoal("Emergency Fund", "", "Emergency Fund", 15000000, 0, 600000, "", 1));
        }

        const QString proposalFile = dir.filePath("proposal.json");
        write(proposalFile, R"({
            "agentName": "PlannerAgent",
            "summary": "Boost Emergency Fund",
            "reasoning": "Income increased by Rp 1.5M.",
            "assumptions": {"income": 6000000},
            "allocations": [{"goalId": 1, "priority": 1, "monthlyAllocation": 1200000}]
        })");

        QCOMPARE(Cli::run({"artaku", "propose", "--json", "--file", proposalFile}, dbPath), 0);

        Backend backend(dbPath, new FakeFilePicker());
        QCOMPARE(backend.pendingProposals().size(), 1);
        const qint64 pid = backend.pendingProposals().first().toMap().value("id").toLongLong();
        QVERIFY(backend.approveProposal(pid));
        QCOMPARE(backend.pendingProposals().size(), 0);
        QCOMPARE(backend.activeRoadmap().size(), 1);
        QCOMPARE(backend.activeRoadmap().first().toMap().value("monthlyAllocation").toLongLong(), qint64(1200000));
        QCOMPARE(backend.totalRoadmapAllocation(), qint64(1200000));
        QVERIFY(backend.roadmapOverBudget());
        QVERIFY(!backend.auditLogs().isEmpty());
    }

    void recurringGeneratesPlannedIdempotentlyAndAiConfigPersists() {
        QTemporaryDir dir;
        Backend backend(dir.filePath("artaku.db"), new FakeFilePicker());
        backend.setSelectedMonth("2026-11");
        QVERIFY(backend.addTransaction(4500000, "2026-11-01", "Salary", "Monthly Salary", "income", "confirmed", "monthly"));
        QVERIFY(backend.addTransaction(1000000, "2026-11-05", "Utilities", "Internet", "expense", "confirmed", "monthly"));

        // Switching to next month auto-generates planned records once
        backend.setSelectedMonth("2026-12");
        QCOMPARE(backend.transactions().size(), 2);
        QCOMPARE(backend.transactions().first().toMap().value("status").toString(), QString("planned"));
        // Actual income/expenses stay 0 until confirmed, while availableBudget reserves planned expense
        QCOMPARE(backend.monthlyIncome(), qint64(0));
        QCOMPARE(backend.availableBudget(), qint64(-1000000));

        // Switching away and back does not duplicate
        backend.setSelectedMonth("2026-11");
        backend.setSelectedMonth("2026-12");
        QCOMPARE(backend.transactions().size(), 2);

        QVERIFY(backend.saveAiConfig("http://localhost:11434/v1/chat/completions", "qwen2.5", "secret"));
        QCOMPARE(backend.aiEndpoint(), QString("http://localhost:11434/v1/chat/completions"));
        QCOMPARE(backend.aiModel(), QString("qwen2.5"));

        // AI Chat Room sessions can be created and switched
        QCOMPARE(backend.aiSessions().size(), 1);
        const qint64 s2 = backend.createAiSession("Salary Hike Plan");
        QVERIFY(s2 > 0);
        QCOMPARE(backend.aiSessions().size(), 2);
        QCOMPARE(backend.activeAiSessionId(), s2);
        backend.selectAiSession(backend.aiSessions().last().toMap().value("id").toLongLong());
        QVERIFY(backend.activeAiSessionId() != s2);

        // NDJSON stream-json parser handles partial lines and text_delta
        backend.processAiStreamChunk("{\"event\":\"step_update\",\"step_update\":{\"step_type\":\"agent_response\",\"text_del");
        QCOMPARE(backend.aiStreamingText(), QString(""));
        backend.processAiStreamChunk("ta\":\"**Hello** \"}}\n{\"event\":\"step_update\",\"step_update\":{\"step_type\":\"agent_response\",\"text_delta\":\"world!\"}}\n");
        QCOMPARE(backend.aiStreamingText(), QString("**Hello** world!"));
    }

    void multiOperationProposalExecutesOnApproval() {
        QTemporaryDir dir;
        const QString dbPath = dir.filePath("artaku.db");
        const QString month = QDate::currentDate().toString("yyyy-MM");
        const QString propFile = dir.filePath("ops.json");
        write(propFile, QString(R"({
            "agentName": "Antigravity",
            "summary": "Log salary, add MacBook goal, update essentials",
            "reasoning": "Requested by user",
            "operations": [
                {"type": "add_transaction", "amount": 6000000, "txDate": "%1-05", "category": "Salary", "description": "Salary", "txType": "income"},
                {"type": "add_goal", "name": "MacBook", "category": "Technology & Devices", "targetAmount": 20000000, "monthlyTarget": 1000000, "priority": 2},
                {"type": "set_essential_expenses", "amount": 2500000}
            ]
        })").arg(month).toUtf8());

        QCOMPARE(Cli::run({"artaku", "propose", "--json", "--file", propFile}, dbPath), 0);

        Backend backend(dbPath, new FakeFilePicker());
        QCOMPARE(backend.pendingProposals().size(), 1);
        QCOMPARE(backend.pendingProposals().first().toMap().value("diffs").toList().size(), 3);
        const qint64 pid = backend.pendingProposals().first().toMap().value("id").toLongLong();
        QVERIFY(backend.approveProposal(pid));

        QCOMPARE(backend.monthlyIncome(), qint64(6000000));
        QCOMPARE(backend.goals().size(), 1);
        QCOMPARE(backend.monthlyEssentialExpenses(), qint64(2500000));
    }

    void themeFallsBackAndReadsAccent() {
        QTemporaryDir dir;
        Theme fallback(dir.path());
        QCOMPARE(fallback.accent(), QString("#FFD60A"));

        QDir(dir.path()).mkpath("theme");
        write(dir.path() + "/theme/colors.toml", "accent = \"#DC143C\"\n");
        Theme active(dir.path());
        QCOMPARE(active.accent(), QString("#DC143C"));
        QCOMPARE(active.accentForeground(), QString("white"));
    }

    void translatorFollowsLanguageAndPlurals() {
        QTemporaryDir dir;
        write(dir.path() + "/language", "id\n");
        write(dir.path() + "/id.json", R"({"Overview": "Ringkasan", "%n months left": {"other": "%n bulan lagi"}})");

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("id"));
        QCOMPARE(translator.translate("Main", "Overview"), QString("Ringkasan"));
        QCOMPARE(translator.translate("Main", "%n months left", nullptr, 5), QString("%n bulan lagi"));
    }

private:
    static void write(const QString &path, const QByteArray &contents) {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(contents), contents.size());
    }
};

QTEST_MAIN(ArtakuTests)
#include "artaku_tests.moc"
