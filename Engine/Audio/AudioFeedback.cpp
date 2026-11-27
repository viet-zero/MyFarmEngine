#include "AudioFeedback.h"
#include "Resources/AssetPath.h"
#include <filesystem>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <mmsystem.h>
#endif

namespace MyEngine
{
    void PlayPortalSound(bool opening)
    {
#ifdef _WIN32
        const auto file = AssetRoot() / "Audio" / (opening ? "portal_open.wav" : "portal_close.wav");
        // SND_ASYNC keeps audio out of the simulation/update thread. SND_NODEFAULT
        // prevents a system beep if an optional audio file is missing.
        PlaySoundW(file.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
#else
        (void)opening;
#endif
    }
}
