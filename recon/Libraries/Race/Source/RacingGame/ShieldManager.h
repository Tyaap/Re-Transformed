#pragma once
#include "SeCore/Common/SeTArray.h"
#include "SeCore/Common/SeBaseClass.h"
#include "SeCore/Common/SeCallback.h"

class SeInstanceEntityNode;
class SeWindowNode;
class ShieldRenderInfo;
class SlRenderContext;
namespace SlSimdMath { class SlMatrix4; }

class ShieldManager : public SeBaseClass
{
public:
	virtual ~ShieldManager(); // 0x007FBFB0
	virtual void OnSeCallback(SeCallback callback, void* data); // 0x007FB890

	void UnregisterGlove_Task(SlRenderContext& context, void* entity);  // 0x007FBAA0
	ShieldManager();  // 0x007FBD50

	void RemoveCallback_Task(SlRenderContext& context, void*);  // 0x007FB730
	void OnUpdateRenderTransforms_Task(SlRenderContext&, void* data);  // 0x007FB770
	void RemoveCallback();  // 0x007FB920
	void RegisterGlove_Task(SlRenderContext& context, void* data);  // 0x007FB940
	void RegisterGlove(SeInstanceEntityNode* entity);  // 0x007FB9E0
	void UpdateGloveTransforms(SeInstanceEntityNode* entity, const SlSimdMath::SlMatrix4* matrices, SeWindowNode** windows);  // 0x007FBB70
	void UnregisterGlove(SeInstanceEntityNode* entity);  // 0x007FBF90

	int m_unknown4; // +0x4
	Se_TPointerArray<ShieldRenderInfo> m_entries; // +0x8
	int m_windowCallbacks; // +0x20
};
