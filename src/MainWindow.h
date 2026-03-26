#pragma once

// Ownership convention: all child widgets use Qt parent-child ownership.

#include <QMainWindow>

#include "Types.h"

class NotificationManager;
class OverlayWindow;
class QCheckBox;
class QLabel;
class TrayIcon;
class QPushButton;
class QSpinBox;
class QTabWidget;
class QWidget;
class SoundManager;
class TimerEngine;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override = default;

private slots:
    void onModeTabChanged(int index);
    void onTick(int seconds);
    void onTimerFinished();
    void onPhaseChanged(PomodoroPhase phase);
    void onStartClicked();
    void onPauseClicked();
    void onResetClicked();
    void onAttentionRequired(AttentionType type);
    void onCountdownInputChanged();
    void onPomodoroInputChanged();
    void onSoundToggled(bool checked);
    void onWaterSettingChanged();

private:
    // Widget factory helpers — each populates the relevant member pointers.
    void buildModeSelector();
    void buildTimeDisplay();
    void buildControls();
    void buildSettings();
    void setupConnections();

    void updateButtonStates(bool running);
    void updateDisplayForCurrentMode();

    [[nodiscard]] TimerMode currentMode() const;
    [[nodiscard]] static QString formatTime(int totalSeconds);

    // ── Core ─────────────────────────────────────────────────────────────────
    TimerEngine*         m_engine;
    NotificationManager* m_notifications;
    SoundManager*        m_sounds;
    OverlayWindow*       m_overlay;
    TrayIcon*            m_tray;

    // ── Mode selector / config ────────────────────────────────────────────────
    QTabWidget* m_modeTab;

    // Countdown config
    QSpinBox* m_cdMinutes;   // 0–99
    QSpinBox* m_cdSeconds;   // 0–59

    // Pomodoro config
    QSpinBox* m_pomWork;        // 1–99 min
    QSpinBox* m_pomShortBreak;  // 1–30 min
    QSpinBox* m_pomLongBreak;   // 1–60 min
    QSpinBox* m_pomCycles;      // 1–10

    // ── Time display ─────────────────────────────────────────────────────────
    QLabel* m_phaseLabel;    // pomodoro phase name; hidden in other modes
    QLabel* m_timeDisplay;   // large monospace clock

    // ── Controls ─────────────────────────────────────────────────────────────
    QWidget*     m_controlRow;
    QPushButton* m_startBtn;
    QPushButton* m_pauseBtn;
    QPushButton* m_resetBtn;

    // ── Settings ─────────────────────────────────────────────────────────────
    QWidget*   m_settingsRow;
    QCheckBox* m_soundEnabled;   // → SoundManager::setEnabled
    QCheckBox* m_waterEnabled;   // enable/disable water reminder
    QSpinBox*  m_waterMinutes;   // interval in minutes → TimerEngine::setWaterReminderInterval

    bool m_running{false};
};
