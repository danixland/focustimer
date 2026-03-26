#pragma once

// Ownership convention: QMediaPlayer and QAudioOutput use Qt parent-child
// ownership (parent = this).  One player+output pair per SoundEvent so that
// sounds can overlap without swap latency.

#include <QObject>
#include <array>

class QAudioOutput;
class QMediaPlayer;

enum class SoundEvent { TimerStart, TimerEnd, BreakReminder, WaterReminder };

class SoundManager : public QObject {
    Q_OBJECT

public:
    explicit SoundManager(QObject* parent = nullptr);
    ~SoundManager() override = default;

    void play(SoundEvent event);
    void setEnabled(bool enabled);

private:
    // Searches ASSETS_DIR (compile-time define) then the installed path relative
    // to the binary.  Returns the absolute path to the sounds directory, or an
    // empty string if none is found.
    [[nodiscard]] static QString resolveAssetsDir();

    static constexpr std::size_t kSoundCount = 4;

    std::array<QMediaPlayer*, kSoundCount> m_players{};
    std::array<QAudioOutput*, kSoundCount> m_outputs{};
    bool m_enabled{true};
};
