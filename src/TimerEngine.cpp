// Ownership convention: QTimer members use Qt parent-child ownership (parent = this).

#include "TimerEngine.h"

TimerEngine::TimerEngine(QObject* parent)
    : QObject(parent)
    , m_timer(new QTimer(this))
    , m_waterTimer(new QTimer(this))
{
    m_timer->setInterval(1000);
    m_timer->setSingleShot(false);
    connect(m_timer, &QTimer::timeout, this, &TimerEngine::onTick);

    m_waterTimer->setSingleShot(false);
    connect(m_waterTimer, &QTimer::timeout, this, &TimerEngine::onWaterTick);

    // Initialise m_remaining to match the default mode (Simple → 0).
    reset();
}

// ── Public slots ──────────────────────────────────────────────────────────────

void TimerEngine::start()
{
    if (m_running)
        return;
    m_running = true;
    m_timer->start();
    if (m_waterInterval > 0)
        m_waterTimer->start(m_waterInterval * 1000);
}

void TimerEngine::pause()
{
    if (!m_running)
        return;
    m_running = false;
    m_timer->stop();
    m_waterTimer->stop();
}

void TimerEngine::reset()
{
    m_running = false;
    m_timer->stop();
    m_waterTimer->stop();

    m_elapsed              = 0;
    m_completedWorkCycles  = 0;
    m_pomodoroPhase        = PomodoroPhase::Work;

    switch (m_mode) {
    case TimerMode::Simple:
        m_remaining = 0;
        break;
    case TimerMode::Countdown:
        m_remaining = m_countdownDuration;
        break;
    case TimerMode::Pomodoro:
        m_remaining = m_pomodoroWork;
        break;
    }
}

void TimerEngine::setMode(TimerMode mode)
{
    m_mode = mode;
    reset();
}

void TimerEngine::setCountdownDuration(int seconds)
{
    m_countdownDuration = seconds;
    // Update remaining immediately if the engine is idle in Countdown mode.
    if (m_mode == TimerMode::Countdown && !m_running)
        m_remaining = seconds;
}

void TimerEngine::setPomodoroDurations(int work, int shortBreak, int longBreak, int cyclesBeforeLong)
{
    m_pomodoroWork       = work;
    m_pomodoroShortBreak = shortBreak;
    m_pomodoroLongBreak  = longBreak;
    m_cyclesBeforeLong   = cyclesBeforeLong;
    // Re-apply defaults only when idle; don't disturb a running session.
    if (m_mode == TimerMode::Pomodoro && !m_running)
        reset();
}

void TimerEngine::setWaterReminderInterval(int seconds)
{
    m_waterInterval = seconds;
    if (m_running) {
        m_waterTimer->stop();
        if (seconds > 0)
            m_waterTimer->start(seconds * 1000);
    }
}

// ── Private slots ─────────────────────────────────────────────────────────────

void TimerEngine::onTick()
{
    switch (m_mode) {

    case TimerMode::Simple:
        ++m_elapsed;
        emit tick(m_elapsed);
        break;

    case TimerMode::Countdown:
        --m_remaining;
        emit tick(m_remaining);
        if (m_remaining <= 0) {
            m_running = false;
            m_timer->stop();
            m_waterTimer->stop();
            emit timerFinished();
            emit attentionRequired(AttentionType::CountdownFinished);
        }
        break;

    case TimerMode::Pomodoro:
        --m_remaining;
        emit tick(m_remaining);
        if (m_remaining <= 0)
            advancePomodoroPhase();
        break;
    }
}

void TimerEngine::onWaterTick()
{
    emit attentionRequired(AttentionType::WaterReminder);
}

// ── Private helpers ───────────────────────────────────────────────────────────

void TimerEngine::advancePomodoroPhase()
{
    // Signal that the just-finished phase has ended.
    emit timerFinished();

    if (m_pomodoroPhase == PomodoroPhase::Work) {
        ++m_completedWorkCycles;

        if (m_completedWorkCycles >= m_cyclesBeforeLong) {
            m_completedWorkCycles = 0;
            m_pomodoroPhase       = PomodoroPhase::LongBreak;
            m_remaining           = m_pomodoroLongBreak;
            emit phaseChanged(m_pomodoroPhase);
            emit attentionRequired(AttentionType::PomodoroLongBreak);
        } else {
            m_pomodoroPhase = PomodoroPhase::ShortBreak;
            m_remaining     = m_pomodoroShortBreak;
            emit phaseChanged(m_pomodoroPhase);
            emit attentionRequired(AttentionType::PomodoroBreak);
        }
    } else {
        // A break ended — return to work. No attentionRequired here;
        // the user already dismissed the break overlay.
        m_pomodoroPhase = PomodoroPhase::Work;
        m_remaining     = m_pomodoroWork;
        emit phaseChanged(m_pomodoroPhase);
    }
}
