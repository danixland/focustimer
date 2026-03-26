#pragma once

// Ownership convention: QSystemTrayIcon uses Qt parent-child (parent = this).
// QMenu uses std::unique_ptr — QWidget parents must be QWidget*, not QObject*.

#include <QObject>
#include <memory>

class QMenu;
class QSystemTrayIcon;
class QPixmap;

class TrayIcon : public QObject {
    Q_OBJECT

public:
    explicit TrayIcon(QObject* parent = nullptr);
    ~TrayIcon() override; // defined in .cpp to allow forward-declared QMenu deletion

    // Switches the tray icon between idle (gray) and running (green) states.
    void setRunning(bool running);

signals:
    void showWindowRequested();

private:
    [[nodiscard]] static QPixmap makeIcon(bool running);

    QSystemTrayIcon*       m_tray{nullptr};
    std::unique_ptr<QMenu> m_menu;
};
