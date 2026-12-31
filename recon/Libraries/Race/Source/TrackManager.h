#pragma once
#include "SlCore/Common/SlStringT.h"

class Track;
class TrackInfo;
class World;

class TrackManager
{
public:
	int IsLoading();  // 0x0045FC10 returns 0
	TrackManager(World* world);  // 0x0075DE30
	void Update(float);  // 0x0075DE50
	void PostCarUpdate(float);  // 0x0075DE60
	~TrackManager();  // 0x0075DE70
	Track* CreateTrack(TrackInfo* info, SlStringT<char>& navResource);  // 0x0075DED0

	Track* m_pTrack; // +0x0
	World* m_pWorld; // +0x4
};

class SlFileHandle;

class TrackCreation
{
public:

	unsigned char m_flags[7]; // +0x0
	SlStringT<char> m_path; // +0x8
	SlFileHandle* m_pPvsFile; // +0x28
	unsigned int m_pNavFile; // +0x2C
	unsigned int m_pLightingFile; // +0x30
};
