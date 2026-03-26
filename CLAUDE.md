# CLAUDE.md — focustimer

## Project Overview

`focustimer` is a native Linux desktop timer application built with C++23 and Qt6, targeting Wayland compositors. It supports three timer modes (simple, countdown, pomodoro), desktop notifications via D-Bus, sound playback via Qt Multimedia, a system tray icon, and a full-screen attention overlay that demands user dismissal.

---

## Toolchain & Build System

- **Language**: C++23
- **Build system**: CMake + Ninja
- **Compiler**: Clang (preferred) or GCC
- **Qt version**: Qt 6 (minimum 6.4)

### Required Qt modules

| Module | Purpose |
|---|---|
| `Qt6::Widgets` | Main window, overlay, all UI |
| `Qt6::Multimedia` | Sound playback |
| `Qt6::DBus` | Desktop notifications |

No Qt Quick or QML. Pure Widgets only.

### CMake conventions

- Use `target_compile_features(... cxx_std_23)`
- Enable warnings: `-Wall -Wextra -Wpedantic`
- Separate `Debug` and `Release` build configs
- Install target should place binary in `~/.local/bin/` and a `.desktop` file in `~/.local/share/applications/`

---

## Repository Layout

```
focustimer/
├── CLAUDE.md
├── CMakeLists.txt
├── src/
│   ├── main.cpp
│   ├── MainWindow.h / MainWindow.cpp
│   ├── TimerEngine.h / TimerEngine.cpp
│   ├── OverlayWindow.h / OverlayWindow.cpp
│   ├── NotificationManager.h / NotificationManager.cpp
│   ├── SoundManager.h / SoundManager.cpp
│   └── TrayIcon.h / TrayIcon.cpp
└── assets/
    └── sounds/
        ├── timer_start.ogg
        ├── timer_end.ogg
        ├── break_reminder.ogg
        └── water_reminder.ogg
```

One class per file pair. No header-only classes except for simple POD structs or enums, which live in a `Types.h` file in `src/`.

---

## Architecture

### Types.h

Define shared enums and structs here:

```cpp
enum class TimerMode { Simple, Countdown, Pomodoro };

enum class PomodoroPhase { Work, ShortBreak, LongBreak };

enum class AttentionType {
    PomodoroBreak,
    PomodoroLongBreak,
    WaterReminder,
    CountdownFinished
};
```

---

### TimerEngine

Core logic class. No UI dependencies. Uses a `QTimer` internally (1-second interval).

**Responsibilities**:
- Track elapsed/remaining time
- Manage pomodoro cycle state (work → short break → work → ... → long break)
- Emit signals for all meaningful state changes
- Accept configurable durations for all phases

**Signals**:
```cpp
void tick(int seconds);                    // every second; elapsed if Simple, remaining if Countdown/Pomodoro
void phaseChanged(PomodoroPhase phase);    // pomodoro only
void timerFinished();                      // countdown or pomodoro phase end; never fired in Simple mode
void attentionRequired(AttentionType type);
```

**Public slots**:
```cpp
void start();
void pause();
void reset();
void setMode(TimerMode mode);
void setCountdownDuration(int seconds);
void setPomodoroDurations(int work, int shortBreak, int longBreak, int cyclesBeforeLong);
void setWaterReminderInterval(int seconds); // 0 = disabled
```

**Notes**:
- Water reminder is an independent internal timer within the engine, separate from the active timer mode
- `timerFinished()` and `attentionRequired()` may fire together for pomodoro phase ends — connect both in the UI layer
- **Simple mode**: stopwatch — counts up from 0, no end event, no `timerFinished()` signal. User stops it manually. `tick()` emits elapsed seconds.
- **Countdown mode**: counts down from a user-set duration. At zero: fires `timerFinished()`, plays `TimerEnd` sound, sends a notification, and shows the `CountdownFinished` overlay. `tick()` emits remaining seconds.
- **Pomodoro mode**: manages work/break cycles internally. `tick()` emits remaining seconds for the current phase.

---

### MainWindow

Top-level `QMainWindow`. Owns instances of all other components.

**Layout**:
- Mode selector at top (Simple / Countdown / Pomodoro) — use `QTabWidget` or `QButtonGroup` with `QStackedWidget`
- Per-mode configuration panel (stacked, switches with mode):
  - Simple: no config, just Start/Pause/Reset controls
  - Countdown: duration input (`QTimeEdit` or two `QSpinBox` for mm:ss)
  - Pomodoro: spinboxes for work, short break, long break durations; cycle count
- Large time display in center — custom `QLabel` with large monospace font, or a custom-painted `QWidget`
- Control buttons: Start, Pause, Reset — standard `QPushButton`
- Settings area (collapsible or in a separate dialog): water reminder interval toggle + interval input, sound enable/disable toggle

**Responsibilities**:
- Instantiate and wire: `TimerEngine`, `NotificationManager`, `SoundManager`, `TrayIcon`, `OverlayWindow`
- Connect `TimerEngine` signals to appropriate handlers
- On `attentionRequired`: call `SoundManager::playAttention(type)`, then show `OverlayWindow` with appropriate message
- On `timerFinished`: call `SoundManager::play(SoundEvent::TimerEnd)`, send notification
- On start: send notification via `NotificationManager`

**Wayland note**: Do not attempt to set `Qt::WindowStaysOnTopHint` on the main window.

---

### OverlayWindow

Fullscreen attention overlay. Must be dismissible by clicking anywhere.

**Behavior**:
- Appears on the screen where the cursor is at call time: use `QGuiApplication::screenAt(QCursor::pos())` → `QScreen*` → `setScreen()` + `showFullScreen()`
- Semi-transparent dark background via `setAttribute(Qt::WA_TranslucentBackground)` and painting a semi-opaque fill in `paintEvent`
- Large centered `QLabel` with the message text (font size ≥ 48pt, bold)
- Optional subtitle label with smaller text (e.g. "Click anywhere to dismiss")
- Override `mousePressEvent` → `close()`
- Window flags: `Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool`

**Public interface**:
```cpp
void show(AttentionType type);
```

Internally maps `AttentionType` to message text and accent color:

| AttentionType | Message | Accent |
|---|---|---|
| `PomodoroBreak` | "Time for a short break" | Soft green |
| `PomodoroLongBreak` | "Time for a long break" | Teal |
| `WaterReminder` | "Drink some water" | Sky blue |
| `CountdownFinished` | "Timer finished" | Amber |

---

### NotificationManager

Sends desktop notifications via D-Bus. No `libnotify` dependency.

**Implementation**: Use `QDBusInterface` with service `org.freedesktop.Notifications`, path `/org/freedesktop/Notifications`, interface `org.freedesktop.Notifications`, method `Notify`.

**Public interface**:
```cpp
void notify(const QString& summary, const QString& body, int timeoutMs = 4000);
```

**When to call** (from MainWindow):
- Timer started: summary = timer type + duration
- Countdown finished: summary = "Timer finished"
- Pomodoro phase changed: summary = new phase name

Do not send a notification when the overlay is shown — the overlay is the notification for those events.

---

### SoundManager

Thin wrapper around `QMediaPlayer` + `QAudioOutput`.

**Sound events**:
```cpp
enum class SoundEvent { TimerStart, TimerEnd, BreakReminder, WaterReminder };
```

**Public interface**:
```cpp
void play(SoundEvent event);
void setEnabled(bool enabled);
```

- Map each `SoundEvent` to a file in `assets/sounds/`
- Use `QUrl::fromLocalFile(...)` with path resolved relative to the application binary or installed assets path
- Keep one `QMediaPlayer` instance per sound (or reuse one and swap source — choose whichever avoids audible delay)
- If sounds are not found, log a warning and continue silently — never crash

**For AttentionType mapping**, MainWindow handles the mapping from `AttentionType` → `SoundEvent` before calling `SoundManager::play()`.

---

### TrayIcon

Wraps `QSystemTrayIcon`.

**Behavior**:
- Icon only, no live countdown text
- Context menu: Show Window, Separator, Quit
- Single click on icon: show/raise main window
- Icon should reflect timer state (idle vs running) — use two different icon assets or programmatically tint

**Notes**:
- `QSystemTrayIcon::isSystemTrayAvailable()` should be checked at startup; if unavailable, log and skip — do not abort
- StatusNotifierItem compatibility (KDE, GNOME with AppIndicator extension, etc.) is handled transparently by Qt — no extra code needed

---

## Coding Standards

- **No raw pointers** for owned objects — use `std::unique_ptr` or Qt parent-child ownership consistently. Pick one convention per subsystem and document it in a comment at the top of the file.
- **No implicit conversions** — use explicit constructors and casts
- **Signal/slot connections**: prefer the function pointer syntax (`&Class::signal`) over string-based `SIGNAL()`/`SLOT()` macros everywhere
- **Error handling**: Qt operations that can fail (D-Bus calls, media playback) must check return values and log via `qWarning()` — no silent failures, no exceptions
- **No global state** — all state lives in class members
- Header files: use `#pragma once`
- Keep `.cpp` files focused — if a method exceeds ~40 lines, consider extracting a private helper

---

## Wayland Compatibility Rules

1. Never use `XCB` or `X11` APIs directly
2. Do not rely on `Qt::WindowStaysOnTopHint` for the main window — only use it on `OverlayWindow` where it is acceptable to be compositor-dependent
3. Do not use `QX11Info` or any `QX11*` class
4. Screen geometry: always use `QScreen` API, never hardcode resolution
5. Cursor position for overlay screen selection: `QCursor::pos()` works on Wayland in Qt6 when the window has pointer focus — acceptable for this use case
6. Do not use `QDesktopWidget` (removed in Qt6) — use `QGuiApplication::screens()` and `QGuiApplication::primaryScreen()`

---

## Assets

Sound files must be:
- Format: OGG/Vorbis or WAV
- Duration: under 2 seconds
- Stored in `assets/sounds/` in the repository
- Installed to `$PREFIX/share/focustimer/sounds/` — the app must resolve this path correctly in both build-tree runs and installed runs (use `QStandardPaths` or a compile-time `ASSETS_DIR` define set in CMake)

---

## Out of Scope

The following are explicitly not part of this project:

- Persistence / saving timer state to disk
- Autostart on login
- Configuration file (settings are in-session only via the UI)
- Live countdown in tray icon
- Custom themes or user-supplied sounds (hardcoded set only)
- Any Wayland layer-shell protocol usage
- Windows or macOS support
