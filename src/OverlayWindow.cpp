// Ownership convention: Qt parent-child (parent = MainWindow).

#include "OverlayWindow.h"

#include <QGuiApplication>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QScreen>
#include <QVBoxLayout>
#include <QWindow>

// ── Construction ──────────────────────────────────────────────────────────────

OverlayWindow::OverlayWindow(QWidget* parent)
    : QWidget(parent,
              Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool)
{
    setAttribute(Qt::WA_TranslucentBackground);

    m_messageLabel = new QLabel(this);
    m_messageLabel->setAlignment(Qt::AlignCenter);
    m_messageLabel->setWordWrap(true);
    QFont msgFont;
    msgFont.setPointSize(56);
    msgFont.setBold(true);
    m_messageLabel->setFont(msgFont);

    m_subtitleLabel = new QLabel(QStringLiteral("Click anywhere to dismiss"), this);
    m_subtitleLabel->setAlignment(Qt::AlignCenter);
    QFont subFont;
    subFont.setPointSize(16);
    m_subtitleLabel->setFont(subFont);
    m_subtitleLabel->setStyleSheet(QStringLiteral("color: rgba(220, 220, 220, 200);"));

    auto* layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignCenter);
    layout->setSpacing(16);
    layout->addWidget(m_messageLabel);
    layout->addWidget(m_subtitleLabel);
}

// ── Public interface ──────────────────────────────────────────────────────────

void OverlayWindow::show(AttentionType type)
{
    const TypeConfig cfg = configForType(type);
    m_accentColor = cfg.accent;

    m_messageLabel->setText(cfg.message);
    m_messageLabel->setStyleSheet(
        QStringLiteral("color: %1;").arg(cfg.accent.name()));

    // Select the screen the cursor is currently on, falling back to the primary.
    QScreen* screen = QGuiApplication::screenAt(QCursor::pos());
    if (!screen)
        screen = QGuiApplication::primaryScreen();

    if (screen) {
        // winId() forces native window creation so windowHandle() is non-null.
        winId();
        if (QWindow* wh = windowHandle())
            wh->setScreen(screen);
    }

    showFullScreen();
}

// ── Protected overrides ───────────────────────────────────────────────────────

void OverlayWindow::paintEvent(QPaintEvent* /*event*/)
{
    QPainter painter(this);
    painter.fillRect(rect(), QColor(0, 0, 0, 180));
}

void OverlayWindow::mousePressEvent(QMouseEvent* /*event*/)
{
    close();
}

// ── Private helpers ───────────────────────────────────────────────────────────

OverlayWindow::TypeConfig OverlayWindow::configForType(AttentionType type)
{
    switch (type) {
    case AttentionType::PomodoroBreak:
        return {QStringLiteral("Time for a short break"), QColor(80, 200, 120)};
    case AttentionType::PomodoroLongBreak:
        return {QStringLiteral("Time for a long break"),  QColor(0, 188, 168)};
    case AttentionType::WaterReminder:
        return {QStringLiteral("Drink some water"),       QColor(30, 160, 220)};
    case AttentionType::CountdownFinished:
        return {QStringLiteral("Timer finished"),         QColor(255, 180, 0)};
    }
    return {QStringLiteral(""), Qt::white}; // unreachable; silences -Wreturn-type
}
