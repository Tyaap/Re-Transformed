#pragma once
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlMutex.h"
#include "SeCore/Common/SeTArray.h"
#include "SeRender/Common/SeWindow.h"
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlColourf.h"
#include "EntityVisibilityTypes.h"
#include "Libraries/Race/Source/RacingGame/eDriveMode.h"
#include <vector>

class EntityVisibilityCallback;
class NavRacingLineTracker;
class SeGraphNode;
class SeNodeBase;
class SlRenderContext;

// EntityVisibilityInfo::m_flags, and what AddEntity is given. Guessed: the names.
enum EntityVisibilityInfoFlags
{
	kInfoFlag_Fade = 1,
	kInfoFlag_Colour = 2,
	kInfoFlag_TeamHidden = 4,
	kInfoFlag_Callback = 8
};

class EntityVisibilityInfo
{
public:
	void UpdateColourMul(SlRenderContext& context, const EntityVisibilityColour& colour, bool capture);
	~EntityVisibilityInfo();  // 0x00452170
	EntityVisibilityInfo();  // 0x006B12B0
	void OnInit();  // 0x006B1450
	void UpdateCallbacks(unsigned int buffer);  // 0x006B1AB0
	void UpdateMainThreadColour(unsigned int buffer);  // 0x006B1B10
	void UpdateMainThreadAlpha(unsigned int buffer);  // 0x006B1B90

	SlColourfRGBA m_colour; // +0x0
	NavRacingLineTracker* m_pTracker; // +0x10
	SePtr<SeGraphNode> m_node; // +0x14
	Se_TPointerArray<SeGraphNode> m_nodes; // +0x1C
	SePtr<SeNodeBase> m_animator; // +0x34
	std::vector<EntityVisibilityConstant> m_constants; // +0x3C
	volatile long m_initPending; // +0x4C  read by the render thread too, cleared when the record is filled
	eDriveMode m_driveMode; // +0x50
	EntityVisibilitySlot m_slots[5]; // +0x54
	unsigned int m_flags; // +0x130
	EntityVisibilityCallback* m_pCallback; // +0x134
	int m_captured;  // not in the original: the constants have been read from a model
};

#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "SeCore/Common/SeBaseClass.h"
#include "SeCore/Common/SeCallback.h"

class EntityVisibilityManager : public SeBaseClass
{
public:
	virtual ~EntityVisibilityManager(); // 0x006B1A70
	virtual void OnSeCallback(SeCallback callback, void* data); // 0x006B10C0

	void OnAddedEntity_Task(SlRenderContext&, void* data);  // 0x00452300
	static EntityVisibilityManager ms_Singleton;  // 0x00B684B4
	void Attach_Task(SlRenderContext& context, void*);
	void Detach_Task(SlRenderContext& context, void*)
	{
		if (SeWindowManager::ms_pSE_RTTI_SINGLETON != 0)
		{
			SeWindowManager::ms_pSE_RTTI_SINGLETON->RemoveWindowCallback(context, 0, this);
			SeWindowManager::ms_pSE_RTTI_SINGLETON->RemoveWindowCallback(context, 1, this);
			m_attached = 0;
		}
		DeleteReplaced();
		const SlMutexLock lock(m_infosLock);
		for (unsigned int i = 0; i < m_infos.GetSize(); ++i)
		{
			NavRacingLineTracker* const tracker = m_infos[i]->m_pTracker;
			if (tracker != 0)
			{
				delete tracker;
				m_infos[i]->m_pTracker = 0;
			}
		}
		m_infos.DeleteAll();
	}

	void AddEntity(SeNodeBase* entity, int driveMode, unsigned int flags, EntityVisibilityCallback* callback);  // 0x004523E0
	void OnUpdatedColourMul_Task(SlRenderContext&, void* data);  // 0x006B0EE0
	void OnMainThreadUpdate();  // 0x006B1D80

	char m_unknown4[0x4];
	Se_TPointerArray<EntityVisibilityInfo> m_infos; // +0x8
	int m_attached; // +0x20
	unsigned int m_mainBuffer; // +0x24
	int m_renderBuffer; // +0x28
	int m_pushedBuffer; // +0x2C

	// Not in the original: the render thread changes the list, the main thread's update reads it. The lock is held
	// for the list alone (not while a record updates, which may queue render tasks and wait for the render thread);
	// the update deletes the records that were replaced, so none goes while it is updated.
	SlMutex m_infosLock;
	std::vector<EntityVisibilityInfo*> m_replaced;
	std::vector<EntityVisibilityInfo*> m_updating;
	void DeleteReplaced();
};
