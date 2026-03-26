#pragma once

enum class TimerMode { Simple, Countdown, Pomodoro };

enum class PomodoroPhase { Work, ShortBreak, LongBreak };

enum class AttentionType {
    PomodoroBreak,
    PomodoroLongBreak,
    WaterReminder,
    CountdownFinished
};
