#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SePtr.h"

class Driver;
class RacerInfo;
class World;

class DriverManager
{
public:
	void Update(float deltaTime);
	Driver* CreateDriver(RacerInfo* info, const SlStringT<char>& name);  // 0x0075D1D0
	void RemoveDriver(Driver* driver);
	DriverManager(World* world);
	~DriverManager();  // 0x0075D080
	void SynchronisedUpdate();  // 0x0075D0B0
	void OnPreIntegrate(float deltaTime);  // 0x0075D0D0
	void OnPostIntegrate(float);  // 0x0075D100

	Driver* m_pDrivers[100]; // +0x0
	World* m_pWorld; // +0x190
};

class SeFile;

class DriverCreation
{
public:

	SePtr<SeFile> m_file; // +0x0
	SlStringT<char> m_racerName; // +0x8
	SlStringT<char> m_name; // +0x28
};
