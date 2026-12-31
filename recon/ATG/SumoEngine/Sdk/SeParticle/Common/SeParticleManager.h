#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SeParticleManagerLists.h"
#include "SlParticle/Common/SePointerArray.h"
#include "SlCore/Common/SlMutex.h"
#include "SeParticle/PcDx9/SeParticleManager_Platform.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeCallback.h"

class SE_RTTI;
class SeAttribute;
class SeDefinitionParticleStyleNode;
class SeInstanceParticleSystemNode;
class SeMenu;
class SlInstanceParticleSystem;

class SeParticleManager : public SeManagerBase
{
public:
	void OnEmitterSystemFound(SeGraphNode*);  // 0x0068CB30 (empty; called by SeInstanceParticleEmitterNode::FindAndAddToSystem)
	SE_RTTI* GetSE_RTTI() const;  // 0x0051B310
	SeManagerBase* GetManager() const;  // 0x0051B320
	int GetManagerListVisible();  // 0x0051B340
	unsigned int GetMetaFileSerialise() const;  // 0x0051B350
	void SetMetaFileSerialise(unsigned int serialise);  // 0x0051B360
	SlResPtr<SlPrimitive>& GetCurrentPrimitive(SlRenderContext&);  // 0x005163F0
	void ReleaseVertices(SlRenderContext&, unsigned int count)
	{
		if (count <= m_usedVertices)
		{
			m_usedVertices -= count;
		}
	}
	void ReleaseIndices(SlRenderContext&, unsigned int count)
	{
		if (count <= m_usedIndices)
		{
			m_usedIndices -= count;
		}
	}
	~SeParticleManager();
	SE_RTTI* GetSE_RTTIPtr() const;
	static SeParticleManager* ms_pSE_RTTI_SINGLETON;  // 0x00E9A3C0
	static SE_RTTI m_SE_RTTI;  // 0x00EAB0D8
	void OnRegisterAttributes(SeAttribute* attributes, SeMenu*);  // 0x005199F0
	void OnUpdate();  // 0x00519B70
	void RenderTaskOnCreateObjects(SlRenderContext& context, void*);  // 0x00519BD0
	void OnPostUpdate();  // 0x00519C10
	void NotifyVertexDeclChanged(SeDefinitionParticleStyleNode* style);  // 0x00519CA0
	void RenderTaskOnRender(SlRenderContext&, void*);  // 0x00519CF0
	void OnRenderingComplete(SlRenderContext& context, void*);  // 0x00519D20
	void ResetActiveParticleSystem();  // 0x00519E00
	void OnSeCallback(SeCallback kind, void* args);  // 0x0051A0C0
	void RemoveActiveParticleSystem(SeInstanceParticleSystemNode* system);  // 0x0051A0E0
	void AddActiveParticleSystem(SeInstanceParticleSystemNode* system);  // 0x0051A180
	int OnOpen();  // 0x0051A2A0
	void OnClose();  // 0x00519B60
	void AddFlushSystemTask(SlInstanceParticleSystem* system);  // 0x0051A5A0
	void AddResetSystemTask(SlInstanceParticleSystem* system);  // 0x0051A630
	void AddChangeStyleTask(SeGraphNode* systemNode, SeDefinitionParticleEmitterNode* emitter, SlParticleStyle* style);  // 0x0051A6C0
	void ForgetSystem(SlInstanceParticleSystem*);  // not in the original: a system about to be freed
	void ForgetStyleChanges(const SeNodeBase*);  // not in the original: a system or emitter about to be freed
	void RenderTaskOnDeleteObjects(SlRenderContext& context, void*);  // 0x0051A7D0
	void AddDeletingNode(const SePtr<SeNodeBase>& node);  // 0x0051A8F0
	void OnRender();  // 0x0051AAC0
	void OnPostOnRenderTraversal();  // 0x0082AA10
	void OnPostRenderDisplayLists();  // 0x0051AAE0
	void DoFrameEndThreadSafeJobs();  // 0x0051AB00
	void OnSynchronisedUpdate();  // 0x0051AE50
	void SynchronisedUpdate();  // not in the original: OnSynchronisedUpdate's work (SeParticleManager_FrameEnd)
	SeParticleManager();  // 0x0051B0F0
	void OnDeleteObjects();  // 0x0051B720
	void RenderTaskCreateRenderResources(SlRenderContext& context, void*);  // 0x0051B8B0
	int OnCreateObjects();  // 0x0051C1A0

	float m_paramsScale; // +0xD0
	unsigned int m_maxClipParticleDisabled; // +0xD4
	SeParticleManager_Platform m_tPlatform; // +0xD8
	SlResPtr<SlPrimitive> m_primitives[2]; // +0xDC
	unsigned int m_usedVertices; // +0xE4
	unsigned int m_vertexCapacity; // +0xE8
	unsigned int m_usedIndices; // +0xEC
	unsigned int m_indexCapacity; // +0xF0
	unsigned int m_currentBuffer; // +0xF4
	SlResPtr<SlVertexDeclaration> m_vertexDecl; // +0xF8
	SlResPtr<SlMaterial2> m_material; // +0xFC
	SePointerArray m_flushSystems; // +0x100
	SePointerArray m_resetSystems; // +0x120
	SeParticleStyleChangeList m_styleChanges; // +0x140
	SeNodeRefArray m_deletingNodes; // +0x160
	SlMutex m_locks[5]; // +0x170
	SePointerArray m_updateCallbacks; // +0x1FC
	Se_TPointerArray<SeInstanceParticleSystemNode> m_activeSystems; // +0x21C
	SlMutex m_activeLock; // +0x234
};

// Not in the original: the particles stepped on each display frame by the time since
// the last, from the emitters' places at the frame's time, instead of once a 60 Hz tick. Each tick's update only
// notes the systems the graph updated; each frame runs the update, its end (the spawns, the render preparation)
// and, after the frame is built, the synchronised update (the buffers flipped) with the render thread's handshake.
// (While the app closes, the original's loop steps them once an update: g_SeParticle_FrameSim 0.)
extern unsigned int g_SeParticle_FrameSim;   // this pass of the loop steps the particles per frame (SeApp)
void SeParticleManager_Frame(unsigned int tick, float alpha);
void SeParticleManager_FrameEnd();
// not in the original: nonzero while the render thread waits for the particles' frame end (RenderTaskOnRender)
unsigned int SeParticleManager_RenderWaiting();
