#include "calculator.h"

#include <QVariantMap>
#include <algorithm>
#include <cmath>

FinancialSummary Calculator::summarizeMonth(const QVariantList &transactions,
                                            const QVariantList &goals,
                                            const QString &monthPrefix,
                                            qint64 monthlyEssentialExpenses) {
    FinancialSummary summary;

    for (const QVariant &item : transactions) {
        const QVariantMap tx = item.toMap();
        const QString date = tx.value("txDate").toString();
        if (!monthPrefix.isEmpty() && !date.startsWith(monthPrefix))
            continue;

        const qint64 amount = tx.value("amount").toLongLong();
        const QString type = tx.value("txType").toString();
        const QString status = tx.value("status").toString();

        if (status == "planned") {
            if (type == "expense" || type == "debt_payment")
                summary.plannedObligations += amount;
            continue;
        }

        if (type == "income") {
            summary.monthlyIncome += amount;
        } else if (type == "expense" || type == "debt_payment") {
            summary.monthlyExpenses += amount;
        }
    }

    summary.monthlyCashFlow = summary.monthlyIncome - summary.monthlyExpenses;
    summary.availableBudget = summary.monthlyCashFlow - summary.plannedObligations;

    for (const QVariant &item : goals) {
        const QVariantMap goal = item.toMap();
        const QString goalStatus = goal.value("status").toString();
        if (goalStatus == "archived" || goalStatus == "completed")
            continue;
        const qint64 current = goal.value("currentAmount").toLongLong();
        summary.totalSavings += current;
        if (goal.value("category").toString() == "Emergency Fund")
            summary.emergencyFundBalance += current;
    }

    summary.emergencyFundCoverage = emergencyFundCoverage(summary.emergencyFundBalance, monthlyEssentialExpenses);
    return summary;
}

double Calculator::goalProgressPercent(qint64 currentAmount, qint64 targetAmount) {
    if (targetAmount <= 0)
        return 0.0;
    const double pct = (static_cast<double>(currentAmount) / static_cast<double>(targetAmount)) * 100.0;
    return std::clamp(pct, 0.0, 100.0);
}

int Calculator::estimatedMonthsToGoal(qint64 currentAmount, qint64 targetAmount, qint64 monthlyAllocation) {
    if (targetAmount <= currentAmount)
        return 0;
    if (monthlyAllocation <= 0)
        return -1;
    const qint64 remaining = targetAmount - currentAmount;
    return static_cast<int>(std::ceil(static_cast<double>(remaining) / static_cast<double>(monthlyAllocation)));
}

double Calculator::emergencyFundCoverage(qint64 emergencyBalance, qint64 monthlyEssentialExpenses) {
    if (monthlyEssentialExpenses <= 0)
        return 0.0;
    return static_cast<double>(emergencyBalance) / static_cast<double>(monthlyEssentialExpenses);
}

qint64 Calculator::financialIndependenceTarget(qint64 monthlyLifestyleExpenses, double withdrawalRatePercent) {
    if (monthlyLifestyleExpenses <= 0 || withdrawalRatePercent <= 0.0)
        return 0;
    const double annualExpenses = static_cast<double>(monthlyLifestyleExpenses) * 12.0;
    return static_cast<qint64>(std::llround(annualExpenses / (withdrawalRatePercent / 100.0)));
}
