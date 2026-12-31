#pragma once
#include "SlParticle/Common/SlInterlockedS32.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SlMaths/Common/SlVector4.h"
#include "SeParticleSystemDrawInfo.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SeParticleVertex.h"
#include "SlCore/Common/SeWeakPtr.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlSceneManager/Common/SlSceneRtti.h"
#include "SeParticleReference.h"

class SE_RTTI;
class SeAttribute;
class SeDefinitionParticleStyleNode;
class SeManagerBase;
class SeMenu;
class SeParticleStyleUserData;
class SeSceneManagerTask;
class SlInstanceParticleSystem;
class SlParticleContainer;
class SlParticleStyle;
class SlPrimitive;
class SlSceneObject;
namespace SlSimdMath { class SlVector4; }

class SeInstanceParticleSystemNode : public SeInstanceTransformNode
{
public:
	SE_RTTI* GetSE_RTTI() const;  // 0x00526270
	SeManagerBase* GetManager() const;  // 0x00526280
	int GetManagerListVisible();  // 0x005262A0
	unsigned int GetMetaFileSerialise() const;  // 0x005262B0
	void SetMetaFileSerialise(unsigned int serialise);  // 0x005262C0
	void SubmitDraw(SlRenderContext& context, SlResPtr<SlPrimitive>& primitive, SlMaterial2* material, SeParticleSystemDrawInfo* info);  // 0x00526DD0
	int SetRenderVertexData(SlRenderContext& context, SlResPtr<SlPrimitive>& primitive, SlParticleContainer* container, SeParticleStyleUserData* renderParams,
		SeParticleSystemDrawInfo* drawInfo);  // 0x00527570
	int GetLayer() const;  // 0x005164F0
	SeParticleSystemDrawInfo* GetDrawInfo(SlRenderContext&, unsigned int index);  // 0x005168C0
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00EAE778
	int OnCreatedObjectFromFile();  // 0x00524460
	void OnRegisterAttributes(SeAttribute* attributes, SeMenu*);  // 0x00524820
	void OnUpdate();  // 0x00524ED0
	void OnEndUpdate();  // 0x00524F40
	void OnActivateUpdate();  // 0x00524FA0
	void OnDeactivateUpdate();  // 0x00524FC0
	void OnDeactivateRender();  // 0x00524FE0
	void OnActivateRender();  // 0x00525000
	int OnReset();  // 0x00525020
	SeOnGameResult OnGameStart(unsigned int);  // 0x00525050
	void SetRenderStateBlend(unsigned int mode, SlRenderState& state);  // 0x00525070
	void ReflectAttributeChanges();  // 0x00525170
	void OnSynchronisedUpdate();  // 0x005251B0
	void CreateLibraryNode();  // 0x005253B0
	int OnPostLoadResolve();  // 0x005253F0
	void SetAABB(SlRenderContext&, SeSceneManagerTask* task, const SlAABB_MinMax& bounds, SlSimdMath::SlMatrix4* matrix);  // 0x00525480
	void OnAddToSceneManagerTask(SlRenderContext&, void*);  // 0x005259A0
	void OnRemoveFromSceneManagerTask(SlRenderContext&, void*);  // 0x00525A60
	SeOnGameResult OnGameStop(unsigned int type);  // 0x00525B10
	void SetMaterialConstants(SlRenderContext& context, SeWindowNode* window, SlParticleStyle* style, SeParticleStyleUserData* renderParams,
		SlMaterial2* material, unsigned int flags, const SeInstanceParticleSystemNode* node, const SlSimdMath::SlVector4& colourAdd,
		const SlSimdMath::SlVector4& colourMul);  // 0x00525B60
	void OnScheduledForDeletion_Task(SlRenderContext&, void*);  // 0x005260C0
	SeInstanceParticleSystemNode();  // 0x00526200
	void OnTrigger();  // 0x005262D0
	SlSceneRef<SlSceneObject> GetSlSceneObject();  // 0x005262E0
	~SeInstanceParticleSystemNode();  // 0x00526310
	int OnCreate();  // 0x00526420
	void OnUpdateForSceneManagerTask(SlRenderContext& context, void* data);  // 0x00526490
	void OnDelete();  // 0x005264F0
	int OnCreateObjects();  // 0x005269B0
	void OnAddedToGraph();  // 0x00526B20
	void OnRemovedFromGraph();  // 0x00526B40
	void SetupParticleDrawInfo(SlRenderContext&, SeWindowNode* window, SeParticleSystemDrawInfo* drawInfo, SeParticleStyleUserData* userData);  // 0x00526B60
	int OnScheduledForDeletion();  // 0x00527020
	void OnRender();  // 0x00527260
	void OnUpdatedWorldMatrix();  // 0x00527480

	// Uncapped frame rate (not in the original game): a system that moved in the last tick is sent its world matrix
	// again on each display frame, blended alpha of the way from the previous tick's, as the entities are
	// (SeInstanceEntityNode::InterpolateRenderFrame), so an effect fixed to a car (the exhausts) stays on it.
	static void InterpolateRenderFrame(unsigned int tick, float alpha);
	static void ForgetInterpolation(SeInstanceParticleSystemNode* node);
	void DrawBillboards(SlRenderContext& context, SlParticleContainer* container, unsigned int flags, SeParticleSystemDrawInfo* drawInfo);  // 0x00527FD0
	void OnRenderPrepare();  // 0x00528160
	void OnStyleVertexDeclChanged(SeDefinitionParticleStyleNode*);  // 0x00528180
	void Draw(SlRenderContext& context, unsigned int flags);  // 0x005282A0
	void OnSceneManager_Task(SlRenderContext& context, const SlSimdMath::SlMatrix4& world, unsigned int flags);  // 0x005284E0
	void OnRenderingComplete(SlRenderContext&);  // 0x00528570

	SeWeakPtr<SlInstanceParticleSystem> m_pSystem; // +0x160
	SlSceneRef<SeSceneManagerTask> m_sceneTask; // +0x168
	unsigned int m_layer; // +0x16C
	SlSimdMath::SlVector4 m_colourAdd; // +0x170
	SlSimdMath::SlVector4 m_colourMul; // +0x180
	SeParticleDrawInfoArray m_drawInfos; // +0x190
};

// The class must keep the original's size: the level files (.cpu.spc) hold their nodes in place at it, and
// RttiSlRegisterHandler refuses a node whose class size differs from the file's (the level's particle systems,
// the NiGHTS portals among them, would never join the graph; recon/DataLayouts/ResourceFiles.cpp checks the size).
// State the uncapped loop adds goes in SeParticleSystemFrameState instead.

// Not in the original: a particle system node's uncapped loop state, kept beside the node (the node keeps its size)
struct SeParticleSystemFrameState
{
	// (the particles stepped on each display frame: SeParticleManager_Frame) the tick the graph last updated
	// the node in (SeTickRate::g_simTick), and the time its frame step simulates
	unsigned int m_frameSimTick;
	float m_frameSimStep;
	// the time all its frame steps have simulated, and of those the time in the buffers the game reads (the steps
	// up to the last synchronised update's swap): how far its particles have moved (SeParticleSystem_SteppedTime)
	double m_frameSimWritten;
	double m_frameSimRead;
};

// Not in the original: the time a system's particles, as the game reads them, have been stepped in all (a running
// total: the difference between two reads is how far they moved in between), or -1 while the particles are not
// stepped per frame (g_SeParticle_FrameSim 0)
double SeParticleSystem_SteppedTime(const SeInstanceParticleSystemNode* node);

// the node's state, made zeroed when first asked for (it stays until the node is deleted)
SeParticleSystemFrameState& SeParticleSystem_FrameState(const SeInstanceParticleSystemNode* node);

class SlRenderContext;
class SlSceneSortList;

class SeParticleSystemSceneTask : public SeSceneManagerTask
{
public:
	static SlSceneRef<SeParticleSystemSceneTask> Create();  // 0x005265D0
	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }
	void GatherRenderables(SlRenderContext& context, unsigned int, unsigned int reverse, SlSceneSortList* list);  // 0x00519EE0
	int Id() const;  // 0x005252E0
	int Is(unsigned int id);  // 0x00525310
};
