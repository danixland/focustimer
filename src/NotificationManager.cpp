// Ownership convention: QDBusInterface uses Qt parent-child ownership (parent = this).

#include "NotificationManager.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusPendingCallWatcher>

NotificationManager::NotificationManager(QObject* parent)
    : QObject(parent)
    , m_iface(new QDBusInterface(
          QStringLiteral("org.freedesktop.Notifications"),
          QStringLiteral("/org/freedesktop/Notifications"),
          QStringLiteral("org.freedesktop.Notifications"),
          QDBusConnection::sessionBus(),
          this))
{
    if (!m_iface->isValid())
        qWarning() << "NotificationManager: D-Bus Notifications interface unavailable:"
                   << m_iface->lastError().message();
}

void NotificationManager::notify(const QString& summary, const QString& body, int timeoutMs)
{
    if (!m_iface->isValid()) {
        qWarning() << "NotificationManager: interface not valid, skipping notification";
        return;
    }

    // org.freedesktop.Notifications.Notify signature:
    //   Notify(app_name s, replaces_id u, app_icon s, summary s, body s,
    //          actions as, hints a{sv}, expire_timeout i) -> (u)
    const QList<QVariant> args{
        QVariant(QStringLiteral("focustimer")),  // app_name
        QVariant(quint32(0)),                    // replaces_id (0 = new)
        QVariant(QString()),                     // app_icon
        QVariant(summary),                       // summary
        QVariant(body),                          // body
        QVariant(QStringList{}),                 // actions
        QVariant(QVariantMap{}),                 // hints
        QVariant(timeoutMs)                      // expire_timeout
    };

    QDBusPendingCall pending = m_iface->asyncCallWithArgumentList(
        QStringLiteral("Notify"), args);

    auto* watcher = new QDBusPendingCallWatcher(pending, this);
    connect(watcher, &QDBusPendingCallWatcher::finished,
            this, [](QDBusPendingCallWatcher* w) {
                if (w->isError())
                    qWarning() << "NotificationManager: Notify failed:"
                               << w->error().message();
                w->deleteLater();
            });
}
