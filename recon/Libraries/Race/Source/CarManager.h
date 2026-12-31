#pragma once
#include "ResourceName.h"
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SePtr.h"

class Racer;
class RacerInfo;
class World;

class CarManager
{
public:
	Racer* CreateCar(RacerInfo* info, const ResourceName* files);  // 0x0075DA20
	Racer* CreateNonRacerCar(RacerInfo* info, const ResourceName* files);  // 0x0075D610
	void DestroyCar(Racer* racer);  // 0x0075D120
	CarManager(World* world);  // 0x0075D060
	~CarManager();  // 0x0075D410
	void PreUpdate(float deltaTime);  // 0x0075D430
	void Update(float deltaTime);  // 0x0075D460
	void PostUpdate(float deltaTime);  // 0x0075D490
	void SynchronisedUpdate();  // 0x0075D4C0
	void OnPreIntegrate(float deltaTime);  // 0x0075D4E0
	void OnPostIntegrate(float deltaTime);  // 0x0075D510
	void OnStopGame();  // 0x0075D540

	Racer* m_pCars[100]; // +0x0
	World* m_pWorld; // +0x190
};

class SeFile;

class CarCreation
{
public:
	// m_flags. Guessed: the name.
	enum
	{
		kCreate_ReplayGhost = 1
	};

	~CarCreation();  // 0x0075D560

	SePtr<SeFile> m_carFile; // +0x0
	SePtr<SeFile> m_boatFile; // +0x8
	SePtr<SeFile> m_planeFile; // +0x10
	SePtr<SeFile> m_transformFile; // +0x18
	SlStringT<char> m_characterName; // +0x20
	SlStringT<char> m_name2; // +0x40
	unsigned int m_flags; // +0x60
};
