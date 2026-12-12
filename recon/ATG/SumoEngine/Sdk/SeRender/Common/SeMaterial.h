#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SlMaths/Common/SlVector4.h"
#include "SeCore/Common/SeManagerBase.h"

class SeDefinitionMaterialNode;

extern SePtr<SeDefinitionMaterialNode> g_SeMaterialManager_DebugPosColMaterial;  // 0x00BC40C4

class SE_RTTI;
class SeAttribute;
class SeMenu;
class SlRenderState;

class SeDefinitionMaterialNode : public SeDefinitionNode
{
public:
	SE_RTTI* GetSE_RTTI() const;  // 0x0053EBB0
	SeManagerBase* GetManager() const;  // 0x0053EBC0
	int GetManagerListVisible();  // 0x0053EBE0
	unsigned int GetMetaFileSerialise() const;  // 0x0053EBF0
	void SetMetaFileSerialise(unsigned int);  // 0x0053EC00
	void SetMaterial(SlResPtr<SlMaterial2>);  // 0x0049E080
	void SetRenderState(const SlRenderState&);
	void SetRenderStateTask(SlRenderContext&, const SlRenderState*);
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00EA1088
	void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x0079C370 folded into SeBaseClass::OnSeCallback on PC (vtable slot 2)
	SeDefinitionMaterialNode();  // 0x0053EB90
	int OnScheduledForDeletion();  // 0x0053EC10
	void SetBasicState(const SlRenderState&);  // 0x0053ECD0
	~SeDefinitionMaterialNode();  // 0x0053EE80
	void RenderThreadSetBasicState(SlRenderContext&, void*);  // 0x0054D230
	void CreateRuntimeMaterial_RT_Task(SlRenderContext&, void*);  // 0x0054D720

	SlResPtr<SlMaterial2> m_material; // +0x80
};

class SlRenderContext;
namespace SlSimdMath { class SlVector4; }

class SeMaterialManager : public SeManagerBase
{
public:
	virtual ~SeMaterialManager() {} // 0x0053EA60
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0053EF30
	virtual int OnCreateObjects() override; // 0x0053ECF0
	virtual void OnUpdate() override; // 0x0053EB10
	virtual int OnReset() override; // 0x0053E9B0
	virtual SE_RTTI* GetSE_RTTI() const; // 0x0053E9D0
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x0053E9D0
	virtual SeManagerBase* GetManager() const; // 0x0053E9E0
	virtual int GetManagerListVisible(); // 0x0053EA00
	virtual unsigned int GetMetaFileSerialise() const; // 0x0053EA10
	virtual void SetMetaFileSerialise(unsigned int); // 0x0053EA20
	virtual int OnOpen() override; // 0x005768C0
	virtual void OnDeleteObjects() override; // 0x0053EAF0
	virtual void OnClose() override; // 0x0075B850

	void RenderThreadUpdate(SlRenderContext&, void* payload);  // 0x0053EAA0
	// not in the original: sets the render clock from a plain float (SeMaterialManager_InterpolateRenderFrame)
	void RenderThreadSetFrameTime(SlRenderContext&, void* payload);
	static SE_RTTI m_SE_RTTI;  // 0x00E9C480
	static SeMaterialManager* ms_pSE_RTTI_SINGLETON;  // 0x00E9A38C

	SeMaterialManager();  // 0x0053EA30
	SePtr<SeDefinitionMaterialNode> CreateRuntimeMaterial(void*, int);  // 0x0053EDC0
	void OnDeleteObjects_RT_Task(SlRenderContext&, void*);  // 0x0054D250
	static void OnCreateObjects_RT_Task(SlRenderContext&, void*);  // 0x0054D2F0

	SlSimdMath::SlVector4 m_renderTime; // +0xD0
	float m_elapsedTime; // +0xE0
	unsigned int m_debugUpdate; // +0xE4
};

// Not in the original (uncapped, every display frame, after the update): the material clock (water, lava and afterburner
// flow) moves on only at each 60 Hz tick; the render thread is given it at the frame's time instead, offset (seconds,
// SeTickRate::g_frameOffset) from the tick at the clock's rate. SART_NOMATERIALFRAME=1 keeps the tick's time.
void SeMaterialManager_InterpolateRenderFrame(float offset);

extern SePtr<SeDefinitionMaterialNode> g_SeMaterialManager_DebugMaterial;  // 0x00BC40BC  "SeDebugMaterial"
