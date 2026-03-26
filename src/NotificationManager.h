#pragma once

// Ownership convention: QDBusInterface uses Qt parent-child ownership (parent = this).

#include <QObject>

class QDBusInterface;

class NotificationManager : public QObject {
    Q_OBJECT

public:
    explicit NotificationManager(QObject* parent = nullptr);
    ~NotificationManager() override = default;

    // Sends an org.freedesktop.Notifications Notify call.
    // timeoutMs: -1 = server default, 0 = never expire, >0 = expire after ms.
    void notify(const QString& summary, const QString& body, int timeoutMs = 4000);

private:
    QDBusInterface* m_iface;
};
