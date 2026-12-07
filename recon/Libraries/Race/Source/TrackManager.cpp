// The track manager updates its track, when there is one; the time step is not used.
#include "Libraries/Navigation/Game/Source/NavLoader.h"
#include "Libraries/Navigation/Game/Source/SiffLoader_NavigationData.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "TrackManager.h"
#include "ResourceManager.h"
#include "SlCore/Common/SlStringT.h"
#include "SlMemory/Common/SlMemory.h"
#include <new>
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class World;

// no track yet; the navigation data's chunk handler is registered for the tracks to come
TrackManager::TrackManager(World* world)
{
	m_pWorld = world;
	m_pTrack = 0;
	g_NavLoader.RegisterChunkHandler<NavigationDataLoader>();
}

void TrackManager::Update(float)
{
	Track* const track = m_pTrack;
	if (track != 0)
	{
		track->Update();
	}
}

// after the cars have moved, the track does its own update
void TrackManager::PostCarUpdate(float)
{
	Track* const track = m_pTrack;
	if (track != 0)
	{
		track->PostCarUpdate();
	}
}

// the destructor: the navigation data cleaned up and the track destroyed
TrackManager::~TrackManager()
{
	g_NavLoader.CleanUpNavData();
	delete m_pTrack;
	m_pTrack = 0;
}

// whether a track is loading: never on this platform
int TrackManager::IsLoading()
{
	return 0;
}

// CreateTrack: the one track -- the navigation data set up from the nav resource, then a Track (0x130 bytes, 16 byte aligned) built from the
// info and a creation record whose path is "levels\<name>\" (flag byte set, everything else clear).
Track* TrackManager::CreateTrack(TrackInfo* info, SlStringT<char>& navResource)
{
	if (m_pTrack != 0)
	{
		return 0;
	}
	const ResourceData* const nav = g_pResourceManager->GetResource(navResource);
	if (nav != 0)
	{
		g_NavLoader.SetupNavData(nav->m_data, nav->m_size);
	}
	TrackCreation creation;
	creation.m_path = "levels\\";
	creation.m_path += info->m_pTrackDirectory;
	creation.m_path += "\\";
	creation.m_flags[6] = 1;
	creation.m_flags[5] = 0;
	creation.m_flags[4] = 0;
	creation.m_flags[3] = 0;
	creation.m_flags[2] = 0;
	creation.m_flags[1] = 0;
	creation.m_flags[0] = 0;
	creation.m_pLightingFile = 0;
	creation.m_pPvsFile = 0;
	creation.m_pNavFile = 0;
	m_pTrack = new (0x10) Track(info, creation);
	return m_pTrack;
}
