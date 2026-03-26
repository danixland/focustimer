// Ownership convention: QSystemTrayIcon uses Qt parent-child (parent = this).
// QMenu uses std::unique_ptr — QWidget parents must be QWidget*, not QObject*.

#include "TrayIcon.h"

#include <QAction>
#include <QCoreApplication>
#include <QMenu>
#include <QPainter>
#include <QPixmap>
#include <QPolygon>
#include <QSystemTrayIcon>

// ── Construction ──────────────────────────────────────────────────────────────

TrayIcon::TrayIcon(QObject* parent)
    : QObject(parent)
{
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        qWarning() << "TrayIcon: system tray not available; tray icon will be skipped";
        return;
    }

    m_menu = std::make_unique<QMenu>();

    auto* showAction = new QAction(QStringLiteral("Show Window"), m_menu.get());
    connect(showAction, &QAction::triggered, this, &TrayIcon::showWindowRequested);
    m_menu->addAction(showAction);

    m_menu->addSeparator();

    auto* quitAction = new QAction(QStringLiteral("Quit"), m_menu.get());
    connect(quitAction, &QAction::triggered, this,
            []() { QCoreApplication::quit(); });
    m_menu->addAction(quitAction);

    m_tray = new QSystemTrayIcon(this);
    m_tray->setContextMenu(m_menu.get());
    m_tray->setIcon(makeIcon(false));
    m_tray->setToolTip(QStringLiteral("Focus Timer"));

    connect(m_tray, &QSystemTrayIcon::activated,
            this, [this](QSystemTrayIcon::ActivationReason reason) {
                if (reason == QSystemTrayIcon::Trigger)
                    emit showWindowRequested();
            });

    m_tray->show();
}

TrayIcon::~TrayIcon() = default;

// ── Public interface ──────────────────────────────────────────────────────────

void TrayIcon::setRunning(bool running)
{
    if (!m_tray)
        return;
    m_tray->setIcon(makeIcon(running));
}

// ── Private helpers ───────────────────────────────────────────────────────────

QPixmap TrayIcon::makeIcon(bool running)
{
    constexpr int kSize = 22;
    QPixmap pixmap(kSize, kSize);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);

    // Background circle: green when running, gray when idle.
    const QColor fill = running ? QColor(64, 160, 64)    // green — active
                                : QColor(120, 120, 120); // gray  — idle
    painter.setBrush(fill);
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(1, 1, kSize - 2, kSize - 2);

    painter.setPen(QPen(Qt::white, 1.5, Qt::SolidLine, Qt::RoundCap));

    if (running) {
        // White play-triangle to indicate the timer is running.
        painter.setBrush(Qt::white);
        painter.setPen(Qt::NoPen);
        QPolygon tri;
        tri << QPoint(8, 6) << QPoint(8, 16) << QPoint(17, 11);
        painter.drawPolygon(tri);
    } else {
        // Minimal clock face: hour hand at 12, minute hand at 3.
        const int cx = kSize / 2;
        const int cy = kSize / 2;
        painter.drawLine(QPoint(cx, cy), QPoint(cx, cy - 5)); // 12 o'clock
        painter.drawLine(QPoint(cx, cy), QPoint(cx + 4, cy)); // 3 o'clock
        painter.setBrush(Qt::white);
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(QPoint(cx, cy), 1, 1); // center dot
    }

    return pixmap;
}
