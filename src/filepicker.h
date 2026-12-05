#pragma once

#include <QObject>
#include <QString>

#include <functional>

class FilePicker : public QObject {
    Q_OBJECT
public:
    explicit FilePicker(QObject *parent = nullptr) : QObject(parent) {}
    ~FilePicker() override = default;

    virtual void pickSaveFile(const QString &title, const QString &defaultName,
                              std::function<void(const QString &path)> callback) = 0;
    virtual void pickOpenFile(const QString &title,
                              std::function<void(const QString &path)> callback) = 0;
};
