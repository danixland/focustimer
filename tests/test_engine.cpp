// Standalone test harness for TimerEngine.
// Exercises all three modes and prints every signal to stdout.
// Run: ./test_engine   (no arguments needed)
// Total runtime: ~12 seconds.

#include <QCoreApplication>
#include <QTimer>

#include <iostream>

#include "TimerEngine.h"

// ── Helpers ───────────────────────────────────────────────────────────────────

static const char* phaseStr(PomodoroPhase p)
{
    switch (p) {
    case PomodoroPhase::Work:       return "Work";
    case PomodoroPhase::ShortBreak: return "ShortBreak";
    case PomodoroPhase::LongBreak:  return "LongBreak";
    }
    return "?";
}

static const char* attentionStr(AttentionType t)
{
    switch (t) {
    case AttentionType::PomodoroBreak:     return "PomodoroBreak";
    case AttentionType::PomodoroLongBreak: return "PomodoroLongBreak";
    case AttentionType::WaterReminder:     return "WaterReminder";
    case AttentionType::CountdownFinished: return "CountdownFinished";
    }
    return "?";
}

// ── Test driver ───────────────────────────────────────────────────────────────

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    TimerEngine engine;

    // Wire all signals to stdout.
    QObject::connect(&engine, &TimerEngine::tick, [](int s) {
        std::cout << "  tick(" << s << ")\n" << std::flush;
    });
    QObject::connect(&engine, &TimerEngine::phaseChanged, [](PomodoroPhase p) {
        std::cout << "  phaseChanged(" << phaseStr(p) << ")\n" << std::flush;
    });
    QObject::connect(&engine, &TimerEngine::timerFinished, []() {
        std::cout << "  timerFinished()\n" << std::flush;
    });
    QObject::connect(&engine, &TimerEngine::attentionRequired, [](AttentionType t) {
        std::cout << "  attentionRequired(" << attentionStr(t) << ")\n" << std::flush;
    });

    // ── TEST 1: Simple mode ───────────────────────────────────────────────────
    // Counts up; no timerFinished. Stop manually after ~2 ticks.
    std::cout << "\n=== TEST 1: Simple mode (2 ticks, then pause + reset) ===\n" << std::flush;
    engine.setMode(TimerMode::Simple);
    engine.start();

    QTimer::singleShot(2500, &app, [&]() {
        std::cout << "[pausing]\n" << std::flush;
        engine.pause();

        QTimer::singleShot(300, &app, [&]() {
            std::cout << "[resetting]\n" << std::flush;
            engine.reset();

            // ── TEST 2: Countdown mode ─────────────────────────────────────
            // 3-second countdown; fires timerFinished + attentionRequired at zero.
            std::cout << "\n=== TEST 2: Countdown mode (3 seconds) ===\n" << std::flush;
            engine.setMode(TimerMode::Countdown);
            engine.setCountdownDuration(3);
            engine.start();

            // Wait for countdown to finish (3 s) + small buffer before continuing.
            QTimer::singleShot(3800, &app, [&]() {

                // ── TEST 3: Pomodoro mode ──────────────────────────────────
                // Short durations so the full cycle runs quickly:
                //   work=2s, shortBreak=1s, longBreak=2s, cyclesBeforeLong=2
                // Expected sequence (times are relative to start()):
                //   t=1  tick(1)
                //   t=2  tick(0) → timerFinished, phaseChanged(ShortBreak),
                //                  attentionRequired(PomodoroBreak)
                //   t=3  tick(0) → timerFinished, phaseChanged(Work)
                //                  [+ WaterReminder from independent timer]
                //   t=4  tick(1)
                //   t=5  tick(0) → timerFinished, phaseChanged(LongBreak),
                //                  attentionRequired(PomodoroLongBreak)
                //   t=6  tick(1)  [+ WaterReminder]
                //   t=7  tick(0) → timerFinished, phaseChanged(Work)
                //   t=8  tick(1)
                std::cout << "\n=== TEST 3: Pomodoro mode "
                             "(work=2s, short=1s, long=2s, cycles=2, water=3s) ===\n"
                          << std::flush;

                engine.setMode(TimerMode::Pomodoro);
                engine.setPomodoroDurations(2, 1, 2, 2);
                engine.setWaterReminderInterval(3);
                engine.start();

                // Run long enough to see: work+short+work+long+work start = 7 s + buffer.
                QTimer::singleShot(8500, &app, [&]() {
                    engine.pause();
                    std::cout << "\n=== All tests complete ===\n" << std::flush;
                    app.quit();
                });
            });
        });
    });

    return app.exec();
}
