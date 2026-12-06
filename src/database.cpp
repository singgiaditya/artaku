#include "database.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSet>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QUuid>

Database::Database(const QString &dbPath)
    : m_connectionName("artaku_" + QUuid::createUuid().toString(QUuid::Id128)) {
    if (dbPath.isEmpty()) {
        const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/artaku";
        QDir().mkpath(dataDir);
        m_dbPath = dataDir + "/artaku.db";
    } else {
        QDir().mkpath(QFileInfo(dbPath).absolutePath());
        m_dbPath = dbPath;
    }

    m_db = QSqlDatabase::addDatabase("QSQLITE", m_connectionName);
    m_db.setDatabaseName(m_dbPath);
    if (!m_db.open()) {
        m_lastError = m_db.lastError().text();
        return;
    }

    QSqlQuery pragma(m_db);
    pragma.exec("PRAGMA foreign_keys = ON;");
    pragma.exec("PRAGMA journal_mode = WAL;");

    if (!initSchema() || !seedDefaults())
        return;
}

Database::~Database() {
    if (m_db.isOpen())
        m_db.close();
    m_db = QSqlDatabase();
    QSqlDatabase::removeDatabase(m_connectionName);
}

QString Database::nowIso() const {
    return QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
}

bool Database::initSchema() {
    const QStringList statements = {
        R"sql(
        CREATE TABLE IF NOT EXISTS user_profile (
            id INTEGER PRIMARY KEY CHECK (id = 1),
            currency TEXT NOT NULL DEFAULT 'IDR',
            monthly_essential_expenses INTEGER NOT NULL DEFAULT 0,
            cash_on_hand INTEGER NOT NULL DEFAULT 0,
            cash_on_hand_updated_at TEXT NOT NULL DEFAULT '',
            theme_mode TEXT NOT NULL DEFAULT 'omarchy' CHECK (theme_mode IN ('omarchy', 'artaku')),
            reduced_motion INTEGER NOT NULL DEFAULT 0,
            created_at TEXT NOT NULL,
            updated_at TEXT NOT NULL
        );)sql",
        R"sql(
        CREATE TABLE IF NOT EXISTS categories (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            name TEXT NOT NULL UNIQUE,
            kind TEXT NOT NULL CHECK (kind IN ('income', 'expense', 'goal')),
            color TEXT
        );)sql",
        R"sql(
        CREATE TABLE IF NOT EXISTS goals (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            name TEXT NOT NULL,
            description TEXT,
            category TEXT NOT NULL,
            target_amount INTEGER NOT NULL CHECK (target_amount >= 0),
            current_amount INTEGER NOT NULL DEFAULT 0 CHECK (current_amount >= 0),
            monthly_target INTEGER NOT NULL DEFAULT 0,
            target_date TEXT,
            priority INTEGER NOT NULL DEFAULT 1,
            status TEXT NOT NULL DEFAULT 'active' CHECK (status IN ('active', 'paused', 'completed', 'archived')),
            goal_type TEXT NOT NULL DEFAULT 'purchase' CHECK (goal_type IN ('purchase', 'reserve')),
            paid_amount INTEGER NOT NULL DEFAULT 0 CHECK (paid_amount >= 0),
            created_at TEXT NOT NULL,
            updated_at TEXT NOT NULL
        );)sql",
        R"sql(
        CREATE TABLE IF NOT EXISTS transactions (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            amount INTEGER NOT NULL CHECK (amount > 0),
            tx_date TEXT NOT NULL,
            category_id INTEGER REFERENCES categories(id),
            description TEXT NOT NULL,
            tx_type TEXT NOT NULL CHECK (tx_type IN (
                'income', 'expense', 'savings_contribution',
                'investment_contribution', 'withdrawal', 'debt_payment'
            )),
            status TEXT NOT NULL DEFAULT 'confirmed' CHECK (status IN ('planned', 'confirmed')),
            recurrence TEXT NOT NULL DEFAULT 'none' CHECK (recurrence IN ('none', 'weekly', 'monthly', 'yearly', 'custom')),
            goal_id INTEGER REFERENCES goals(id) ON DELETE SET NULL,
            notes TEXT,
            created_at TEXT NOT NULL
        );)sql",
        R"sql(
        CREATE TABLE IF NOT EXISTS roadmap_versions (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            version_number INTEGER NOT NULL UNIQUE,
            label TEXT NOT NULL,
            reason TEXT,
            source TEXT NOT NULL CHECK (source IN ('user', 'ai_approved')),
            agent_name TEXT,
            is_active INTEGER NOT NULL DEFAULT 0,
            created_at TEXT NOT NULL
        );)sql",
        R"sql(
        CREATE TABLE IF NOT EXISTS roadmap_allocations (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            roadmap_version_id INTEGER NOT NULL REFERENCES roadmap_versions(id) ON DELETE CASCADE,
            goal_id INTEGER NOT NULL REFERENCES goals(id) ON DELETE CASCADE,
            priority INTEGER NOT NULL,
            monthly_allocation INTEGER NOT NULL CHECK (monthly_allocation >= 0)
        );)sql",
        R"sql(
        CREATE TABLE IF NOT EXISTS agent_proposals (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            agent_name TEXT NOT NULL,
            summary TEXT NOT NULL,
            reasoning TEXT NOT NULL,
            assumptions_json TEXT NOT NULL,
            proposed_allocations_json TEXT NOT NULL,
            status TEXT NOT NULL DEFAULT 'pending' CHECK (status IN ('pending', 'approved', 'rejected')),
            created_at TEXT NOT NULL,
            decided_at TEXT
        );)sql",
        R"sql(
        CREATE TABLE IF NOT EXISTS audit_logs (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            actor TEXT NOT NULL,
            action TEXT NOT NULL,
            detail_json TEXT,
            created_at TEXT NOT NULL
        );)sql",
        R"sql(
        CREATE TABLE IF NOT EXISTS ai_config (
            id INTEGER PRIMARY KEY CHECK (id = 1),
            endpoint TEXT NOT NULL DEFAULT 'https://api.openai.com/v1/chat/completions',
            model TEXT NOT NULL DEFAULT 'gpt-4o-mini',
            api_key TEXT NOT NULL DEFAULT '',
            updated_at TEXT NOT NULL
        );)sql",
        R"sql(
        CREATE TABLE IF NOT EXISTS ai_sessions (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            title TEXT NOT NULL,
            created_at TEXT NOT NULL,
            updated_at TEXT NOT NULL
        );)sql",
        R"sql(
        CREATE TABLE IF NOT EXISTS ai_messages (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            session_id INTEGER NOT NULL REFERENCES ai_sessions(id) ON DELETE CASCADE,
            sender TEXT NOT NULL CHECK (sender IN ('user', 'assistant')),
            content TEXT NOT NULL,
            created_at TEXT NOT NULL
        );)sql"
    };

    QSqlQuery q(m_db);
    for (const QString &sql : statements) {
        if (!q.exec(sql)) {
            m_lastError = q.lastError().text();
            return false;
        }
    }

    // Safe column migrations for existing databases
    QSet<QString> profileCols;
    if (q.exec("PRAGMA table_info(user_profile)")) {
        while (q.next())
            profileCols.insert(q.value(1).toString());
    }
    if (!profileCols.contains("cash_on_hand")) {
        if (!q.exec("ALTER TABLE user_profile ADD COLUMN cash_on_hand INTEGER NOT NULL DEFAULT 0")) {
            m_lastError = q.lastError().text();
            return false;
        }
    }
    if (!profileCols.contains("cash_on_hand_updated_at")) {
        if (!q.exec("ALTER TABLE user_profile ADD COLUMN cash_on_hand_updated_at TEXT NOT NULL DEFAULT ''")) {
            m_lastError = q.lastError().text();
            return false;
        }
    }

    QSet<QString> goalCols;
    if (q.exec("PRAGMA table_info(goals)")) {
        while (q.next())
            goalCols.insert(q.value(1).toString());
    }
    if (!goalCols.contains("goal_type")) {
        if (!q.exec("ALTER TABLE goals ADD COLUMN goal_type TEXT NOT NULL DEFAULT 'purchase'")) {
            m_lastError = q.lastError().text();
            return false;
        }
    }
    if (!goalCols.contains("paid_amount")) {
        if (!q.exec("ALTER TABLE goals ADD COLUMN paid_amount INTEGER NOT NULL DEFAULT 0")) {
            m_lastError = q.lastError().text();
            return false;
        }
    }
    return true;
}

bool Database::seedDefaults() {
    const QString now = nowIso();
    QSqlQuery q(m_db);
    q.prepare("INSERT OR IGNORE INTO user_profile (id, currency, monthly_essential_expenses, theme_mode, reduced_motion, created_at, updated_at) "
              "VALUES (1, 'IDR', 0, 'omarchy', 0, :now, :now)");
    q.bindValue(":now", now);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }

    const QList<QPair<QString, QString>> defaults = {
        {"Salary", "income"},
        {"Freelance", "income"},
        {"Food & Living", "expense"},
        {"Utilities", "expense"},
        {"Transport", "expense"},
        {"Education", "expense"},
        {"Family", "expense"},
        {"Emergency Fund", "goal"},
        {"Technology & Devices", "goal"},
        {"Investment", "goal"},
        {"Other", "expense"}
    };
    for (const auto &cat : defaults)
        ensureCategory(cat.first, cat.second);

    QSqlQuery aiIns(m_db);
    aiIns.prepare("INSERT OR IGNORE INTO ai_config (id, updated_at) VALUES (1, :now)");
    aiIns.bindValue(":now", now);
    aiIns.exec();

    QSqlQuery sessCount("SELECT COUNT(*) FROM ai_sessions", m_db);
    if (sessCount.exec() && sessCount.next() && sessCount.value(0).toInt() == 0)
        createAiSession("Financial Planning");

    return true;
}

qint64 Database::ensureCategory(const QString &name, const QString &kind) {
    QSqlQuery find(m_db);
    find.prepare("SELECT id FROM categories WHERE name = :name");
    find.bindValue(":name", name);
    if (find.exec() && find.next())
        return find.value(0).toLongLong();

    QSqlQuery ins(m_db);
    ins.prepare("INSERT INTO categories (name, kind) VALUES (:name, :kind)");
    ins.bindValue(":name", name);
    ins.bindValue(":kind", kind);
    if (ins.exec())
        return ins.lastInsertId().toLongLong();
    return -1;
}

QVariantMap Database::userProfile() {
    QVariantMap out;
    QSqlQuery q("SELECT currency, monthly_essential_expenses, theme_mode, reduced_motion, "
                "cash_on_hand, cash_on_hand_updated_at FROM user_profile WHERE id = 1", m_db);
    if (q.exec() && q.next()) {
        out["currency"] = q.value(0).toString();
        out["monthlyEssentialExpenses"] = q.value(1).toLongLong();
        out["themeMode"] = q.value(2).toString();
        out["reducedMotion"] = q.value(3).toInt() != 0;
        out["cashOnHand"] = q.value(4).toLongLong();
        out["cashOnHandUpdatedAt"] = q.value(5).toString();
    }
    QSqlQuery aiQ("SELECT endpoint, model, api_key FROM ai_config WHERE id = 1", m_db);
    if (aiQ.exec() && aiQ.next()) {
        out["aiEndpoint"] = aiQ.value(0).toString();
        out["aiModel"] = aiQ.value(1).toString();
        out["aiApiKey"] = aiQ.value(2).toString();
    }
    return out;
}

bool Database::setThemeMode(const QString &mode) {
    if (mode != "omarchy" && mode != "artaku")
        return false;
    QSqlQuery q(m_db);
    q.prepare("UPDATE user_profile SET theme_mode = :mode, updated_at = :now WHERE id = 1");
    q.bindValue(":mode", mode);
    q.bindValue(":now", nowIso());
    return q.exec();
}

bool Database::setReducedMotion(bool enabled) {
    QSqlQuery q(m_db);
    q.prepare("UPDATE user_profile SET reduced_motion = :val, updated_at = :now WHERE id = 1");
    q.bindValue(":val", enabled ? 1 : 0);
    q.bindValue(":now", nowIso());
    return q.exec();
}

bool Database::setMonthlyEssentialExpenses(qint64 amount) {
    if (amount < 0)
        return false;
    QSqlQuery q(m_db);
    q.prepare("UPDATE user_profile SET monthly_essential_expenses = :amt, updated_at = :now WHERE id = 1");
    q.bindValue(":amt", amount);
    q.bindValue(":now", nowIso());
    return q.exec();
}

bool Database::updateCashOnHand(qint64 newAmount, bool logAdjustmentRecord, const QString &txDate,
                                const QString &category, const QString &note) {
    if (newAmount < 0)
        return false;

    m_db.transaction();
    qint64 previousAmount = 0;
    {
        QSqlQuery sel("SELECT cash_on_hand FROM user_profile WHERE id = 1", m_db);
        if (!sel.exec() || !sel.next()) {
            m_lastError = sel.lastError().text();
            m_db.rollback();
            return false;
        }
        previousAmount = sel.value(0).toLongLong();
    }

    const QString now = nowIso();
    const QString effectiveDate = txDate.trimmed().isEmpty() ? QDate::currentDate().toString("yyyy-MM-dd") : txDate.trimmed();
    QSqlQuery upd(m_db);
    upd.prepare("UPDATE user_profile SET cash_on_hand = :amt, cash_on_hand_updated_at = :date, updated_at = :now WHERE id = 1");
    upd.bindValue(":amt", newAmount);
    upd.bindValue(":date", effectiveDate);
    upd.bindValue(":now", now);
    if (!upd.exec()) {
        m_lastError = upd.lastError().text();
        m_db.rollback();
        return false;
    }

    const qint64 delta = newAmount - previousAmount;
    if (logAdjustmentRecord && delta != 0) {
        const QString txType = (delta < 0) ? QStringLiteral("expense") : QStringLiteral("income");
        const qint64 absDelta = qAbs(delta);
        const QString finalCat = category.trimmed().isEmpty() ? QStringLiteral("Other") : category.trimmed();
        const QString finalDesc = note.trimmed().isEmpty()
                                      ? QString("Cash-on-hand adjustment (%1 -> %2)").arg(previousAmount).arg(newAmount)
                                      : note.trimmed();
        const qint64 txId = addTransaction(absDelta, effectiveDate, finalCat, finalDesc,
                                           txType, QStringLiteral("confirmed"), QStringLiteral("none"), -1, {});
        if (txId < 0) {
            m_db.rollback();
            return false;
        }
    }

    if (!m_db.commit())
        return false;

    logAudit("user", "update_cash_on_hand",
             QString("{\"previous\":%1,\"new\":%2,\"delta\":%3,\"loggedRecord\":%4}")
                 .arg(previousAmount)
                 .arg(newAmount)
                 .arg(delta)
                 .arg(logAdjustmentRecord && delta != 0 ? "true" : "false"));
    return true;
}

bool Database::setAiConfig(const QString &endpoint, const QString &model, const QString &apiKey) {
    QSqlQuery q(m_db);
    q.prepare("UPDATE ai_config SET endpoint = :ep, model = :model, api_key = :key, updated_at = :now WHERE id = 1");
    q.bindValue(":ep", endpoint.trimmed());
    q.bindValue(":model", model.trimmed());
    q.bindValue(":key", apiKey.trimmed());
    q.bindValue(":now", nowIso());
    return q.exec();
}

QVariantList Database::categories() {
    QVariantList list;
    QSqlQuery q("SELECT id, name, kind FROM categories ORDER BY kind, name", m_db);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return list;
    }
    while (q.next()) {
        QVariantMap m;
        m["id"] = q.value(0).toLongLong();
        m["name"] = q.value(1).toString();
        m["kind"] = q.value(2).toString();
        list.append(m);
    }
    return list;
}

QVariantList Database::transactions(const QString &monthPrefix, const QString &typeFilter, bool includeNotes) {
    QVariantList list;
    QString sql = "SELECT t.id, t.amount, t.tx_date, COALESCE(c.name, 'Other'), t.description, "
                  "t.tx_type, t.status, t.recurrence, COALESCE(t.goal_id, -1), t.notes, t.created_at "
                  "FROM transactions t LEFT JOIN categories c ON t.category_id = c.id WHERE 1=1";
    if (!monthPrefix.isEmpty())
        sql += " AND t.tx_date LIKE :month";
    if (!typeFilter.isEmpty())
        sql += " AND t.tx_type = :type";
    sql += " ORDER BY t.tx_date DESC, t.id DESC";

    QSqlQuery q(m_db);
    q.prepare(sql);
    if (!monthPrefix.isEmpty())
        q.bindValue(":month", monthPrefix + "%");
    if (!typeFilter.isEmpty())
        q.bindValue(":type", typeFilter);

    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return list;
    }

    while (q.next()) {
        QVariantMap m;
        m["id"] = q.value(0).toLongLong();
        m["amount"] = q.value(1).toLongLong();
        m["txDate"] = q.value(2).toString();
        m["category"] = q.value(3).toString();
        m["description"] = q.value(4).toString();
        m["txType"] = q.value(5).toString();
        m["status"] = q.value(6).toString();
        m["recurrence"] = q.value(7).toString();
        m["goalId"] = q.value(8).toLongLong();
        if (includeNotes)
            m["notes"] = q.value(9).toString();
        m["createdAt"] = q.value(10).toString();
        list.append(m);
    }
    return list;
}

qint64 Database::addTransaction(qint64 amount, const QString &txDate, const QString &categoryName,
                                const QString &description, const QString &txType,
                                const QString &status, const QString &recurrence,
                                qint64 goalId, const QString &notes) {
    if (amount <= 0)
        return -1;
    const QString kind = (txType == "income") ? "income" : "expense";
    const qint64 catId = ensureCategory(categoryName.isEmpty() ? "Other" : categoryName, kind);

    QSqlQuery q(m_db);
    q.prepare("INSERT INTO transactions (amount, tx_date, category_id, description, tx_type, status, recurrence, goal_id, notes, created_at) "
              "VALUES (:amount, :tx_date, :cat_id, :desc, :tx_type, :status, :recurrence, :goal_id, :notes, :now)");
    q.bindValue(":amount", amount);
    q.bindValue(":tx_date", txDate);
    q.bindValue(":cat_id", catId > 0 ? catId : QVariant());
    q.bindValue(":desc", description);
    q.bindValue(":tx_type", txType);
    q.bindValue(":status", status);
    q.bindValue(":recurrence", recurrence);
    q.bindValue(":goal_id", goalId > 0 ? goalId : QVariant());
    q.bindValue(":notes", notes);
    q.bindValue(":now", nowIso());

    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return -1;
    }
    return q.lastInsertId().toLongLong();
}

bool Database::updateTransaction(qint64 id, qint64 amount, const QString &txDate, const QString &categoryName,
                                 const QString &description, const QString &txType,
                                 const QString &status, qint64 goalId, const QString &notes) {
    if (amount <= 0)
        return false;
    const QString kind = (txType == "income") ? "income" : "expense";
    const qint64 catId = ensureCategory(categoryName.isEmpty() ? "Other" : categoryName, kind);

    QSqlQuery q(m_db);
    q.prepare("UPDATE transactions SET amount = :amount, tx_date = :tx_date, category_id = :cat_id, "
              "description = :desc, tx_type = :tx_type, status = :status, goal_id = :goal_id, notes = :notes "
              "WHERE id = :id");
    q.bindValue(":amount", amount);
    q.bindValue(":tx_date", txDate);
    q.bindValue(":cat_id", catId > 0 ? catId : QVariant());
    q.bindValue(":desc", description);
    q.bindValue(":tx_type", txType);
    q.bindValue(":status", status);
    q.bindValue(":goal_id", goalId > 0 ? goalId : QVariant());
    q.bindValue(":notes", notes);
    q.bindValue(":id", id);
    return q.exec();
}

bool Database::deleteTransaction(qint64 id) {
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM transactions WHERE id = :id");
    q.bindValue(":id", id);
    return q.exec();
}

bool Database::confirmPlannedTransaction(qint64 id) {
    QSqlQuery q(m_db);
    q.prepare("UPDATE transactions SET status = 'confirmed' WHERE id = :id");
    q.bindValue(":id", id);
    return q.exec();
}

int Database::generateRecurringForMonth(const QString &targetMonth) {
    const QDate targetFirst = QDate::fromString(targetMonth + "-01", "yyyy-MM-dd");
    if (!targetFirst.isValid())
        return 0;

    QSqlQuery q(m_db);
    q.prepare("SELECT t.amount, t.tx_date, COALESCE(c.name, 'Other'), t.description, "
              "t.tx_type, t.recurrence, COALESCE(t.goal_id, -1), t.notes "
              "FROM transactions t LEFT JOIN categories c ON t.category_id = c.id "
              "WHERE t.recurrence IN ('monthly', 'yearly') AND t.tx_date < :firstDay");
    q.bindValue(":firstDay", targetFirst.toString("yyyy-MM-dd"));
    if (!q.exec())
        return 0;

    int created = 0;
    while (q.next()) {
        const qint64 amount = q.value(0).toLongLong();
        const QDate srcDate = QDate::fromString(q.value(1).toString(), "yyyy-MM-dd");
        const QString catName = q.value(2).toString();
        const QString desc = q.value(3).toString();
        const QString txType = q.value(4).toString();
        const QString recurrence = q.value(5).toString();
        const qint64 goalId = q.value(6).toLongLong();
        const QString notes = q.value(7).toString();

        if (!srcDate.isValid())
            continue;
        if (recurrence == "yearly" && srcDate.month() != targetFirst.month())
            continue;

        QSqlQuery existsQ(m_db);
        existsQ.prepare("SELECT 1 FROM transactions WHERE description = :desc AND tx_type = :type AND tx_date LIKE :month LIMIT 1");
        existsQ.bindValue(":desc", desc);
        existsQ.bindValue(":type", txType);
        existsQ.bindValue(":month", targetMonth + "%");
        if (existsQ.exec() && existsQ.next())
            continue;

        const int clampedDay = qMin(srcDate.day(), targetFirst.daysInMonth());
        const QString newDate = QDate(targetFirst.year(), targetFirst.month(), clampedDay).toString("yyyy-MM-dd");
        if (addTransaction(amount, newDate, catName, desc, txType, "planned", "none", goalId, notes) > 0)
            ++created;
    }
    return created;
}

QVariantList Database::goals() {
    QVariantList list;
    QSqlQuery q("SELECT id, name, description, category, target_amount, current_amount, monthly_target, "
                "target_date, priority, status, goal_type, paid_amount FROM goals "
                "ORDER BY CASE WHEN status = 'completed' THEN 1 WHEN status = 'archived' THEN 2 ELSE 0 END, "
                "priority ASC, id ASC", m_db);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return list;
    }
    while (q.next()) {
        QVariantMap m;
        m["id"] = q.value(0).toLongLong();
        m["name"] = q.value(1).toString();
        m["description"] = q.value(2).toString();
        m["category"] = q.value(3).toString();
        m["targetAmount"] = q.value(4).toLongLong();
        m["currentAmount"] = q.value(5).toLongLong();
        m["monthlyTarget"] = q.value(6).toLongLong();
        m["targetDate"] = q.value(7).toString();
        m["priority"] = q.value(8).toInt();
        m["status"] = q.value(9).toString();
        m["goalType"] = q.value(10).toString();
        m["paidAmount"] = q.value(11).toLongLong();
        list.append(m);
    }
    return list;
}

qint64 Database::addGoal(const QString &name, const QString &description, const QString &category,
                         qint64 targetAmount, qint64 currentAmount, qint64 monthlyTarget,
                         const QString &targetDate, int priority, const QString &goalType) {
    const QString now = nowIso();
    const QString normalizedType = (goalType == "reserve") ? QStringLiteral("reserve") : QStringLiteral("purchase");
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO goals (name, description, category, target_amount, current_amount, monthly_target, "
              "target_date, priority, status, goal_type, paid_amount, created_at, updated_at) "
              "VALUES (:name, :desc, :cat, :target, :current, :monthly, :tdate, :prio, 'active', :gtype, 0, :now, :now)");
    q.bindValue(":name", name);
    q.bindValue(":desc", description);
    q.bindValue(":cat", category.isEmpty() ? "Other" : category);
    q.bindValue(":target", qMax<qint64>(0, targetAmount));
    q.bindValue(":current", qMax<qint64>(0, currentAmount));
    q.bindValue(":monthly", qMax<qint64>(0, monthlyTarget));
    q.bindValue(":tdate", targetDate);
    q.bindValue(":prio", priority);
    q.bindValue(":gtype", normalizedType);
    q.bindValue(":now", now);

    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return -1;
    }
    return q.lastInsertId().toLongLong();
}

bool Database::updateGoal(qint64 id, const QString &name, const QString &description, const QString &category,
                          qint64 targetAmount, qint64 monthlyTarget, const QString &targetDate, int priority,
                          const QString &goalType) {
    const QString normalizedType = (goalType == "reserve") ? QStringLiteral("reserve") : QStringLiteral("purchase");
    QSqlQuery q(m_db);
    q.prepare("UPDATE goals SET name = :name, description = :desc, category = :cat, target_amount = :target, "
              "monthly_target = :monthly, target_date = :tdate, priority = :prio, goal_type = :gtype, updated_at = :now WHERE id = :id");
    q.bindValue(":name", name);
    q.bindValue(":desc", description);
    q.bindValue(":cat", category);
    q.bindValue(":target", qMax<qint64>(0, targetAmount));
    q.bindValue(":monthly", qMax<qint64>(0, monthlyTarget));
    q.bindValue(":tdate", targetDate);
    q.bindValue(":prio", priority);
    q.bindValue(":gtype", normalizedType);
    q.bindValue(":now", nowIso());
    q.bindValue(":id", id);
    return q.exec();
}

bool Database::setGoalStatus(qint64 id, const QString &status) {
    QSqlQuery q(m_db);
    q.prepare("UPDATE goals SET status = :status, updated_at = :now WHERE id = :id");
    q.bindValue(":status", status);
    q.bindValue(":now", nowIso());
    q.bindValue(":id", id);
    return q.exec();
}

bool Database::addGoalContribution(qint64 goalId, qint64 amount, const QString &txDate, const QString &description) {
    if (goalId <= 0 || amount <= 0)
        return false;
    m_db.transaction();
    QSqlQuery upd(m_db);
    upd.prepare("UPDATE goals SET current_amount = current_amount + :amt, updated_at = :now WHERE id = :id");
    upd.bindValue(":amt", amount);
    upd.bindValue(":now", nowIso());
    upd.bindValue(":id", goalId);
    if (!upd.exec() || upd.numRowsAffected() == 0) {
        m_db.rollback();
        return false;
    }

    const qint64 txId = addTransaction(amount, txDate, "Emergency Fund", description,
                                       "savings_contribution", "confirmed", "none", goalId, {});
    if (txId < 0) {
        m_db.rollback();
        return false;
    }
    return m_db.commit();
}

bool Database::completeGoal(qint64 goalId, qint64 paidAmount, bool recordExpense, bool deductCashOnHand,
                            const QString &txDate, const QString &description) {
    if (goalId <= 0 || paidAmount < 0)
        return false;

    const QString effectiveDate = txDate.trimmed().isEmpty() ? QDate::currentDate().toString("yyyy-MM-dd") : txDate.trimmed();
    m_db.transaction();
    QSqlQuery sel(m_db);
    sel.prepare("SELECT name, category FROM goals WHERE id = :id");
    sel.bindValue(":id", goalId);
    if (!sel.exec() || !sel.next()) {
        m_lastError = sel.lastError().text();
        m_db.rollback();
        return false;
    }
    const QString goalName = sel.value(0).toString();
    const QString goalCategory = sel.value(1).toString();

    QSqlQuery upd(m_db);
    upd.prepare("UPDATE goals SET status = 'completed', paid_amount = :paid, updated_at = :now WHERE id = :id");
    upd.bindValue(":paid", paidAmount);
    upd.bindValue(":now", nowIso());
    upd.bindValue(":id", goalId);
    if (!upd.exec() || upd.numRowsAffected() == 0) {
        m_lastError = upd.lastError().text();
        m_db.rollback();
        return false;
    }

    if (recordExpense && paidAmount > 0) {
        const QString finalDesc = description.trimmed().isEmpty()
                                      ? QString("Completed goal: %1").arg(goalName)
                                      : description.trimmed();
        const qint64 txId = addTransaction(
            paidAmount, effectiveDate, goalCategory.isEmpty() ? QStringLiteral("Other") : goalCategory,
            finalDesc, QStringLiteral("expense"), QStringLiteral("confirmed"), QStringLiteral("none"), goalId, {});
        if (txId < 0) {
            m_db.rollback();
            return false;
        }
    }

    if (deductCashOnHand && paidAmount > 0) {
        QSqlQuery cashUpd(m_db);
        cashUpd.prepare("UPDATE user_profile SET cash_on_hand = MAX(0, cash_on_hand - :paid), "
                        "cash_on_hand_updated_at = :date, updated_at = :now WHERE id = 1");
        cashUpd.bindValue(":paid", paidAmount);
        cashUpd.bindValue(":date", effectiveDate);
        cashUpd.bindValue(":now", nowIso());
        if (!cashUpd.exec()) {
            m_lastError = cashUpd.lastError().text();
            m_db.rollback();
            return false;
        }
    }

    if (!m_db.commit())
        return false;

    logAudit("user", "complete_goal",
             QString("{\"goalId\":%1,\"paidAmount\":%2,\"recordExpense\":%3,\"deductCashOnHand\":%4}")
                 .arg(goalId)
                 .arg(paidAmount)
                 .arg(recordExpense ? "true" : "false")
                 .arg(deductCashOnHand ? "true" : "false"));
    return true;
}

bool Database::withdrawFromGoal(qint64 goalId, qint64 amount, const QString &reason, const QString &txDate,
                                bool addToCashOnHand, bool logExpense) {
    if (goalId <= 0 || amount <= 0 || reason.trimmed().isEmpty())
        return false;

    const QString effectiveDate = txDate.trimmed().isEmpty() ? QDate::currentDate().toString("yyyy-MM-dd") : txDate.trimmed();
    const QString cleanReason = reason.trimmed();

    m_db.transaction();
    QSqlQuery sel(m_db);
    sel.prepare("SELECT name, category, current_amount FROM goals WHERE id = :id");
    sel.bindValue(":id", goalId);
    if (!sel.exec() || !sel.next()) {
        m_lastError = sel.lastError().text();
        m_db.rollback();
        return false;
    }
    const QString goalName = sel.value(0).toString();
    const QString goalCategory = sel.value(1).toString();
    const qint64 currentAmount = sel.value(2).toLongLong();
    if (amount > currentAmount) {
        m_lastError = QStringLiteral("Insufficient goal balance.");
        m_db.rollback();
        return false;
    }

    QSqlQuery upd(m_db);
    upd.prepare("UPDATE goals SET current_amount = current_amount - :amt, updated_at = :now WHERE id = :id");
    upd.bindValue(":amt", amount);
    upd.bindValue(":now", nowIso());
    upd.bindValue(":id", goalId);
    if (!upd.exec() || upd.numRowsAffected() == 0) {
        m_lastError = upd.lastError().text();
        m_db.rollback();
        return false;
    }

    const QString cat = goalCategory.isEmpty() ? QStringLiteral("Other") : goalCategory;
    const QString withdrawDesc = QString("[%1] %2").arg(goalName, cleanReason);
    const qint64 wTxId = addTransaction(amount, effectiveDate, cat, withdrawDesc,
                                        QStringLiteral("withdrawal"), QStringLiteral("confirmed"),
                                        QStringLiteral("none"), goalId, {});
    if (wTxId < 0) {
        m_db.rollback();
        return false;
    }

    if (logExpense) {
        const qint64 expTxId = addTransaction(amount, effectiveDate, cat, cleanReason,
                                              QStringLiteral("expense"), QStringLiteral("confirmed"),
                                              QStringLiteral("none"), goalId, {});
        if (expTxId < 0) {
            m_db.rollback();
            return false;
        }
    } else if (addToCashOnHand) {
        QSqlQuery cashUpd(m_db);
        cashUpd.prepare("UPDATE user_profile SET cash_on_hand = cash_on_hand + :amt, "
                        "cash_on_hand_updated_at = :date, updated_at = :now WHERE id = 1");
        cashUpd.bindValue(":amt", amount);
        cashUpd.bindValue(":date", effectiveDate);
        cashUpd.bindValue(":now", nowIso());
        if (!cashUpd.exec()) {
            m_lastError = cashUpd.lastError().text();
            m_db.rollback();
            return false;
        }
    }

    if (!m_db.commit())
        return false;

    logAudit("user", "withdraw_goal",
             QString("{\"goalId\":%1,\"amount\":%2,\"reason\":\"%3\",\"addToCashOnHand\":%4,\"logExpense\":%5}")
                 .arg(goalId)
                 .arg(amount)
                 .arg(cleanReason)
                 .arg(addToCashOnHand ? "true" : "false")
                 .arg(logExpense ? "true" : "false"));
    return true;
}

bool Database::transferBetweenGoals(qint64 fromGoalId, qint64 toGoalId, qint64 amount,
                                    const QString &reason, const QString &txDate) {
    Q_UNUSED(txDate)
    if (fromGoalId <= 0 || toGoalId <= 0 || fromGoalId == toGoalId || amount <= 0 || reason.trimmed().isEmpty())
        return false;

    const QString cleanReason = reason.trimmed();
    m_db.transaction();

    QSqlQuery selFrom(m_db);
    selFrom.prepare("SELECT current_amount FROM goals WHERE id = :id");
    selFrom.bindValue(":id", fromGoalId);
    if (!selFrom.exec() || !selFrom.next()) {
        m_lastError = selFrom.lastError().text();
        m_db.rollback();
        return false;
    }
    if (selFrom.value(0).toLongLong() < amount) {
        m_lastError = QStringLiteral("Insufficient source goal balance.");
        m_db.rollback();
        return false;
    }

    QSqlQuery selTo(m_db);
    selTo.prepare("SELECT status FROM goals WHERE id = :id");
    selTo.bindValue(":id", toGoalId);
    if (!selTo.exec() || !selTo.next()) {
        m_lastError = selTo.lastError().text();
        m_db.rollback();
        return false;
    }
    const QString toStatus = selTo.value(0).toString();
    if (toStatus == "completed" || toStatus == "archived") {
        m_lastError = QStringLiteral("Destination goal is not active.");
        m_db.rollback();
        return false;
    }

    const QString now = nowIso();
    QSqlQuery dec(m_db);
    dec.prepare("UPDATE goals SET current_amount = current_amount - :amt, updated_at = :now WHERE id = :id");
    dec.bindValue(":amt", amount);
    dec.bindValue(":now", now);
    dec.bindValue(":id", fromGoalId);
    if (!dec.exec() || dec.numRowsAffected() == 0) {
        m_lastError = dec.lastError().text();
        m_db.rollback();
        return false;
    }

    QSqlQuery inc(m_db);
    inc.prepare("UPDATE goals SET current_amount = current_amount + :amt, updated_at = :now WHERE id = :id");
    inc.bindValue(":amt", amount);
    inc.bindValue(":now", now);
    inc.bindValue(":id", toGoalId);
    if (!inc.exec() || inc.numRowsAffected() == 0) {
        m_lastError = inc.lastError().text();
        m_db.rollback();
        return false;
    }

    if (!m_db.commit())
        return false;

    logAudit("user", "transfer_goal",
             QString("{\"fromGoalId\":%1,\"toGoalId\":%2,\"amount\":%3,\"reason\":\"%4\"}")
                 .arg(fromGoalId)
                 .arg(toGoalId)
                 .arg(amount)
                 .arg(cleanReason));
    return true;
}

QVariantList Database::activeRoadmapAllocations() {
    QVariantList list;
    QSqlQuery q("SELECT ra.goal_id, g.name, ra.priority, ra.monthly_allocation, g.target_amount, g.current_amount "
                "FROM roadmap_allocations ra "
                "JOIN roadmap_versions rv ON ra.roadmap_version_id = rv.id "
                "JOIN goals g ON ra.goal_id = g.id "
                "WHERE rv.is_active = 1 ORDER BY ra.priority ASC", m_db);
    if (!q.exec())
        return list;
    while (q.next()) {
        QVariantMap m;
        m["goalId"] = q.value(0).toLongLong();
        m["goalName"] = q.value(1).toString();
        m["priority"] = q.value(2).toInt();
        m["monthlyAllocation"] = q.value(3).toLongLong();
        m["targetAmount"] = q.value(4).toLongLong();
        m["currentAmount"] = q.value(5).toLongLong();
        list.append(m);
    }
    return list;
}

QVariantList Database::roadmapVersions() {
    QVariantList list;
    QSqlQuery q("SELECT id, version_number, label, reason, source, agent_name, is_active, created_at "
                "FROM roadmap_versions ORDER BY version_number DESC", m_db);
    if (!q.exec())
        return list;
    while (q.next()) {
        QVariantMap m;
        m["id"] = q.value(0).toLongLong();
        m["versionNumber"] = q.value(1).toInt();
        m["label"] = q.value(2).toString();
        m["reason"] = q.value(3).toString();
        m["source"] = q.value(4).toString();
        m["agentName"] = q.value(5).toString();
        m["isActive"] = q.value(6).toInt() != 0;
        m["createdAt"] = q.value(7).toString();
        list.append(m);
    }
    return list;
}

bool Database::saveRoadmapVersion(const QVariantList &allocations, const QString &reason,
                                  const QString &source, const QString &agentName) {
    m_db.transaction();
    QSqlQuery verQ("SELECT COALESCE(MAX(version_number), 0) FROM roadmap_versions", m_db);
    int nextVer = 1;
    if (verQ.exec() && verQ.next())
        nextVer = verQ.value(0).toInt() + 1;

    QSqlQuery deactivate(m_db);
    if (!deactivate.exec("UPDATE roadmap_versions SET is_active = 0")) {
        m_db.rollback();
        return false;
    }

    QSqlQuery ins(m_db);
    ins.prepare("INSERT INTO roadmap_versions (version_number, label, reason, source, agent_name, is_active, created_at) "
                "VALUES (:ver, :label, :reason, :source, :agent, 1, :now)");
    ins.bindValue(":ver", nextVer);
    ins.bindValue(":label", nextVer == 1 ? "Original" : QString("Version %1").arg(nextVer));
    ins.bindValue(":reason", reason);
    ins.bindValue(":source", source);
    ins.bindValue(":agent", agentName);
    ins.bindValue(":now", nowIso());
    if (!ins.exec()) {
        m_db.rollback();
        return false;
    }
    const qint64 versionId = ins.lastInsertId().toLongLong();

    for (const QVariant &item : allocations) {
        const QVariantMap a = item.toMap();
        QSqlQuery allocIns(m_db);
        allocIns.prepare("INSERT INTO roadmap_allocations (roadmap_version_id, goal_id, priority, monthly_allocation) "
                         "VALUES (:vid, :gid, :prio, :amt)");
        allocIns.bindValue(":vid", versionId);
        allocIns.bindValue(":gid", a.value("goalId").toLongLong());
        allocIns.bindValue(":prio", a.value("priority").toInt());
        allocIns.bindValue(":amt", a.value("monthlyAllocation").toLongLong());
        if (!allocIns.exec()) {
            m_db.rollback();
            return false;
        }
    }

    logAudit(agentName.isEmpty() ? "user" : agentName, "save_roadmap_version",
             QString("{\"version\":%1}").arg(nextVer));
    return m_db.commit();
}

bool Database::restoreRoadmapVersion(qint64 versionId) {
    m_db.transaction();
    QSqlQuery deactivate(m_db);
    if (!deactivate.exec("UPDATE roadmap_versions SET is_active = 0")) {
        m_db.rollback();
        return false;
    }
    QSqlQuery activate(m_db);
    activate.prepare("UPDATE roadmap_versions SET is_active = 1 WHERE id = :id");
    activate.bindValue(":id", versionId);
    if (!activate.exec() || activate.numRowsAffected() == 0) {
        m_db.rollback();
        return false;
    }
    logAudit("user", "restore_roadmap_version", QString("{\"versionId\":%1}").arg(versionId));
    return m_db.commit();
}

QVariantList Database::pendingProposals() {
    QVariantList list;
    QSqlQuery q("SELECT id, agent_name, summary, reasoning, assumptions_json, proposed_allocations_json, created_at "
                "FROM agent_proposals WHERE status = 'pending' ORDER BY id DESC", m_db);
    if (!q.exec())
        return list;
    while (q.next()) {
        QVariantMap m;
        m["id"] = q.value(0).toLongLong();
        m["agentName"] = q.value(1).toString();
        m["summary"] = q.value(2).toString();
        m["reasoning"] = q.value(3).toString();
        m["assumptionsJson"] = q.value(4).toString();
        m["proposedAllocationsJson"] = q.value(5).toString();
        m["createdAt"] = q.value(6).toString();
        list.append(m);
    }
    return list;
}

qint64 Database::createProposal(const QString &agentName, const QString &summary, const QString &reasoning,
                                const QString &assumptionsJson, const QString &proposedAllocationsJson) {
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO agent_proposals (agent_name, summary, reasoning, assumptions_json, proposed_allocations_json, status, created_at) "
              "VALUES (:agent, :summary, :reasoning, :assumptions, :allocs, 'pending', :now)");
    q.bindValue(":agent", agentName);
    q.bindValue(":summary", summary);
    q.bindValue(":reasoning", reasoning);
    q.bindValue(":assumptions", assumptionsJson);
    q.bindValue(":allocs", proposedAllocationsJson);
    q.bindValue(":now", nowIso());
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return -1;
    }
    logAudit(agentName, "create_proposal", summary);
    return q.lastInsertId().toLongLong();
}

bool Database::decideProposal(qint64 proposalId, bool approve) {
    QSqlQuery fetch(m_db);
    fetch.prepare("SELECT agent_name, summary, proposed_allocations_json FROM agent_proposals WHERE id = :id AND status = 'pending'");
    fetch.bindValue(":id", proposalId);
    if (!fetch.exec() || !fetch.next())
        return false;

    const QString agentName = fetch.value(0).toString();
    const QString summary = fetch.value(1).toString();
    const QByteArray payloadBytes = fetch.value(2).toString().toUtf8();

    if (approve) {
        const QJsonDocument doc = QJsonDocument::fromJson(payloadBytes);
        if (doc.isArray()) {
            // Legacy roadmap-only allocations array
            const QJsonArray arr = doc.array();
            QVariantList allocs;
            for (const QJsonValue &v : arr)
                allocs.append(v.toObject().toVariantMap());
            if (!saveRoadmapVersion(allocs, summary, "ai_approved", agentName))
                return false;
        } else if (doc.isObject()) {
            const QJsonObject root = doc.object();
            const QJsonArray ops = root.value("operations").toArray();
            if (ops.isEmpty())
                return false;

            for (const QJsonValue &val : ops) {
                const QJsonObject op = val.toObject();
                const QString type = op.value("type").toString();
                bool ok = false;

                if (type == "add_transaction") {
                    ok = addTransaction(
                        static_cast<qint64>(op.value("amount").toDouble()),
                        op.value("txDate").toString(QDate::currentDate().toString("yyyy-MM-dd")),
                        op.value("category").toString("Other"),
                        op.value("description").toString(),
                        op.value("txType").toString("expense"),
                        op.value("status").toString("confirmed"),
                        op.value("recurrence").toString("none"),
                        static_cast<qint64>(op.value("goalId").toDouble(-1)),
                        op.value("notes").toString()) > 0;
                } else if (type == "update_transaction") {
                    ok = updateTransaction(
                        static_cast<qint64>(op.value("id").toDouble()),
                        static_cast<qint64>(op.value("amount").toDouble()),
                        op.value("txDate").toString(),
                        op.value("category").toString("Other"),
                        op.value("description").toString(),
                        op.value("txType").toString("expense"),
                        op.value("status").toString("confirmed"),
                        static_cast<qint64>(op.value("goalId").toDouble(-1)),
                        op.value("notes").toString());
                } else if (type == "delete_transaction") {
                    ok = deleteTransaction(static_cast<qint64>(op.value("id").toDouble()));
                } else if (type == "confirm_planned") {
                    ok = confirmPlannedTransaction(static_cast<qint64>(op.value("id").toDouble()));
                } else if (type == "add_goal") {
                    ok = addGoal(
                        op.value("name").toString(),
                        op.value("description").toString(),
                        op.value("category").toString("Other"),
                        static_cast<qint64>(op.value("targetAmount").toDouble()),
                        static_cast<qint64>(op.value("currentAmount").toDouble()),
                        static_cast<qint64>(op.value("monthlyTarget").toDouble()),
                        op.value("targetDate").toString(),
                        op.value("priority").toInt(1),
                        op.value("goalType").toString("purchase")) > 0;
                } else if (type == "update_goal") {
                    ok = updateGoal(
                        static_cast<qint64>(op.value("id").toDouble()),
                        op.value("name").toString(),
                        op.value("description").toString(),
                        op.value("category").toString("Other"),
                        static_cast<qint64>(op.value("targetAmount").toDouble()),
                        static_cast<qint64>(op.value("monthlyTarget").toDouble()),
                        op.value("targetDate").toString(),
                        op.value("priority").toInt(1),
                        op.value("goalType").toString("purchase"));
                } else if (type == "contribute_goal") {
                    ok = addGoalContribution(
                        static_cast<qint64>(op.value("goalId").toDouble()),
                        static_cast<qint64>(op.value("amount").toDouble()),
                        op.value("txDate").toString(QDate::currentDate().toString("yyyy-MM-dd")),
                        op.value("description").toString("AI-assisted contribution"));
                } else if (type == "complete_goal") {
                    ok = completeGoal(
                        static_cast<qint64>(op.value("goalId").toDouble()),
                        static_cast<qint64>(op.value("paidAmount").toDouble()),
                        op.value("recordExpense").toBool(true),
                        op.value("deductCashOnHand").toBool(false),
                        op.value("txDate").toString(QDate::currentDate().toString("yyyy-MM-dd")),
                        op.value("description").toString());
                } else if (type == "withdraw_goal") {
                    ok = withdrawFromGoal(
                        static_cast<qint64>(op.value("goalId").toDouble()),
                        static_cast<qint64>(op.value("amount").toDouble()),
                        op.value("reason").toString(),
                        op.value("txDate").toString(QDate::currentDate().toString("yyyy-MM-dd")),
                        op.value("addToCashOnHand").toBool(false),
                        op.value("logExpense").toBool(true));
                } else if (type == "transfer_goal") {
                    ok = transferBetweenGoals(
                        static_cast<qint64>(op.value("fromGoalId").toDouble()),
                        static_cast<qint64>(op.value("toGoalId").toDouble()),
                        static_cast<qint64>(op.value("amount").toDouble()),
                        op.value("reason").toString(),
                        op.value("txDate").toString(QDate::currentDate().toString("yyyy-MM-dd")));
                } else if (type == "update_cash_on_hand") {
                    ok = updateCashOnHand(
                        static_cast<qint64>(op.value("newAmount").toDouble()),
                        op.value("logAdjustmentRecord").toBool(false),
                        op.value("txDate").toString(QDate::currentDate().toString("yyyy-MM-dd")),
                        op.value("category").toString("Other"),
                        op.value("note").toString());
                } else if (type == "set_goal_status") {
                    ok = setGoalStatus(static_cast<qint64>(op.value("id").toDouble()), op.value("status").toString("active"));
                } else if (type == "set_essential_expenses") {
                    ok = setMonthlyEssentialExpenses(static_cast<qint64>(op.value("amount").toDouble()));
                } else if (type == "save_roadmap") {
                    const QJsonArray arr = op.value("allocations").toArray();
                    QVariantList allocs;
                    for (const QJsonValue &v : arr)
                        allocs.append(v.toObject().toVariantMap());
                    ok = saveRoadmapVersion(allocs, op.value("reason").toString(summary), "ai_approved", agentName);
                }

                if (!ok)
                    return false;
            }
        }
    }

    QSqlQuery upd(m_db);
    upd.prepare("UPDATE agent_proposals SET status = :st, decided_at = :now WHERE id = :id");
    upd.bindValue(":st", approve ? "approved" : "rejected");
    upd.bindValue(":now", nowIso());
    upd.bindValue(":id", proposalId);
    if (!upd.exec())
        return false;

    logAudit("user", approve ? "approve_proposal" : "reject_proposal", QString("{\"proposalId\":%1}").arg(proposalId));
    return true;
}

QVariantList Database::aiSessions() {
    QVariantList list;
    QSqlQuery q("SELECT s.id, s.title, s.updated_at, "
                "(SELECT COUNT(*) FROM ai_messages m WHERE m.session_id = s.id) AS msg_count "
                "FROM ai_sessions s ORDER BY s.updated_at DESC, s.id DESC", m_db);
    if (!q.exec())
        return list;
    while (q.next()) {
        QVariantMap m;
        m["id"] = q.value(0).toLongLong();
        m["title"] = q.value(1).toString();
        m["updatedAt"] = q.value(2).toString();
        m["messageCount"] = q.value(3).toInt();
        list.append(m);
    }
    return list;
}

qint64 Database::createAiSession(const QString &title) {
    const QString now = nowIso();
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO ai_sessions (title, created_at, updated_at) VALUES (:title, :now, :now)");
    q.bindValue(":title", title.trimmed().isEmpty() ? "New Session" : title.trimmed());
    q.bindValue(":now", now);
    if (!q.exec())
        return -1;
    return q.lastInsertId().toLongLong();
}

QVariantList Database::aiMessages(qint64 sessionId) {
    QVariantList list;
    QSqlQuery q(m_db);
    q.prepare("SELECT id, sender, content, created_at FROM ai_messages WHERE session_id = :sid ORDER BY id ASC");
    q.bindValue(":sid", sessionId);
    if (!q.exec())
        return list;
    while (q.next()) {
        QVariantMap m;
        m["id"] = q.value(0).toLongLong();
        m["sender"] = q.value(1).toString();
        m["content"] = q.value(2).toString();
        m["createdAt"] = q.value(3).toString();
        list.append(m);
    }
    return list;
}

qint64 Database::addAiMessage(qint64 sessionId, const QString &sender, const QString &content) {
    const QString now = nowIso();
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO ai_messages (session_id, sender, content, created_at) VALUES (:sid, :sender, :content, :now)");
    q.bindValue(":sid", sessionId);
    q.bindValue(":sender", sender);
    q.bindValue(":content", content);
    q.bindValue(":now", now);
    if (!q.exec())
        return -1;

    QSqlQuery upd(m_db);
    upd.prepare("UPDATE ai_sessions SET updated_at = :now WHERE id = :sid");
    upd.bindValue(":now", now);
    upd.bindValue(":sid", sessionId);
    upd.exec();
    return q.lastInsertId().toLongLong();
}

QJsonObject Database::exportSnapshot() {
    QJsonObject root;
    root["exportedAt"] = nowIso();
    root["profile"] = QJsonObject::fromVariantMap(userProfile());
    root["goals"] = QJsonArray::fromVariantList(goals());
    root["transactions"] = QJsonArray::fromVariantList(transactions({}, {}, true));
    root["roadmapVersions"] = QJsonArray::fromVariantList(roadmapVersions());
    root["activeAllocations"] = QJsonArray::fromVariantList(activeRoadmapAllocations());
    return root;
}

bool Database::logAudit(const QString &actor, const QString &action, const QString &detailJson) {
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO audit_logs (actor, action, detail_json, created_at) VALUES (:actor, :action, :detail, :now)");
    q.bindValue(":actor", actor);
    q.bindValue(":action", action);
    q.bindValue(":detail", detailJson);
    q.bindValue(":now", nowIso());
    return q.exec();
}

QVariantList Database::auditLogs(int limit) {
    QVariantList list;
    QSqlQuery q(m_db);
    q.prepare("SELECT actor, action, detail_json, created_at FROM audit_logs ORDER BY id DESC LIMIT :lim");
    q.bindValue(":lim", limit);
    if (!q.exec())
        return list;
    while (q.next()) {
        QVariantMap m;
        m["actor"] = q.value(0).toString();
        m["action"] = q.value(1).toString();
        m["detail"] = q.value(2).toString();
        m["createdAt"] = q.value(3).toString();
        list.append(m);
    }
    return list;
}

bool Database::importSnapshot(const QJsonObject &root) {
    if (!root.contains("transactions") && !root.contains("goals"))
        return false;

    m_db.transaction();
    QSqlQuery clear(m_db);
    if (!clear.exec("DELETE FROM transactions") || !clear.exec("DELETE FROM goals")) {
        m_db.rollback();
        return false;
    }

    const QJsonArray goalArr = root.value("goals").toArray();
    for (const QJsonValue &v : goalArr) {
        const QJsonObject g = v.toObject();
        addGoal(g.value("name").toString(), g.value("description").toString(),
                g.value("category").toString("Other"),
                static_cast<qint64>(g.value("targetAmount").toDouble()),
                static_cast<qint64>(g.value("currentAmount").toDouble()),
                static_cast<qint64>(g.value("monthlyTarget").toDouble()),
                g.value("targetDate").toString(), g.value("priority").toInt(1));
    }

    const QJsonArray txArr = root.value("transactions").toArray();
    for (const QJsonValue &v : txArr) {
        const QJsonObject t = v.toObject();
        addTransaction(static_cast<qint64>(t.value("amount").toDouble()),
                       t.value("txDate").toString(), t.value("category").toString("Other"),
                       t.value("description").toString(), t.value("txType").toString("expense"),
                       t.value("status").toString("confirmed"), t.value("recurrence").toString("none"),
                       -1, t.value("notes").toString());
    }

    logAudit("user", "import_json", QString("{\"goals\":%1,\"transactions\":%2}").arg(goalArr.size()).arg(txArr.size()));
    return m_db.commit();
}

QVariantList Database::monthlyHistory(int monthsCount) {
    QVariantList list;
    QSqlQuery q(m_db);
    q.prepare(
        "SELECT substr(tx_date, 1, 7) AS ym, "
        "COALESCE(SUM(CASE WHEN tx_type = 'income' AND status = 'confirmed' THEN amount ELSE 0 END), 0), "
        "COALESCE(SUM(CASE WHEN tx_type IN ('expense', 'debt_payment') AND status = 'confirmed' THEN amount ELSE 0 END), 0) "
        "FROM transactions GROUP BY ym ORDER BY ym DESC LIMIT :lim");
    q.bindValue(":lim", monthsCount);
    if (!q.exec())
        return list;
    while (q.next()) {
        const qint64 inc = q.value(1).toLongLong();
        const qint64 exp = q.value(2).toLongLong();
        QVariantMap m;
        m["month"] = q.value(0).toString();
        m["income"] = inc;
        m["expenses"] = exp;
        m["cashFlow"] = inc - exp;
        list.append(m);
    }
    return list;
}

QVariantList Database::categoryBreakdown(const QString &monthPrefix) {
    QVariantList list;
    QSqlQuery q(m_db);
    q.prepare(
        "SELECT COALESCE(c.name, 'Other') AS cat, SUM(t.amount) AS total "
        "FROM transactions t LEFT JOIN categories c ON t.category_id = c.id "
        "WHERE t.status = 'confirmed' AND t.tx_type IN ('expense', 'debt_payment') "
        "AND t.tx_date LIKE :month "
        "GROUP BY cat ORDER BY total DESC");
    q.bindValue(":month", monthPrefix + "%");
    if (!q.exec())
        return list;
    while (q.next()) {
        QVariantMap m;
        m["category"] = q.value(0).toString();
        m["total"] = q.value(1).toLongLong();
        list.append(m);
    }
    return list;
}
