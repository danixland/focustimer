// Ownership convention: all child widgets use Qt parent-child ownership.

#include "MainWindow.h"
#include "NotificationManager.h"
#include "OverlayWindow.h"
#include "SoundManager.h"
#include "TimerEngine.h"
#include "TrayIcon.h"

#include <QCheckBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QWidget>

// ── File-scope helpers ────────────────────────────────────────────────────────

namespace {

// Maps AttentionType to the SoundEvent that should accompany it.
// attentionRequired is the sole source of sounds (timerFinished carries no sound).
SoundEvent soundForAttention(AttentionType type)
{
    switch (type) {
    case AttentionType::PomodoroBreak:     return SoundEvent::BreakReminder;
    case AttentionType::PomodoroLongBreak: return SoundEvent::BreakReminder;
    case AttentionType::WaterReminder:     return SoundEvent::WaterReminder;
    case AttentionType::CountdownFinished: return SoundEvent::TimerEnd;
    }
    return SoundEvent::TimerEnd; // unreachable; silences -Wreturn-type
}

// Notification summary for a Pomodoro phase transition.
QString phaseNotificationSummary(PomodoroPhase phase)
{
    switch (phase) {
    case PomodoroPhase::Work:       return QStringLiteral("Pomodoro: Work");
    case PomodoroPhase::ShortBreak: return QStringLiteral("Pomodoro: Short Break");
    case PomodoroPhase::LongBreak:  return QStringLiteral("Pomodoro: Long Break");
    }
    return QStringLiteral("Pomodoro");
}

} // namespace

// ── Constructor ───────────────────────────────────────────────────────────────

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_engine(new TimerEngine(this))
    , m_notifications(new NotificationManager(this))
    , m_sounds(new SoundManager(this))
    , m_overlay(new OverlayWindow(this))
    , m_tray(new TrayIcon(this))
{
    auto* central = new QWidget(this);
    setCentralWidget(central);

    buildModeSelector();
    buildTimeDisplay();
    buildControls();
    buildSettings();

    auto* mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(8);
    mainLayout->addWidget(m_modeTab);
    mainLayout->addWidget(m_phaseLabel);
    mainLayout->addWidget(m_timeDisplay, /*stretch=*/1);
    mainLayout->addWidget(m_controlRow);
    mainLayout->addWidget(m_settingsRow);

    // Engine countdown default (300 s) differs from the spinbox default (25 min).
    // Push the spinbox value into the engine so they are in sync from the start.
    m_engine->setCountdownDuration(m_cdMinutes->value() * 60 + m_cdSeconds->value());
    // Pomodoro engine defaults (25/5/15 min, 4 cycles) already match spinbox defaults.

    m_phaseLabel->setVisible(false);
    updateButtonStates(false);
    updateDisplayForCurrentMode();

    // Connect signals only after all widgets exist and initial state is set.
    setupConnections();

    setWindowTitle("Focus Timer");
    setMinimumSize(420, 360);
}

// ── Build helpers ─────────────────────────────────────────────────────────────

void MainWindow::buildModeSelector()
{
    QWidget* cw = centralWidget();
    m_modeTab = new QTabWidget(cw);

    // ── Simple tab — no configuration ────────────────────────────────────────
    auto* simplePanel  = new QWidget(m_modeTab);
    auto* simpleLayout = new QVBoxLayout(simplePanel);
    simpleLayout->addWidget(new QLabel("Stopwatch — counts up from zero. No end event.", simplePanel));
    simpleLayout->addStretch();
    m_modeTab->addTab(simplePanel, "Simple");

    // ── Countdown tab ─────────────────────────────────────────────────────────
    auto* cdPanel  = new QWidget(m_modeTab);
    auto* cdLayout = new QHBoxLayout(cdPanel);
    m_cdMinutes = new QSpinBox(cdPanel);
    m_cdMinutes->setRange(0, 99);
    m_cdMinutes->setValue(25);
    m_cdMinutes->setSuffix(" min");
    m_cdSeconds = new QSpinBox(cdPanel);
    m_cdSeconds->setRange(0, 59);
    m_cdSeconds->setValue(0);
    m_cdSeconds->setSuffix(" sec");
    cdLayout->addWidget(new QLabel("Duration:", cdPanel));
    cdLayout->addWidget(m_cdMinutes);
    cdLayout->addWidget(new QLabel(":", cdPanel));
    cdLayout->addWidget(m_cdSeconds);
    cdLayout->addStretch();
    m_modeTab->addTab(cdPanel, "Countdown");

    // ── Pomodoro tab ──────────────────────────────────────────────────────────
    auto* pomPanel  = new QWidget(m_modeTab);
    auto* pomLayout = new QFormLayout(pomPanel);
    m_pomWork = new QSpinBox(pomPanel);
    m_pomWork->setRange(1, 99);
    m_pomWork->setValue(25);
    m_pomWork->setSuffix(" min");
    m_pomShortBreak = new QSpinBox(pomPanel);
    m_pomShortBreak->setRange(1, 30);
    m_pomShortBreak->setValue(5);
    m_pomShortBreak->setSuffix(" min");
    m_pomLongBreak = new QSpinBox(pomPanel);
    m_pomLongBreak->setRange(1, 60);
    m_pomLongBreak->setValue(15);
    m_pomLongBreak->setSuffix(" min");
    m_pomCycles = new QSpinBox(pomPanel);
    m_pomCycles->setRange(1, 10);
    m_pomCycles->setValue(4);
    pomLayout->addRow("Work:", m_pomWork);
    pomLayout->addRow("Short break:", m_pomShortBreak);
    pomLayout->addRow("Long break:", m_pomLongBreak);
    pomLayout->addRow("Cycles per round:", m_pomCycles);
    m_modeTab->addTab(pomPanel, "Pomodoro");
}

void MainWindow::buildTimeDisplay()
{
    QWidget* cw = centralWidget();

    m_phaseLabel = new QLabel("Work", cw);
    m_phaseLabel->setAlignment(Qt::AlignCenter);
    QFont phaseFont;
    phaseFont.setPointSize(14);
    m_phaseLabel->setFont(phaseFont);

    m_timeDisplay = new QLabel(cw);
    m_timeDisplay->setAlignment(Qt::AlignCenter);
    QFont displayFont;
    displayFont.setFamily("Monospace");
    displayFont.setStyleHint(QFont::TypeWriter);
    displayFont.setPointSize(64);
    displayFont.setBold(true);
    m_timeDisplay->setFont(displayFont);
}

void MainWindow::buildControls()
{
    QWidget* cw = centralWidget();
    m_controlRow = new QWidget(cw);
    auto* btnLayout = new QHBoxLayout(m_controlRow);
    btnLayout->setContentsMargins(0, 4, 0, 4);

    m_startBtn = new QPushButton("Start", m_controlRow);
    m_pauseBtn = new QPushButton("Pause", m_controlRow);
    m_resetBtn = new QPushButton("Reset", m_controlRow);

    btnLayout->addStretch();
    btnLayout->addWidget(m_startBtn);
    btnLayout->addWidget(m_pauseBtn);
    btnLayout->addWidget(m_resetBtn);
    btnLayout->addStretch();
}

void MainWindow::buildSettings()
{
    QWidget* cw = centralWidget();
    m_settingsRow = new QWidget(cw);
    auto* layout = new QHBoxLayout(m_settingsRow);
    layout->setContentsMargins(0, 0, 0, 0);

    m_soundEnabled = new QCheckBox(QStringLiteral("Enable sounds"), m_settingsRow);
    m_soundEnabled->setChecked(true); // matches SoundManager default (m_enabled = true)

    m_waterEnabled = new QCheckBox(QStringLiteral("Water reminder every"), m_settingsRow);
    m_waterMinutes = new QSpinBox(m_settingsRow);
    m_waterMinutes->setRange(1, 120);
    m_waterMinutes->setValue(20);
    m_waterMinutes->setSuffix(QStringLiteral(" min"));
    m_waterMinutes->setEnabled(false); // disabled until checkbox is checked

    layout->addWidget(m_soundEnabled);
    layout->addSpacing(16);
    layout->addWidget(m_waterEnabled);
    layout->addWidget(m_waterMinutes);
    layout->addStretch();
}

void MainWindow::setupConnections()
{
    // Mode selector → engine + UI
    connect(m_modeTab, &QTabWidget::currentChanged,
            this, &MainWindow::onModeTabChanged);

    // Engine → UI
    connect(m_engine, &TimerEngine::tick,
            this, &MainWindow::onTick);
    connect(m_engine, &TimerEngine::timerFinished,
            this, &MainWindow::onTimerFinished);
    connect(m_engine, &TimerEngine::phaseChanged,
            this, &MainWindow::onPhaseChanged);
    connect(m_engine, &TimerEngine::attentionRequired,
            this, &MainWindow::onAttentionRequired);

    // Buttons → engine + UI
    connect(m_startBtn, &QPushButton::clicked, this, &MainWindow::onStartClicked);
    connect(m_pauseBtn, &QPushButton::clicked, this, &MainWindow::onPauseClicked);
    connect(m_resetBtn, &QPushButton::clicked, this, &MainWindow::onResetClicked);

    // Config inputs → engine (Qt6: QSpinBox::valueChanged(int) is unambiguous)
    connect(m_cdMinutes,     &QSpinBox::valueChanged, this, &MainWindow::onCountdownInputChanged);
    connect(m_cdSeconds,     &QSpinBox::valueChanged, this, &MainWindow::onCountdownInputChanged);
    connect(m_pomWork,       &QSpinBox::valueChanged, this, &MainWindow::onPomodoroInputChanged);
    connect(m_pomShortBreak, &QSpinBox::valueChanged, this, &MainWindow::onPomodoroInputChanged);
    connect(m_pomLongBreak,  &QSpinBox::valueChanged, this, &MainWindow::onPomodoroInputChanged);
    connect(m_pomCycles,     &QSpinBox::valueChanged, this, &MainWindow::onPomodoroInputChanged);

    // Settings → engine + sound manager
    connect(m_soundEnabled, &QCheckBox::toggled,    this, &MainWindow::onSoundToggled);
    connect(m_waterEnabled, &QCheckBox::toggled,    this, &MainWindow::onWaterSettingChanged);
    connect(m_waterMinutes, &QSpinBox::valueChanged, this, &MainWindow::onWaterSettingChanged);

    // Tray icon → window
    connect(m_tray, &TrayIcon::showWindowRequested, this, [this]() {
        show();
        raise();
        activateWindow();
    });
}

// ── Private slots ─────────────────────────────────────────────────────────────

void MainWindow::onModeTabChanged(int /*index*/)
{
    // setMode() calls reset() internally, which stops the engine.
    const TimerMode newMode = currentMode();
    m_engine->setMode(newMode);
    m_running = false;
    updateButtonStates(false);

    const bool isPom = (newMode == TimerMode::Pomodoro);
    m_phaseLabel->setVisible(isPom);
    if (isPom)
        m_phaseLabel->setText("Work");

    updateDisplayForCurrentMode();
}

void MainWindow::onTick(int seconds)
{
    m_timeDisplay->setText(formatTime(seconds));
}

void MainWindow::onTimerFinished()
{
    // Countdown: engine stopped itself — update UI and send notification.
    // No sound here; attentionRequired(CountdownFinished) owns the sound.
    //
    // Pomodoro: timerFinished fires on every phase boundary but the engine keeps
    // running.  Button state stays "running".  phaseChanged sends the notification;
    // attentionRequired handles the sound.
    if (currentMode() == TimerMode::Countdown) {
        m_running = false;
        updateButtonStates(false);
        m_notifications->notify(QStringLiteral("Timer finished"), QString{});
    }
}

void MainWindow::onPhaseChanged(PomodoroPhase phase)
{
    // Immediately show the new phase's full duration so the display doesn't read
    // zero for up to one second while waiting for the next tick().
    switch (phase) {
    case PomodoroPhase::Work:
        m_phaseLabel->setText(QStringLiteral("Work"));
        m_timeDisplay->setText(formatTime(m_pomWork->value() * 60));
        break;
    case PomodoroPhase::ShortBreak:
        m_phaseLabel->setText(QStringLiteral("Short Break"));
        m_timeDisplay->setText(formatTime(m_pomShortBreak->value() * 60));
        break;
    case PomodoroPhase::LongBreak:
        m_phaseLabel->setText(QStringLiteral("Long Break"));
        m_timeDisplay->setText(formatTime(m_pomLongBreak->value() * 60));
        break;
    }
    m_notifications->notify(phaseNotificationSummary(phase), QString{});
}

void MainWindow::onStartClicked()
{
    m_sounds->play(SoundEvent::TimerStart);

    // Build a human-readable start notification that includes the duration.
    QString summary;
    switch (currentMode()) {
    case TimerMode::Simple:
        summary = QStringLiteral("Focus Timer started");
        break;
    case TimerMode::Countdown: {
        const int totalSecs = m_cdMinutes->value() * 60 + m_cdSeconds->value();
        summary = QStringLiteral("Countdown: ") + formatTime(totalSecs);
        break;
    }
    case TimerMode::Pomodoro:
        summary = QStringLiteral("Pomodoro started (")
                  + QString::number(m_pomWork->value())
                  + QStringLiteral(" min work)");
        break;
    }
    m_notifications->notify(summary, QString{});

    m_engine->start();
    m_running = true;
    updateButtonStates(true);
}

void MainWindow::onAttentionRequired(AttentionType type)
{
    m_sounds->play(soundForAttention(type));
    m_overlay->show(type);
}

void MainWindow::onPauseClicked()
{
    m_engine->pause();
    m_running = false;
    updateButtonStates(false);
}

void MainWindow::onResetClicked()
{
    m_engine->reset();
    m_running = false;
    updateButtonStates(false);
    if (currentMode() == TimerMode::Pomodoro)
        m_phaseLabel->setText("Work");
    updateDisplayForCurrentMode();
}

void MainWindow::onCountdownInputChanged()
{
    m_engine->setCountdownDuration(m_cdMinutes->value() * 60 + m_cdSeconds->value());
    if (!m_running)
        updateDisplayForCurrentMode();
}

void MainWindow::onPomodoroInputChanged()
{
    m_engine->setPomodoroDurations(
        m_pomWork->value()       * 60,
        m_pomShortBreak->value() * 60,
        m_pomLongBreak->value()  * 60,
        m_pomCycles->value()
    );
    if (!m_running)
        updateDisplayForCurrentMode();
}

void MainWindow::onSoundToggled(bool checked)
{
    m_sounds->setEnabled(checked);
}

void MainWindow::onWaterSettingChanged()
{
    const bool enabled = m_waterEnabled->isChecked();
    m_waterMinutes->setEnabled(enabled);
    m_engine->setWaterReminderInterval(enabled ? m_waterMinutes->value() * 60 : 0);
}

// ── Private helpers ───────────────────────────────────────────────────────────

void MainWindow::updateButtonStates(bool running)
{
    m_startBtn->setEnabled(!running);
    m_pauseBtn->setEnabled(running);
    // Reset is always enabled.
    m_tray->setRunning(running);
}

void MainWindow::updateDisplayForCurrentMode()
{
    switch (currentMode()) {
    case TimerMode::Simple:
        m_timeDisplay->setText(formatTime(0));
        break;
    case TimerMode::Countdown:
        m_timeDisplay->setText(formatTime(m_cdMinutes->value() * 60 + m_cdSeconds->value()));
        break;
    case TimerMode::Pomodoro:
        m_timeDisplay->setText(formatTime(m_pomWork->value() * 60));
        break;
    }
}

TimerMode MainWindow::currentMode() const
{
    switch (m_modeTab->currentIndex()) {
    case 1:  return TimerMode::Countdown;
    case 2:  return TimerMode::Pomodoro;
    default: return TimerMode::Simple;
    }
}

QString MainWindow::formatTime(int totalSeconds)
{
    const int h = totalSeconds / 3600;
    const int m = (totalSeconds % 3600) / 60;
    const int s = totalSeconds % 60;
    if (h > 0)
        return QString::asprintf("%d:%02d:%02d", h, m, s);
    return QString::asprintf("%02d:%02d", m, s);
}
