#pragma once
// SlSceneDecalModel, the scene model an entity's decals are drawn with. It adds no data of its own: only the Id, Is and
// GatherRenderables overrides, ClassId and Create.
#include "SlSceneModel.h"
#include "SlSceneRef.h"
#include "SlSceneRtti.h"

class SlSceneSortList;

class SlSceneDecalModel : public SlSceneModel
{
public:
	// the destructor is the implicit one

	// the class id (made on first use)
	static unsigned int ClassId()
	{
		static int s_id = SlSceneRtti::CreateId();  // 0x00BC4080
		return s_id;
	}

	virtual int Id() const;  // 0x0053A590
	virtual int Is(unsigned int id);  // 0x0053A5C0
	virtual void GatherRenderables(SlRenderContext& context, unsigned int flags, unsigned int pass, SlSceneSortList* list);  // 0x00538F70

	// a new one, referenced
	static SlSceneRef<SlSceneDecalModel> Create();  // 0x0053BA80
};
