#pragma once
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SeWeakPtr.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include <new>

class SeInstanceNode;
class SlRenderContext;

class SeSceneManagerTask : public SlSceneEntity
{
public:
	virtual ~SeSceneManagerTask(); // 0x00526160
	virtual int Id() const override; // 0x00516420
	virtual int Is(unsigned int) override; // 0x00516450
	virtual void Process(SlRenderContext& context, unsigned int flags, unsigned int, unsigned int); // 0x005164C0

	SeSceneManagerTask() {}
	// a new scene manager task (from the scene allocator) handed back counted
	static SlSceneRef<SeSceneManagerTask> Create()  // 0x00531190
	{
		void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SeSceneManagerTask), 16);
		return SlSceneRef<SeSceneManagerTask>(new (memory) SeSceneManagerTask());
	}
	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }

	SeWeakPtr<SeInstanceNode> m_pNode; // +0xD0
};

#include "SlMaths/Common/SlVector4.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeManagerBase;
class SeMenu;
namespace SlSimdMath { class SlVector4; }

class SeInstanceParticleReferenceNode : public SeInstanceTransformNode
{
public:
	SE_RTTI* GetSE_RTTI() const;  // 0x00516610
	SeManagerBase* GetManager() const;  // 0x00516620
	int GetManagerListVisible();  // 0x00516640
	unsigned int GetMetaFileSerialise() const;  // 0x00516650
	void SetMetaFileSerialise(unsigned int serialise);  // 0x00516660
	virtual ~SeInstanceParticleReferenceNode();
	void SetTaskCullSphere(SlRenderContext&, const SlSimdMath::SlMatrix4* matrix);  // 0x00516740
	void OnUpdateForSceneManagerTask(SlRenderContext& context, void* data);  // 0x00516DF0
	int GetDrawOrderOffset() const;  // 0x005167B0
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00EA5B58
	int OnCreatedObjectFromFile();  // 0x0052CCC0
	int OnCreate();  // 0x00687920
	void OnRegisterAttributes(SeAttribute* attributes, SeMenu*);  // 0x00515D20
	SeInstanceParticleReferenceNode();  // 0x005165C0
	void OnRemoveFromSceneManagerTask(SlRenderContext&, void*);  // 0x00516670
	SlSceneRef<SlSceneObject> GetSlSceneObject();  // 0x005168E0
	void OnAddToSceneManagerTask(SlRenderContext& context, void* matrix);  // 0x00516D10
	void OnDelete();  // 0x00516E70
	int OnCreateObjects();  // 0x00517430
	void OnAddedToGraph();  // 0x005175A0
	void OnRemovedFromGraph();  // 0x005175C0
	void OnUpdate();  // 0x005175E0
	void OnUpdatedWorldMatrix();  // 0x00517620
	void OnSceneManager_Task(SlRenderContext& context, const SlSimdMath::SlMatrix4& world, unsigned int flags);  // 0x00517AC0
	// Not in the original: the uncapped loop's blending of moved references (as SeInstanceParticleSystemNode's)
	static void InterpolateRenderFrame(unsigned int tick, float alpha);
	static void ForgetInterpolation(SeInstanceParticleReferenceNode* node);

	SlSceneRef<SeSceneManagerTask> m_sceneTask; // +0x160
	unsigned int m_flags; // +0x164
	unsigned int m_pad168; // +0x168
	unsigned int m_pad16C; // +0x16C
	SlSimdMath::SlMatrix4 m_relativeToSystem; // +0x170
	SlSimdMath::SlVector4 m_colourAdd; // +0x1B0
	SlSimdMath::SlVector4 m_colourMul; // +0x1C0
};

#include "SlSceneManager/Common/SlSceneRtti.h"

class SlSceneSortList;

class SeParticleReferenceSceneTask : public SeSceneManagerTask
{
public:
	virtual int Id() const override; // 0x00516540
	virtual int Is(unsigned int) override; // 0x00516570
	virtual void GatherRenderables(SlRenderContext&, unsigned int, unsigned int, SlSceneSortList*) override; // 0x00519FC0

	static SlSceneRef<SeParticleReferenceSceneTask> Create();  // 0x00516F10
	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }
};
