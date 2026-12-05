// Portal file picker pattern adapted from Omacut (MIT, David Heinemeier Hansson).
#include "portalfilepicker.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QStringList>
#include <QUrl>
#include <QUuid>
#include <QVariantMap>

namespace {
class PortalResponseReceiver : public QObject {
    Q_OBJECT
public:
    PortalResponseReceiver(std::function<void(const QString &)> callback, QObject *parent = nullptr)
        : QObject(parent), m_callback(std::move(callback)) {}

public slots:
    void onResponse(uint responseCode, const QVariantMap &results) {
        QString selectedPath;
        if (responseCode == 0) {
            const QStringList uris = results.value("uris").toStringList();
            if (!uris.isEmpty())
                selectedPath = QUrl(uris.first()).toLocalFile();
        }
        if (m_callback)
            m_callback(selectedPath);
        deleteLater();
    }

private:
    std::function<void(const QString &)> m_callback;
};
} // namespace

PortalFilePicker::PortalFilePicker(QObject *parent) : FilePicker(parent) {}

void PortalFilePicker::pickSaveFile(const QString &title, const QString &defaultName,
                                    std::function<void(const QString &path)> callback) {
    invokePortal("SaveFile", title, defaultName, std::move(callback));
}

void PortalFilePicker::pickOpenFile(const QString &title,
                                    std::function<void(const QString &path)> callback) {
    invokePortal("OpenFile", title, QString(), std::move(callback));
}

void PortalFilePicker::invokePortal(const QString &method, const QString &title, const QString &defaultName,
                                    std::function<void(const QString &path)> callback) {
    QDBusInterface portal("org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop",
                          "org.freedesktop.portal.FileChooser", QDBusConnection::sessionBus());
    if (!portal.isValid()) {
        if (callback)
            callback(QString());
        return;
    }

    const QString token = "artaku_" + QUuid::createUuid().toString(QUuid::Id128);
    QVariantMap options;
    options.insert("handle_token", token);
    if (!defaultName.isEmpty())
        options.insert("current_name", defaultName);

    const QDBusPendingCall call = portal.asyncCall(method, QString(), title, options);
    auto *watcher = new QDBusPendingCallWatcher(call, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this,
            [this, callback = std::move(callback)](QDBusPendingCallWatcher *w) mutable {
                w->deleteLater();
                QDBusPendingReply<QDBusObjectPath> reply = *w;
                if (reply.isError()) {
                    if (callback)
                        callback(QString());
                    return;
                }
                const QString requestPath = reply.value().path();
                auto *receiver = new PortalResponseReceiver(std::move(callback), this);
                QDBusConnection::sessionBus().connect(
                    "org.freedesktop.portal.Desktop", requestPath,
                    "org.freedesktop.portal.Request", "Response",
                    receiver, SLOT(onResponse(uint,QVariantMap)));
            });
}

#include "portalfilepicker.moc"
