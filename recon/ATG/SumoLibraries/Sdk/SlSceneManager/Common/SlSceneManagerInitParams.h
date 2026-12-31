#pragma once

// What SeWindowManager::OnOpen passes to SlSceneManager::Init (only these two are read by it).
struct SlSceneManagerInitParams
{
	int m_maxEntities; // +0x0: also the size of the sphere tree
	unsigned int m_sortListSize; // +0x4

	SlSceneManagerInitParams();  // 0x0062A3F0
};
