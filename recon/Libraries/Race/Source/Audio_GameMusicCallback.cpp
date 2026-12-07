// Remembers the last music event the game cares about (one of five notification ids) in
// m_lastNotification; the other ids are ignored. The four floats are not used. The owner
// is the audio manager that made it.
//
// m_lastNotification and kNotify_* are descriptive
// guesses; what the five ids mean is not known.
#include "SlMemory/Common/SlMemory.h"
#include "GameMusicCB.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	// Guessed: the names.
	enum
	{
		kNotify_80 = 0x80,
		kNotify_400 = 0x400,
		kNotify_800 = 0x800,
		kNotify_2000 = 0x2000,
		kNotify_4000 = 0x4000
	};
}

void GameMusicCB::OnNotification(int id, float a, float b, float c, float d)
{
	if (id == kNotify_800 || id == kNotify_80 || id == kNotify_400 || id == kNotify_2000 || id == kNotify_4000)
	{
		m_lastNotification = id;
	}
}

void GameMusicCB::Reset()
{
	m_lastNotification = 0;
}