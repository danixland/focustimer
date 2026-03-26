#pragma once

// Ownership convention: QTimer members use Qt parent-child ownership (parent = this).

#include <QObject>
#include <QTimer>

#include "Types.h"

class TimerEngine : public QObject {
    Q_OBJECT

public:
    explicit TimerEngine(QObject* parent = nullptr);
    ~TimerEngine() override = default;

signals:
    // Emitted every second.
    // Simple mode  → elapsed seconds (counts up from 0).
    // Countdown / Pomodoro → remaining seconds in the current phase.
    void tick(int seconds);

    // Pomodoro only: emitted when a new phase begins.
    void phaseChanged(PomodoroPhase phase);

    // Emitted when a Countdown reaches zero or a Pomodoro phase ends.
    // Never emitted in Simple mode.
    void timerFinished();

    // Emitted when the user's attention is required (overlay + sound).
    void attentionRequired(AttentionType type);

public slots:
    void start();
    void pause();
    void reset();
    void setMode(TimerMode mode);
    void setCountdownDuration(int seconds);
    void setPomodoroDurations(int work, int shortBreak, int longBreak, int cyclesBeforeLong);
    // Pass 0 to disable the water reminder.
    void setWaterReminderInterval(int seconds);

private slots:
    void onTick();
    void onWaterTick();

private:
    void advancePomodoroPhase();

    QTimer* m_timer;
    QTimer* m_waterTimer;

    TimerMode      m_mode            = TimerMode::Simple;
    PomodoroPhase  m_pomodoroPhase   = PomodoroPhase::Work;

    int  m_elapsed              = 0;
    int  m_remaining            = 0;
    int  m_countdownDuration    = 300;       // 5 min default
    int  m_pomodoroWork         = 25 * 60;   // 25 min
    int  m_pomodoroShortBreak   =  5 * 60;   //  5 min
    int  m_pomodoroLongBreak    = 15 * 60;   // 15 min
    int  m_cyclesBeforeLong     = 4;
    int  m_completedWorkCycles  = 0;
    int  m_waterInterval        = 0;         // 0 = disabled
    bool m_running              = false;
};
