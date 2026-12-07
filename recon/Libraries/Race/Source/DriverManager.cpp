#include "Driver.h"

#include "DriverManager.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "SeResource/Common/SeFile.h"
#include "ResourceManager.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class World;

// The four Driver functions called here are empty (no argument, and one argument).
// OnPostIntegrate calls Driver::OnUpdateNodeTransform(): Driver has no OnPostIntegrate.
// Identifiers that are not from the matched symbols (m_pDrivers, kMaxDrivers, the locals) are
// descriptive guesses.

namespace
{
	// number of Driver slots every function of this file walks
	const unsigned int kMaxDrivers = 100;
}

void DriverManager::Update(float deltaTime)
{
	for (unsigned int i = 0; i < kMaxDrivers; ++i)
	{
		if (m_pDrivers[i] != 0)
		{
			m_pDrivers[i]->Update(deltaTime);
		}
	}
}

// The destructor: every driver deleted and its slot cleared.

DriverManager::~DriverManager()
{
	for (int i = 0; i < 100; ++i)
	{
		if (m_pDrivers[i] != 0)
		{
			delete m_pDrivers[i];
			m_pDrivers[i] = 0;
		}
	}
}

// No drivers yet; the world they drive in.
DriverManager::DriverManager(World* world)
{
	m_pWorld = world;
	for (int i = 0; i < 100; ++i)
	{
		m_pDrivers[i] = 0;
	}
}

void DriverManager::SynchronisedUpdate()
{
	for (unsigned int i = 0; i < kMaxDrivers; ++i)
	{
		if (m_pDrivers[i] != 0)
		{
			m_pDrivers[i]->SynchronisedUpdate();
		}
	}
}

void DriverManager::OnPreIntegrate(float deltaTime)
{
	for (unsigned int i = 0; i < kMaxDrivers; ++i)
	{
		if (m_pDrivers[i] != 0)
		{
			m_pDrivers[i]->OnPreIntegrate(deltaTime);
		}
	}
}

void DriverManager::OnPostIntegrate(float /*deltaTime*/)
{
	for (unsigned int i = 0; i < kMaxDrivers; ++i)
	{
		if (m_pDrivers[i] != 0)
		{
			m_pDrivers[i]->OnUpdateNodeTransform();
		}
	}
}

// A driver in the first free slot; its file is the named resource, when there is one.
Driver* DriverManager::AddDriver(RacerInfo* info, const SlStringT<char>& name)
{
	for (unsigned int i = 0; i < kMaxDrivers; ++i)
	{
		if (m_pDrivers[i] == 0)
		{
			DriverCreation creation;
			// the creation clears its file first (inline; nothing is held yet)
			SeNodeRelease::Release(creation.m_file);
			ResourceManager* const resources = g_pResourceManager;
			if (resources->GetResource(name) != 0)
			{
				creation.m_file = static_cast<SeFile*>(resources->GetResource(name)->m_data);
			}
			creation.m_racerName = info->m_pName;
			creation.m_name = name;
			m_pDrivers[i] = new (0x10) Driver(creation, info);
			return m_pDrivers[i];
		}
	}
	return 0;
}

void DriverManager::RemoveDriver(Driver* driver)
{
	for (unsigned int i = 0; i < 100; ++i)
	{
		if (m_pDrivers[i] == driver && driver != 0)
		{
			delete m_pDrivers[i];
			m_pDrivers[i] = 0;
		}
	}
}
