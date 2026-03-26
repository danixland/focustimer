// Ownership convention: QMediaPlayer and QAudioOutput use Qt parent-child
// ownership (parent = this).

#include "SoundManager.h"

#include <QAudioOutput>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QMediaPlayer>
#include <QUrl>

// ── Construction ──────────────────────────────────────────────────────────────

SoundManager::SoundManager(QObject* parent)
    : QObject(parent)
{
    // File names must match the SoundEvent enum order:
    // TimerStart(0), TimerEnd(1), BreakReminder(2), WaterReminder(3).
    static constexpr std::array<const char*, kSoundCount> kFileNames{
        "timer_start.ogg",
        "timer_end.ogg",
        "break_reminder.ogg",
        "water_reminder.ogg"
    };

    const QString assetsDir = resolveAssetsDir();
    if (assetsDir.isEmpty())
        qWarning() << "SoundManager: sound assets directory not found;"
                      " all sounds will be silent";

    for (std::size_t i = 0; i < kSoundCount; ++i) {
        auto* output = new QAudioOutput(this);
        auto* player = new QMediaPlayer(this);
        player->setAudioOutput(output);
        m_outputs[i] = output;
        m_players[i] = player;

        // Log any playback errors that arise at runtime.
        connect(player, &QMediaPlayer::errorOccurred,
                this, [fname = QString::fromLatin1(kFileNames[i])]
                      (QMediaPlayer::Error /*err*/, const QString& msg) {
                    qWarning() << "SoundManager: playback error for" << fname
                               << ":" << msg;
                });

        if (assetsDir.isEmpty())
            continue;

        const QString path = assetsDir + QLatin1Char('/') + QLatin1StringView(kFileNames[i]);
        if (QFile::exists(path)) {
            player->setSource(QUrl::fromLocalFile(path));
        } else {
            qWarning() << "SoundManager: sound file not found:" << path;
        }
    }
}

// ── Public interface ──────────────────────────────────────────────────────────

void SoundManager::play(SoundEvent event)
{
    if (!m_enabled)
        return;
    // play() restarts from the beginning if the sound has already finished;
    // it is a no-op on a player with no source.
    m_players[static_cast<std::size_t>(event)]->play();
}

void SoundManager::setEnabled(bool enabled)
{
    m_enabled = enabled;
}

// ── Private helpers ───────────────────────────────────────────────────────────

QString SoundManager::resolveAssetsDir()
{
    // 1. Build-tree path supplied at compile time by CMake.
#ifdef ASSETS_DIR
    {
        const QDir d(QStringLiteral(ASSETS_DIR) + QStringLiteral("/sounds"));
        if (d.exists())
            return d.absolutePath();
    }
#endif

    // 2. Installed layout: binary at $PREFIX/bin → sounds at $PREFIX/share/focustimer/sounds.
    {
        const QDir d(QCoreApplication::applicationDirPath()
                     + QStringLiteral("/../share/focustimer/sounds"));
        if (d.exists())
            return QDir::cleanPath(d.absolutePath());
    }

    return QString{};
}
