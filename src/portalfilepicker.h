#pragma once

#include "filepicker.h"

class PortalFilePicker : public FilePicker {
    Q_OBJECT
public:
    explicit PortalFilePicker(QObject *parent = nullptr);

    void pickSaveFile(const QString &title, const QString &defaultName,
                      std::function<void(const QString &path)> callback) override;
    void pickOpenFile(const QString &title,
                      std::function<void(const QString &path)> callback) override;

private:
    void invokePortal(const QString &method, const QString &title, const QString &defaultName,
                      std::function<void(const QString &path)> callback);
};
