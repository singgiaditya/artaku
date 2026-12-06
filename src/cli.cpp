#include "cli.h"
#include "calculator.h"
#include "database.h"

#include <QDate>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <cstdio>

namespace {
void printErr(const QString &msg) {
    std::fprintf(stderr, "%s\n", msg.toUtf8().constData());
}

void printJson(const QJsonObject &obj) {
    std::fprintf(stdout, "%s", QJsonDocument(obj).toJson(QJsonDocument::Indented).constData());
}

QString optionValue(const QStringList &args, const QString &flag) {
    const int idx = args.indexOf(flag);
    if (idx >= 0 && idx + 1 < args.size())
        return args.at(idx + 1);
    return {};
}
} // namespace

bool Cli::isHeadlessCommand(const QStringList &args) {
    if (args.size() <= 1)
        return false;
    const QString cmd = args.at(1);
    return cmd != "open";
}

int Cli::run(const QStringList &args, const QString &dbPath) {
    if (args.size() <= 1)
        return 1;

    const QString cmd = args.at(1);
    if (cmd == "skill" && args.size() >= 3 && args.at(2) == "install") {
        const QString dir = QDir::homePath() + "/.gemini/config/skills/artaku";
        QDir().mkpath(dir);
        QSaveFile file(dir + "/SKILL.md");
        if (!file.open(QIODevice::WriteOnly)) {
            printErr("Failed to open skill destination for writing.");
            return 1;
        }
        const QByteArray skillDoc =
            "---\n"
            "name: artaku\n"
            "description: Financial Analyst, Planner, and Coach guidelines for Artaku.\n"
            "---\n\n"
            "# Artaku Financial Command Center — Agent Guidelines & Skill\n\n"
            "## Core Rules\n"
            "1. **Deterministic Math First:** Never invent or guess totals. Read exact numbers from `artaku status --json`.\n"
            "2. **Human-in-the-Loop:** Never modify transactions or active roadmaps directly. Always submit changes as a pending proposal.\n"
            "3. **Data Minimization:** `artaku records --json` omits personal `notes` by default; do not request unnecessary personal details.\n"
            "4. **Transparent Reasoning:** State assumptions, cash flow impact, and goal completion impact clearly.\n"
            "5. **Cash on Hand vs Budget:** `cashOnHand` is actual money held now; `availableBudget` is monthly cash flow minus planned obligations. Keep them distinct.\n"
            "6. **Goal Types & Withdrawals:** `purchase` goals can be completed with actual `paidAmount`; `reserve` goals (like Emergency Fund) are saving-only. Any `withdraw_goal` or `transfer_goal` must include a clear `reason`.\n\n"
            "## Logical Agent Roles\n"
            "- **Financial Analyst:** Evaluate income, expenses, cash flow, and emergency fund coverage.\n"
            "- **Financial Planner:** Propose monthly goal allocations (`monthlyAllocation`) that fit within `availableBudget`.\n"
            "- **Financial Coach:** Explain trade-offs and financial concepts in plain language.\n\n"
            "## CLI Commands\n"
            "- `artaku status --json [--month YYYY-MM]` — Deterministic summary (`cashOnHand`, `availableBudget`), goals, and active roadmap.\n"
            "- `artaku records --json [--month YYYY-MM] [--type income|expense]` — Transaction history.\n"
            "- `artaku propose --json --file <proposal.json>` — Submit a pending roadmap proposal.\n\n"
            "## Proposal JSON Schema\n"
            "Submit either `operations` (recommended, full-app actions) or `allocations` (roadmap-only):\n"
            "Supported `operations` types: `add_transaction`, `update_transaction`, `delete_transaction`, "
            "`confirm_planned`, `add_goal`, `update_goal`, `contribute_goal`, `complete_goal`, "
            "`withdraw_goal`, `transfer_goal`, `set_goal_status`, `update_cash_on_hand`, "
            "`set_essential_expenses`, `save_roadmap`.\n"
            "```json\n"
            "{\n"
            "  \"agentName\": \"Antigravity\",\n"
            "  \"summary\": \"Log lunch and add MacBook goal\",\n"
            "  \"reasoning\": \"User requested expense entry and new device goal\",\n"
            "  \"operations\": [\n"
            "    {\"type\": \"add_transaction\", \"amount\": 50000, \"txDate\": \"2026-12-05\", \"category\": \"Food & Living\", \"description\": \"Lunch\", \"txType\": \"expense\"},\n"
            "    {\"type\": \"add_goal\", \"name\": \"MacBook\", \"category\": \"Technology & Devices\", \"targetAmount\": 20000000, \"monthlyTarget\": 500000, \"priority\": 2, \"goalType\": \"purchase\"}\n"
            "  ]\n"
            "}\n"
            "```\n";
        if (file.write(skillDoc) != skillDoc.size() || !file.commit()) {
            printErr("Failed to write skill file.");
            return 1;
        }
        printJson({{"installed", dir + "/SKILL.md"}});
        return 0;
    }

    if (!args.contains("--json")) {
        printErr("Headless commands require --json (or run 'artaku open' for GUI).");
        return 1;
    }

    Database db(dbPath);
    if (!db.isOpen()) {
        printErr("Database error: " + db.lastError());
        return 1;
    }

    if (cmd == "status") {
        const QString month = optionValue(args, "--month").isEmpty()
                                  ? QDate::currentDate().toString("yyyy-MM")
                                  : optionValue(args, "--month");
        const QVariantMap profile = db.userProfile();
        const QVariantList txs = db.transactions(month, {}, false);
        const QVariantList goals = db.goals();
        const FinancialSummary sum = Calculator::summarizeMonth(
            txs, goals, month, profile.value("monthlyEssentialExpenses", 0).toLongLong());

        QJsonObject out;
        out["month"] = month;
        out["currency"] = profile.value("currency", "IDR").toString();
        out["monthlyIncome"] = static_cast<qint64>(sum.monthlyIncome);
        out["monthlyExpenses"] = static_cast<qint64>(sum.monthlyExpenses);
        out["monthlyCashFlow"] = static_cast<qint64>(sum.monthlyCashFlow);
        out["availableBudget"] = static_cast<qint64>(sum.availableBudget);
        out["cashOnHand"] = static_cast<qint64>(profile.value("cashOnHand", 0).toLongLong());
        out["cashOnHandUpdatedAt"] = profile.value("cashOnHandUpdatedAt").toString();
        out["totalSavings"] = static_cast<qint64>(sum.totalSavings);
        out["emergencyFundBalance"] = static_cast<qint64>(sum.emergencyFundBalance);
        out["emergencyFundCoverageMonths"] = sum.emergencyFundCoverage;
        out["goals"] = QJsonArray::fromVariantList(goals);
        out["activeRoadmap"] = QJsonArray::fromVariantList(db.activeRoadmapAllocations());
        printJson(out);
        return 0;
    }

    if (cmd == "records") {
        const QString month = optionValue(args, "--month");
        const QString type = optionValue(args, "--type");
        const QVariantList txs = db.transactions(month, type, false); // data minimization: omit notes
        printJson({{"records", QJsonArray::fromVariantList(txs)}});
        return 0;
    }

    if (cmd == "propose") {
        const QString filePath = optionValue(args, "--file");
        if (filePath.isEmpty()) {
            printErr("Missing --file <proposal.json>");
            return 1;
        }
        QFile f(filePath);
        if (!f.open(QIODevice::ReadOnly)) {
            printErr("Cannot read proposal file: " + filePath);
            return 1;
        }
        const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        if (!doc.isObject()) {
            printErr("Proposal JSON must be an object.");
            return 1;
        }
        const QJsonObject obj = doc.object();
        const QString agent = obj.value("agentName").toString();
        const QString summary = obj.value("summary").toString();
        const QString reasoning = obj.value("reasoning").toString();
        const QJsonArray operations = obj.value("operations").toArray();
        const QJsonArray allocations = obj.value("allocations").toArray();
        if (agent.isEmpty() || summary.isEmpty() || (operations.isEmpty() && allocations.isEmpty())) {
            printErr("Proposal requires agentName, summary, and non-empty operations or allocations array.");
            return 1;
        }

        const QString assumptionsJson = QString::fromUtf8(
            QJsonDocument(obj.value("assumptions").toObject()).toJson(QJsonDocument::Compact));
        QString payloadJson;
        if (!operations.isEmpty()) {
            payloadJson = QString::fromUtf8(
                QJsonDocument(QJsonObject{{"operations", operations}}).toJson(QJsonDocument::Compact));
        } else {
            payloadJson = QString::fromUtf8(
                QJsonDocument(allocations).toJson(QJsonDocument::Compact));
        }

        const qint64 id = db.createProposal(agent, summary, reasoning, assumptionsJson, payloadJson);
        if (id < 0) {
            printErr("Failed to store proposal: " + db.lastError());
            return 1;
        }
        printJson({{"proposalId", static_cast<qint64>(id)}, {"status", "pending"}});
        return 0;
    }

    printErr("Unknown command: " + cmd);
    return 1;
}
