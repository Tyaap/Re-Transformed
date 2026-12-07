#pragma once
class cFrontEndScene;

struct FeSceneEntry
{
	unsigned int m_hash;
	unsigned int m_priority;
	::cFrontEndScene* m_pScene;
	char m_name[0x34];
};
