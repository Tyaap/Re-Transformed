#pragma once
// The track-side furniture of Libraries/Race/ TrackSideObjects.cpp: World's TrackSideObjectManager holds nine furniture
// definitions and seven furniture sets of nine instances each; an instance is a node and the furniture entries (a
// physics body each) placed for it. On PC nothing loads furniture: the manager is built, switched between sets
// (UseFurnitureSet only records the set) and torn down. Guessed: the member names, the node type of the references
// (only released, never used) and what the definition's last two words are (no PC or original code writes them). The
// entry's size is not known (nothing creates one; 0x60 in the original).
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeTArray.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SePhysics/Common/SePhysicsManager.h"

enum eFurnitureSet { eFurnitureSet_ForceInt = 0x7FFFFFFF };  // kind guessed: only ever passed by value; defined here, 32-bit

class SeNodeBase;
class SeInstanceNode;

// a placed piece of furniture: its body, taken out of the physics when the entry goes
class GtiClubFurnitureEntry
{
public:
	~GtiClubFurnitureEntry()
	{
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->RemoveBody(m_pBody);
		delete m_pBody;
	}

	SlBody* m_pBody; // +0x00
};

// one furniture node and its entries
class GtiClubFurnitureInstance
{
public:
	~GtiClubFurnitureInstance();  // 0x007AF180
	void Reset();  // 0x007AF0C0

	SePtr<SeNodeBase> m_node; // +0x00
	Se_TPointerArray<GtiClubFurnitureEntry> m_entries; // +0x08 owning
};

class GtiClubFurnitureSet
{
public:
	GtiClubFurnitureInstance m_instances[9]; // +0x000
};

// the two node references of a furniture definition
class GtiClubFurnitureDef
{
public:
	SePtr<SeNodeBase> m_first; // +0x00
	SePtr<SeNodeBase> m_second; // +0x08
	unsigned int m_unknown10[2]; // +0x10 never written
};

class TrackSideObjectManager
{
public:
	TrackSideObjectManager();  // 0x007AF4C0
	~TrackSideObjectManager();  // 0x007AF300
	void UseFurnitureSet(eFurnitureSet set, SeInstanceNode* parent);  // 0x007AEFA0
	void Update(float);  // 0x0068CB30 (empty; called by World::Update)

	GtiClubFurnitureDef m_defs[9]; // +0x000
	GtiClubFurnitureSet m_sets[7]; // +0x0D8
	int m_currentSet; // +0x8B8 the eFurnitureSet in use, 7 none
	unsigned int m_loaded; // +0x8BC
};
