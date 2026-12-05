#pragma once

#include <QString>
#include <QStringList>

class Cli {
public:
    static bool isHeadlessCommand(const QStringList &args);
    static int run(const QStringList &args, const QString &dbPath = {});
};
