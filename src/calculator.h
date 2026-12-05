#pragma once

#include <QString>
#include <QVariantList>
#include <QtGlobal>

struct FinancialSummary {
    qint64 monthlyIncome = 0;
    qint64 monthlyExpenses = 0;
    qint64 monthlyCashFlow = 0;
    qint64 plannedObligations = 0;
    qint64 availableBudget = 0;
    qint64 totalSavings = 0;
    qint64 emergencyFundBalance = 0;
    double emergencyFundCoverage = 0.0;
};

// Deterministic financial calculation engine.
// AI agents may interpret these outputs, never replace them.
class Calculator {
public:
    static FinancialSummary summarizeMonth(const QVariantList &transactions,
                                           const QVariantList &goals,
                                           const QString &monthPrefix,
                                           qint64 monthlyEssentialExpenses);

    static double goalProgressPercent(qint64 currentAmount, qint64 targetAmount);
    static int estimatedMonthsToGoal(qint64 currentAmount, qint64 targetAmount, qint64 monthlyAllocation);
    static double emergencyFundCoverage(qint64 emergencyBalance, qint64 monthlyEssentialExpenses);
    static qint64 financialIndependenceTarget(qint64 monthlyLifestyleExpenses, double withdrawalRatePercent);
};
