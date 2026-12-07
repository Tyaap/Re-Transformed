#include "CarManager.h"
#include "Libraries/Race/Source/Racer.h"

#include "SeResource/Common/SeFile.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "ResourceManager.h"
#include "SlPhysics/Common/Shared/SlRcListener.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class World;

// Identifiers that are not from the matched symbols
// (m_pCars, kMaxCars, the locals) are descriptive guesses. The six functions are the same loop
// with a different Racer method; which is which follows the callee and the World caller of each.

namespace
{
	// number of Racer slots every function of this file walks
	const unsigned int kMaxCars = 100;
}

// No cars yet; the world they race in.
CarManager::CarManager(World* world)
{
	m_pWorld = world;
	for (int i = 0; i < 100; ++i)
	{
		m_pCars[i] = 0;
	}
}

// The slot holding the racer is emptied and the racer deleted.
void CarManager::RemoveCar(Racer* racer)
{
	for (unsigned int i = 0; i < kMaxCars; ++i)
	{
		if (m_pCars[i] == racer && racer != 0)
		{
			delete m_pCars[i];
			m_pCars[i] = 0;
		}
	}
}

CarManager::~CarManager()
{
	for (int i = 0; i < 100; ++i)
	{
		if (m_pCars[i] != 0)
		{
			delete m_pCars[i];
		}
	}
}

void CarManager::PreUpdate(float deltaTime)
{
	for (unsigned int i = 0; i < kMaxCars; ++i)
	{
		if (m_pCars[i] != 0)
		{
			m_pCars[i]->PreUpdate(deltaTime);
		}
	}
}

void CarManager::Update(float deltaTime)
{
	for (unsigned int i = 0; i < kMaxCars; ++i)
	{
		if (m_pCars[i] != 0)
		{
			m_pCars[i]->Update(deltaTime);
		}
	}
}

void CarManager::PostUpdate(float deltaTime)
{
	for (unsigned int i = 0; i < kMaxCars; ++i)
	{
		if (m_pCars[i] != 0)
		{
			m_pCars[i]->PostUpdate(deltaTime);
		}
	}
}

void CarManager::SynchronisedUpdate()
{
	for (unsigned int i = 0; i < kMaxCars; ++i)
	{
		if (m_pCars[i] != 0)
		{
			m_pCars[i]->SynchronisedUpdate();
		}
	}
}

void CarManager::OnPreIntegrate(float deltaTime)
{
	for (unsigned int i = 0; i < kMaxCars; ++i)
	{
		if (m_pCars[i] != 0)
		{
			m_pCars[i]->OnPreIntegrate(deltaTime);
		}
	}
}

void CarManager::OnPostIntegrate(float deltaTime)
{
	for (unsigned int i = 0; i < kMaxCars; ++i)
	{
		if (m_pCars[i] != 0)
		{
			m_pCars[i]->OnPostIntegrate(deltaTime);
		}
	}
}

void CarManager::StopGame()
{
	for (unsigned int i = 0; i < kMaxCars; ++i)
	{
		if (m_pCars[i] != 0)
		{
			m_pCars[i]->OnStopGame();
		}
	}
}

CarCreation::~CarCreation()
{
}

Racer* CarManager::AddPlayerCar(RacerInfo* info, const ResourceName* files)
{
	for (unsigned int i = 0; i < kMaxCars; ++i)
	{
		if (m_pCars[i] == 0)
		{
			CarCreation creation;
			// the creation clears its files first (inline; nothing is held yet)
			SeNodeRelease::Release(creation.m_carFile);
			SeNodeRelease::Release(creation.m_boatFile);
			SeNodeRelease::Release(creation.m_planeFile);
			SeNodeRelease::Release(creation.m_transformFile);
			creation.m_flags = 1;
			ResourceManager* const resources = g_pResourceManager;
			// a file that is not loaded leaves the car's file in its place (a loaded resource is taken as it is)
			const ResourceData* resource = resources->GetResource(files[0].name);
			if (resource != 0)
			{
				creation.m_carFile = static_cast<SeFile*>(resource->m_data);
			}
			resource = resources->GetResource(files[2].name);
			if (resource != 0)
			{
				creation.m_boatFile = static_cast<SeFile*>(resource->m_data);
			}
			else
			{
				creation.m_boatFile = creation.m_carFile;
			}
			resource = resources->GetResource(files[1].name);
			if (resource != 0)
			{
				creation.m_planeFile = static_cast<SeFile*>(resource->m_data);
			}
			else
			{
				creation.m_planeFile = creation.m_carFile;
			}
			resource = resources->GetResource(files[3].name);
			if (resource != 0)
			{
				creation.m_transformFile = static_cast<SeFile*>(resource->m_data);
			}
			else
			{
				creation.m_transformFile = creation.m_carFile;
			}
			creation.m_characterName = info->m_pName;
			creation.m_name2 = files[0].name;
			Racer* const racer = new (0x10) Racer(creation, i, info);
			if (SlPhysicsManager::ms_pConnectionListener != 0)
			{
				SlPhysicsManager::ms_pConnectionListener->m_pWatchedBody = racer->m_models[::eVehicleType_Car].m_pBody;
			}
			m_pCars[i] = racer;
			return racer;
		}
	}
	return 0;
}

Racer* CarManager::AddCar(RacerInfo* info, const ResourceName* files)
{
	for (unsigned int i = 0; i < kMaxCars; ++i)
	{
		if (m_pCars[i] == 0)
		{
			CarCreation creation;
			// the creation clears its files first (inline; nothing is held yet)
			SeNodeRelease::Release(creation.m_carFile);
			SeNodeRelease::Release(creation.m_boatFile);
			SeNodeRelease::Release(creation.m_planeFile);
			SeNodeRelease::Release(creation.m_transformFile);
			creation.m_flags = 0;
			ResourceManager* const resources = g_pResourceManager;
			// a file that is not loaded leaves the car's file in its place (a loaded resource is taken as it is)
			const ResourceData* resource = resources->GetResource(files[0].name);
			if (resource != 0)
			{
				creation.m_carFile = static_cast<SeFile*>(resource->m_data);
			}
			resource = resources->GetResource(files[2].name);
			if (resource != 0)
			{
				creation.m_boatFile = static_cast<SeFile*>(resource->m_data);
			}
			else
			{
				creation.m_boatFile = creation.m_carFile;
			}
			resource = resources->GetResource(files[1].name);
			if (resource != 0)
			{
				creation.m_planeFile = static_cast<SeFile*>(resource->m_data);
			}
			else
			{
				creation.m_planeFile = creation.m_carFile;
			}
			resource = resources->GetResource(files[3].name);
			if (resource != 0)
			{
				creation.m_transformFile = static_cast<SeFile*>(resource->m_data);
			}
			else
			{
				creation.m_transformFile = creation.m_carFile;
			}
			creation.m_characterName = info->m_pName;
			creation.m_name2 = files[0].name;
			Racer* const racer = new (0x10) Racer(creation, i, info);
			if (SlPhysicsManager::ms_pConnectionListener != 0)
			{
				SlPhysicsManager::ms_pConnectionListener->m_pWatchedBody = racer->m_models[::eVehicleType_Car].m_pBody;
			}
			m_pCars[i] = racer;
			return racer;
		}
	}
	return 0;
}
