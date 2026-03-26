#pragma once

// Ownership convention: Qt parent-child (parent = MainWindow).

#include <QColor>
#include <QWidget>

#include "Types.h"

class QLabel;

class OverlayWindow : public QWidget {
    Q_OBJECT

public:
    explicit OverlayWindow(QWidget* parent = nullptr);
    ~OverlayWindow() override = default;

    // Configures message/accent for type, selects the screen the cursor is on,
    // then shows this window fullscreen.
    void show(AttentionType type);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    struct TypeConfig {
        QString message;
        QColor  accent;
    };
    [[nodiscard]] static TypeConfig configForType(AttentionType type);

    QLabel* m_messageLabel;
    QLabel* m_subtitleLabel;
    QColor  m_accentColor{Qt::white};
};
