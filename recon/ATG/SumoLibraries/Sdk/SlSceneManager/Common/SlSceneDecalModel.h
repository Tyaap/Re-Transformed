#pragma once
// Hand-written: SlSceneDecalModel, the scene model an entity's decals are drawn with (the original's
// functions: its own Id, Is and GatherRenderables, the scene model's Process). Nothing of its own beyond the
// scene model: 0xE0 bytes from the scene allocator (SlSceneDecalModel::Create) and a destructor that is
// only the scene model's.
// Known: the vtable, the allocation, the sort keys it gathers with. Not verified against the running game.
#include "SlSceneManager/Common/SlSceneModel.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SlSceneManager/Common/SlSceneRtti.h"

class SlSceneSortList;

class SlSceneDecalModel : public SlSceneModel
{
public:
	// the destructor is the implicit one (deleting 0x0053B7A0: only the scene model's)

	// the class id (made on first use)
	static unsigned int ClassId()
	{
		static int s_id = SlSceneRtti::CreateId();
		return s_id;
	}

	virtual int Id() const;                                             // 0x0053A590
	virtual int Is(unsigned int id);                                    // 0x0053A5C0
	virtual void GatherRenderables(SlRenderContext& context, unsigned int flags, unsigned int pass, SlSceneSortList* list);  // 0x00538F70

	// a new one, referenced
	static SlSceneRef<SlSceneDecalModel> Create();                 // 0x0053BA80
};
