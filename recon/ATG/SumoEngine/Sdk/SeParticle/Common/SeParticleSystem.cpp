#include "SeParticleSystem.h"
#include <stdlib.h>
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlMemory/Common/SlMemory.h"
#include "SlParticle/Common/SlParticle_Platform.h"
#include "SeParticleSystem_Attributes.h"
#include "SlParticle/Common/SlParticleSystem.h"
#include "SeParticleManager.h"
#include "SeCore/Common/SeApp.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SeParticleSystemDrawInfo.h"
#include "SlSceneManager/Common/SlSceneAllocator.h"
#include "SeRender/Common/SeWindow.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlParticle/Common/SlParticleContainer.h"
#include "SlParticle/Common/SlParticleContainerTypes.h"
#include "SlParticle/Common/SlInterlockedS32.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeParticleVertex.h"
#include "SlMaths/Common/SlSoftwareHalf.h"
#include "SlRender/Common/SlStreamLock.h"
#include "SlCore/Common/SlColour.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlAABBCE.h"
#include "SlMaths/Common/SlCullSphere.h"
#include "SeCore/Common/SePtr.h"
#include "SeParticleReference.h"
#include "SlParticle/Common/SlParticleStyleTypes.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SlSceneManager/Common/SlSamplerState.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlParticle/Common/SlParticleStyle.h"
#include "SeRender/Common/SeCamera.h"
#include "SlRender/Common/SlTexture.h"
#include "SeCore/Common/SeInterpolation.h"
#include "SeCore/Common/SeTickRate.h"
#include "SlCore/Common/SlMutex.h"
#include <map>
#include <malloc.h>
#include "SlRender/Common/SlRenderTarget.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlCore/Common/SlDebug.h"
#include "SlParticle/Common/SlParticle.h"
#include <xmmintrin.h>

class SeDefinitionParticleStyleNode;

// A style's blend mode written into the colour (and for mode 4 also the alpha) blend bits of a
// render state: the bits it sets are marked in the mask and cleared from the second values.
namespace
{
	struct ParticleMaterialConstants
	{
		float m_clipNearStart; // +0x00
		float m_clipNearDist; // +0x04
		float m_clipFarStart; // +0x08
		float m_clipFarDist; // +0x0C
		float m_nearPlane; // +0x10
		float m_farPlane; // +0x14
		float m_depthScale; // +0x18
		float m_depthBias; // +0x1C
		SlSimdMath::SlVector4 m_cameraOffset; // +0x20 w: the alpha reference
		SlSimdMath::SlVector4 m_colourAdd; // +0x30
		SlSimdMath::SlVector4 m_colourMul; // +0x40
		float m_modeA; // +0x50 by material mode: screen scale or soft particle offset
		float m_modeB; // +0x54
		float m_aspect; // +0x58
		float m_velStretchMax; // +0x5C
		float m_screenScaleX; // +0x60
		float m_screenScaleY; // +0x64
		float m_screenOffsetX; // +0x68
		float m_screenOffsetY; // +0x6C
		float m_tonemappingOff; // +0x70
		float m_flags; // +0x74
		float m_pixelShadow; // +0x78
		float m_refractionMul; // +0x7C
		float m_lightAmbientMul; // +0x80
		float m_lightMul; // +0x84
		float m_maxClipSize; // +0x88
		float m_clipSizeEnabled; // +0x8C
	};
}

// layers are small signed fields: 0..8 around a middle of 4
// Guessed: the name.
int SeInstanceParticleSystemNode::GetLayer() const
{
	int layer;
	if (GetDefinitionPtr() != 0)
	{
		layer = (static_cast<int>(m_layer << 16) >> 28) + 4
			+ (static_cast<int>(static_cast<SeDefinitionParticleSystemNode*>(m_pDefinition.Get())->m_flags << 26) >> 28);
	}
	else
	{
		layer = (static_cast<int>(m_layer << 16) >> 28) + 4;
	}
	if (layer < 0)
	{
		return 0;
	}
	if (layer > 8)
	{
		layer = 8;
	}
	return layer;
}

// the draw info of one container, or none past the array's end
SeParticleSystemDrawInfo* SeInstanceParticleSystemNode::GetDrawInfo(SlRenderContext&, unsigned int index)
{
	if (index >= m_drawInfos.m_count)
	{
		return 0;
	}
	// Not in the original: one written for an earlier frame is cleared here. OnRenderingComplete clears only the systems
	// still active: one switched off while its frame was being drawn kept its vertex range, and the next frame, built
	// before, drew whatever the stream then held there.
	SeParticleSystemDrawInfo& info = m_drawInfos.m_pItems[index];
	if (info.m_frame != g_SeParticle_RenderFrame)
	{
		info.Clear();
		info.m_frame = g_SeParticle_RenderFrame;
	}
	return &info;
}

// bit 28 of the render state's first word (SlRenderState.cpp has the other bits)
void SlRenderState::SetCullCounterClockwise(int value, int second)
{
	m_masks[0] |= SlRenderStateMask0_CullCounterClockwise;
	m_values[0] ^= (static_cast<unsigned int>(value) << 0x1C ^ m_values[0]) & SlRenderStateMask0_CullCounterClockwise;
	m_values2[0] ^= (static_cast<unsigned int>(second) << 0x1C ^ m_values2[0]) & SlRenderStateMask0_CullCounterClockwise;
}

SeDefinitionParticleSystemNode::SeDefinitionParticleSystemNode()
{
	m_maxClipSize = 1.0f;
	m_flags = kSystemFlag_WorldSpace;                    // world space
}

// The definition's particle system: made (0x60 bytes from the particle allocator) and set up when
// the definition is created; 0 when there is no memory.
int SeDefinitionParticleSystemNode::OnCreate()
{
	void* const memory = g_SlParticleAllocator.m_pAllocLow(sizeof(SlDefinitionParticleSystem), 16);
	m_pSystem = new (memory) SlDefinitionParticleSystem();
	if (m_pSystem == 0)
	{
		return 0;
	}
	m_pSystem->Init();
	return 1;
}

void SeInstanceParticleSystemNode::OnUpdate()
{
	if ((m_nodeFlags & (SeNodeBaseFlag_Suspended | SeNodeBaseFlag_InLimbo | SeNodeBaseFlag_ReadyForDeletion | SeNodeBaseFlag_NeedsToBeResolved)) != 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeParticleSystem.cpp", 315);
		const char* name = GetName();
		SlDebugPrintf(SlDebugLevel_Warning, "SeInstanceParticleSystemNode::OnUpdate() Attempted to update Node in Bas State (%s)", name);
		return;
	}
	if (g_SeParticle_FrameSim != 0)
	{
		// Not in the original: the particles step on each display frame (SeParticleManager_Frame), the systems the
		// graph updated in the last tick
		SeParticleSystem_FrameState(this).m_frameSimTick = SeTickRate::g_simTick;
		return;
	}
	if (m_pSystem != 0)
	{
		m_pSystem->Update(GetLocalTimeStep());
	}
}

void SeInstanceParticleSystemNode::OnEndUpdate()
{
	if ((m_nodeFlags & (SeNodeBaseFlag_Suspended | SeNodeBaseFlag_InLimbo | SeNodeBaseFlag_ReadyForDeletion | SeNodeBaseFlag_NeedsToBeResolved)) != 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeParticleSystem.cpp", 334);
		const char* name = GetName();
		SlDebugPrintf(SlDebugLevel_Warning, "SeInstanceParticleSystemNode::OnEndUpdate() Attempted to update Node in Bad State (%s)", name);
		return;
	}
	SlInstanceParticleSystem* const system = m_pSystem;
	if (system != 0)
	{
		system->EndUpdate(GetLocalTimeStep());
	}
}

// activated for updates: the system is marked active (flag 1) and the particle manager updates it
void SeInstanceParticleSystemNode::OnActivateUpdate()
{
	if (m_pSystem != 0)
	{
		m_pSystem->m_bActive = 1;
	}
	SeParticleManager::ms_pSE_RTTI_SINGLETON->AddActiveParticleSystem(this);
}

void SeInstanceParticleSystemNode::OnDeactivateUpdate()
{
	if (m_pSystem != 0)
	{
		m_pSystem->m_bActive = 0;
	}
	SeParticleManager::ms_pSE_RTTI_SINGLETON->RemoveActiveParticleSystem(this);
}

void SeInstanceParticleSystemNode::OnDeactivateRender()
{
	SlInstanceParticleSystem* const system = m_pSystem;
	if (system != 0)
	{
		system->m_bRendering = 0;
	}
	SeGraphNode::OnDeactivateRender();
}

void SeInstanceParticleSystemNode::OnActivateRender()
{
	SlInstanceParticleSystem* const system = m_pSystem;
	if (system != 0)
	{
		system->m_bRendering = 1;
	}
	SeGraphNode::OnActivateRender();
}

// The particle system instance: resetting the node has the particle manager reset the system too; rendering
// runs the node's OnRender.
int SeInstanceParticleSystemNode::OnReset()
{
	const int result = SeInstanceTransformNode::OnReset();
	if (m_pSystem != 0)
	{
		SeParticleManager::ms_pSE_RTTI_SINGLETON->ResetSystem(m_pSystem);
	}
	return result;
}

SeOnGameResult SeInstanceParticleSystemNode::OnGameStart(unsigned int)
{
	SlParticle_Platform::GameStart();
	SeOnGameResult result;
	result.m_flags = SeOnGameResult::Ok;
	return result;
}

void SeInstanceParticleSystemNode::SetRenderStateBlend(unsigned int mode, SlRenderState& state)
{
	switch (mode)
	{
	case SlParticleBlendOp_Mod:     // alpha blend
		state.m_masks[0] |= SlRenderStateMask0_Blend;
		state.m_values2[0] &= ~SlRenderStateMask0_Blend;
		state.m_blend.m_blendEnable = 1;
		state.m_blend.m_blendBits1 = 0;
		state.m_blend.m_srcBlend = SlBlendFactor_SrcAlpha;
		state.m_blend.m_destBlend = SlBlendFactor_InvSrcAlpha;
		state.m_blend.m_blendOp = SlBlendOp_Add;
		return;
	case SlParticleBlendOp_Add:     // additive
		state.m_masks[0] |= SlRenderStateMask0_Blend;
		state.m_values2[0] &= ~SlRenderStateMask0_Blend;
		state.m_blend.m_blendEnable = 1;
		state.m_blend.m_blendBits1 = 0;
		state.m_blend.m_srcBlend = SlBlendFactor_SrcAlpha;
		state.m_blend.m_destBlend = SlBlendFactor_One;
		state.m_blend.m_blendOp = SlBlendOp_Add;
		return;
	case SlParticleBlendOp_Sub:     // additive, the larger
		state.m_masks[0] |= SlRenderStateMask0_Blend;
		state.m_values2[0] &= ~SlRenderStateMask0_Blend;
		state.m_blend.m_blendEnable = 1;
		state.m_blend.m_blendBits1 = 0;
		state.m_blend.m_srcBlend = SlBlendFactor_SrcAlpha;
		state.m_blend.m_destBlend = SlBlendFactor_One;
		state.m_blend.m_blendOp = SlBlendOp_RevSubtract;
		return;
	case SlParticleBlendOp_Mul:     // multiply
		state.m_masks[0] |= SlRenderStateMask0_Blend;
		state.m_values2[0] &= ~SlRenderStateMask0_Blend;
		state.m_blend.m_blendEnable = 1;
		state.m_blend.m_blendBits1 = 0;
		state.m_blend.m_srcBlend = SlBlendFactor_DestColour;
		state.m_blend.m_destBlend = SlBlendFactor_Zero;
		state.m_blend.m_blendOp = SlBlendOp_Add;
		return;
	case SlParticleBlendOp_ModAlphaAdd:     // alpha blend, the alpha kept
		state.m_masks[0] |= SlRenderStateMask0_BlendSeparate;
		state.m_values2[0] &= ~SlRenderStateMask0_BlendSeparate;
		state.m_blend.m_blendEnable = 1;
		state.m_blend.m_blendBits1 = 0;
		state.m_blend.m_srcBlend = SlBlendFactor_SrcAlpha;
		state.m_blend.m_destBlend = SlBlendFactor_InvSrcAlpha;
		state.m_blend.m_blendOp = SlBlendOp_Add;
		state.m_blend.m_srcBlendAlpha = SlBlendFactor_One;
		state.m_blend.m_destBlendAlpha = SlBlendFactor_One;
		state.m_blend.m_blendOpAlpha = SlBlendOp_Add;
		return;
	case SlParticleBlendOp_Src:     // opaque
		state.m_blend.m_blendEnable = 0;
		state.m_blend.m_blendBits1 = 0;
		state.m_masks[0] |= SlRenderStateMask0_BlendEnable;
		state.m_values2[0] &= ~SlRenderStateMask0_BlendEnable;
		return;
	}
}

// The system's flags follow the node's: bit 0 when node bits 0 and 2 are set, bit 1 when node
// bits 0 and 1 are.
void SeInstanceParticleSystemNode::SyncSystemFlags()
{
	if (m_pSystem == 0)
	{
		return;
	}
	m_pSystem->m_bActive = m_nodeBits.m_enableUpdate & m_nodeBits.m_enabled;
	m_pSystem->m_bRendering = m_nodeBits.m_enableRender & m_nodeBits.m_enabled;
}

// the node's particle system ticked, when it has one
void SeInstanceParticleSystemNode::TickContainers()
{
	SlInstanceParticleSystem* const system = m_pSystem;
	if (system != 0)
	{
		system->TickContainers();
	}
}

// room for `capacity` draw infos: the old items are dropped (not copied) before the new block
void SeParticleDrawInfoArray::Reserve(unsigned int capacity)
{
	if (m_capacity >= capacity)
	{
		return;
	}
	Free();
	SeParticleSystemDrawInfo* const items = static_cast<SeParticleSystemDrawInfo*>(g_SlParticleAllocator.m_pAllocLow(capacity * sizeof(SeParticleSystemDrawInfo), 16));
	m_pItems = items;
	if (m_pItems != 0)
	{
		m_capacity = capacity;
	}
	m_count = 0;
}

// One billboard corner: the particle's position, its colour, the texture coordinate, the corner's
// offset (x and y as halves), the particle's velocity (halves) and the corner's index.
void SeParticleVertex::Set(float x, float y, float z, const unsigned int& colour, unsigned short u, unsigned short v,
	const SlSimdMath::SlVector4& corner, unsigned short velocityX, unsigned short velocityY,
	unsigned short velocityZ, unsigned short cornerIndex)
{
	m_position[0] = x;
	m_position[1] = y;
	m_position[2] = z;
	m_colour = colour;
	m_uv[0] = u;
	m_uv[1] = v;
	const SlSimdMath::SlVector4 offset(corner);
	m_corner[0] = half(offset.X()).m_bits;
	m_corner[1] = half(offset.Y()).m_bits;
	m_velocity[0] = velocityX;
	m_velocity[1] = velocityY;
	m_velocity[2] = velocityZ;
	m_cornerIndex = cornerIndex;
}

// The particle system's scene task class (its id from the shared counter on first use).
int SeParticleSystemSceneTask::Id() const
{
	return SeParticleSystemSceneTask::ClassId();
}

int SeParticleSystemSceneTask::Is(unsigned int id)
{
	if (id != static_cast<unsigned int>(SeParticleSystemSceneTask::ClassId()) && SeSceneManagerTask::Is(id) == 0)
	{
		return 0;
	}
	return 1;
}

void SeDefinitionParticleSystemNode::OnDelete()
{
	// not in the original: out of the manager's queue first
	if (SeParticleManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		SeParticleManager::ms_pSE_RTTI_SINGLETON->ForgetStyleChanges(this);
	}
	if (m_pSystem != 0)
	{
		m_pSystem->Shutdown();
		// read once for the destructor and the free
		SlDefinitionParticleSystem* const system = m_pSystem;
		if (system != 0)
		{
			system->~SlDefinitionParticleSystem();
			g_SlParticleAllocator.m_pFree(system);
		}
		m_pSystem = 0;
	}
	SeDefinitionNode::OnDelete();
}

// The node's system instance is made from its definition's system.
void SeInstanceParticleSystemNode::CreateSystemInstance()
{
	if (m_pSystem != 0 || GetDefinitionPtr() == 0)
	{
		return;
	}
	SlDefinitionParticleSystem* const system = static_cast<SeDefinitionParticleSystemNode*>(m_pDefinition.Get())->m_pSystem;
	if (system != 0)
	{
		SlInstanceParticleSystem* const instance = system->CreateAddInstance(0);
		m_pSystem = instance;
	}
}

// resolved after loading: the system made and its flags synced (0 without a system)
int SeInstanceParticleSystemNode::OnPostLoadResolve()
{
	const int result = SeInstanceTransformNode::OnPostLoadResolve();
	CreateSystemInstance();
	if (m_pSystem == 0)
	{
		return 0;
	}
	SyncSystemFlags();
	return result;
}

// The scene task's bounds from the system's box: its centre and half extents (for a system whose particles
// live in world space, taken back through the inverse of the task's orthonormalised matrix), the bounding
// sphere around them, and (when given) the task's matrix orthonormalised from the new world matrix; then the
// task's cull sphere is updated. Empty bounds give a zero box.
void SeInstanceParticleSystemNode::SetAABB(SlRenderContext&, SeSceneManagerTask* task, const SlAABB_MinMax& bounds, SlSimdMath::SlMatrix4* matrix)
{
	using namespace SlSimdMath;
	SlAABB_CE box;
	const SlVec minimum(bounds.m_min);
	const SlVec maximum(bounds.m_max);
	if (MoveMask(CmpLe(minimum, maximum)) == 0xF)
	{
		if (GetDefinitionPtr() != 0 && (static_cast<SeDefinitionParticleSystemNode*>(m_pDefinition.Get())->m_flags & SeDefinitionParticleSystemNode::kSystemFlag_WorldSpace) != 0)
		{
			const SlVec half(0.5f, 0.5f, 0.5f, 0.5f);
			const SlVec x = Normalise3(SlVec(task->m_matrix.row[0]));
			const SlVec y = Normalise3(SlVec(task->m_matrix.row[1]));
			const SlVec centre = (minimum + maximum) * half;
			const SlVec extent = (maximum - minimum) * half;
			const SlVec position(task->m_matrix.row[3]);
			const SlVec z = Cross3(x, y);
			const SlVec up = Cross3(z, x);
			const SlVec side = Cross3(up, z);
			const SlVec forward = Cross3(x, up);
			const SlVec invDet = Recip(SplatX(Dot3(side, x)));
			const SlVec low = Shuffle<0x44>(side, up);
			const SlVec high = Shuffle<0xEE>(side, up);
			const SlVec lowRest = Shuffle<0x44>(forward, position);
			const SlVec highRest = Shuffle<0xEE>(forward, position);
			const SlVec column0 = Shuffle<0x88>(low, lowRest);
			const SlVec column1 = Shuffle<0xDD>(low, lowRest);
			const SlVec column2 = Shuffle<0x88>(high, highRest);
			SlMatrix4A inverse;
			(invDet * column0).Store(inverse.r0);
			inverse.r0.W() = 0.0f;
			(column1 * invDet).Store(inverse.r1);
			inverse.r1.W() = 0.0f;
			(column2 * invDet).Store(inverse.r2);
			inverse.r2.W() = 0.0f;
			Xor((SplatX(position) * column0 + SplatY(position) * column1 + SplatZ(position) * column2) * invDet, SignMask()).Store(inverse.r3);
			inverse.r3.W() = 1.0f;
			box.Set((SplatY(centre) * inverse.r1 + SplatX(centre) * inverse.r0) +
				(SplatW(centre) * inverse.r3 + SplatZ(centre) * inverse.r2),
				(SplatY(extent) * inverse.r1 + SplatX(extent) * inverse.r0) + SplatZ(extent) * inverse.r2);
		}
		else
		{
			const SlVec half(0.5f, 0.5f, 0.5f, 0.5f);
			box.Set((minimum + maximum) * half, (maximum - minimum) * half);
		}
	}
	else
	{
		const SlVec zero = SlVec(cZero);
		box.Set(zero, zero);
	}
	SlCullSphere sphere;
	SlVec(cZero).Store(sphere.m_sphere);
	sphere.Set(box);
	if (matrix != 0)
	{
		const SlVec x = Normalise3(SlVec(matrix->row[0]));
		const SlVec y = Normalise3(SlVec(matrix->row[1]));
		const SlVec z = Cross3(x, y);
		task->m_boundingSphere = sphere.m_sphere;
		z.Store(task->m_matrix.row[2]);
		x.Store(task->m_matrix.row[0]);
		Cross3(z, x).Store(task->m_matrix.row[1]);
		task->m_matrix.row[3] = matrix->row[3];
	}
	else
	{
		task->m_boundingSphere = sphere.m_sphere;
	}
	task->UpdateCullSphere();
}

// The scene task joins the scene manager with the node as its owner and a sphere at the node's
// position; it leaves again (owner cleared) when the node leaves the scene (graph flag 2).
void SeInstanceParticleSystemNode::OnAddToSceneManagerTask(SlRenderContext&, void*)
{
	SeSceneManagerTask* const task = m_sceneTask.Get();
	if (task == 0 || task->m_pNode != 0 || (m_graphFlags & SeInstanceNode::kGraphFlag_InScene) != 0)
	{
		return;
	}
	task->m_pNode = this;
	SeSceneManagerTask* const entity = m_sceneTask.Get();
	entity->m_boundingSphere = m_world.row[3];
	entity->UpdateCullSphere();
	SeWindowManager::ms_pSceneManager->AddEntity(m_sceneTask);
	m_graphFlags |= SeInstanceNode::kGraphFlag_InScene;
}

void SeInstanceParticleSystemNode::OnRemoveFromSceneManagerTask(SlRenderContext&, void*)
{
	SeSceneManagerTask* const task = m_sceneTask.Get();
	if (task == 0 || task->m_pNode == 0 || (m_graphFlags & SeInstanceNode::kGraphFlag_InScene) == 0)
	{
		return;
	}
	SeWindowManager::ms_pSceneManager->RemoveEntity(SlSceneRef<SlSceneEntity>(task));
	m_sceneTask->m_pNode = 0;
	m_graphFlags &= ~SeInstanceNode::kGraphFlag_InScene;
}

// stopping the game: in the tools the particle manager flushes the system's queued work; the
// system then goes back to its start
SeOnGameResult SeInstanceParticleSystemNode::OnGameStop(unsigned int type)
{
	if (type == 0)
	{
		if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
		{
			SeParticleManager::ms_pSE_RTTI_SINGLETON->AddFlushSystemTask(m_pSystem);
		}
		if (m_pSystem != 0)
		{
			SeParticleManager::ms_pSE_RTTI_SINGLETON->ResetSystem(m_pSystem);
		}
	}
	SeOnGameResult result;
	result.m_flags = SeOnGameResult::Ok;
	return result;
}

void SeInstanceParticleSystemNode::SetMaterialConstants(SlRenderContext& context, SeWindowNode* window, SlParticleStyle* style, SeParticleStyleRenderParams* renderParams, SlMaterial2* material, unsigned int flags, const SeInstanceParticleSystemNode* node, const SlSimdMath::SlVector4& colourAdd, const SlSimdMath::SlVector4& colourMul)
{
	SeInstanceCameraNode* const camera = window->m_pCamera.Get();
	if (camera == 0)
	{
		return;
	}
	static SlSimdMath::SlVector4 s_lastColourMul;  // 0x00BC4020
	static SlSimdMath::SlVector4 s_lastColourAdd;  // 0x00BC4030
	static unsigned int s_lastFlags;  // 0x00BC4040
	static SeParticleStyleRenderParams* s_lastParams;  // 0x00BC4044
	static SlMaterial2* s_lastMaterial;  // 0x00BC4048
	static SeInstanceCameraNode* s_lastCamera;  // 0x00BC404C
	if (camera == s_lastCamera && material == s_lastMaterial && renderParams == s_lastParams)
	{
		if (s_lastFlags == flags && _mm_movemask_ps(_mm_cmpeq_ps(SlSimdMath::SlVec(colourAdd).m,
			SlSimdMath::SlVec(s_lastColourAdd).m)) == 0xF && _mm_movemask_ps(_mm_cmpeq_ps(SlSimdMath::SlVec(colourMul).m,
			SlSimdMath::SlVec(s_lastColourMul).m)) == 0xF)
		{
			return;
		}
		s_lastFlags = flags;
		s_lastColourAdd = colourAdd;
		s_lastColourMul = colourMul;
		SlConstantBuffer* const buffer = material->m_pConstantBuffers[1];
		ParticleMaterialConstants* const data = buffer != 0 ? reinterpret_cast<ParticleMaterialConstants*>(buffer->Lock(context)) : 0;
		if (data == 0)  // not in the original: the test, here and below (nothing was written, so nothing is remembered)
		{
			s_lastMaterial = 0;
			return;
		}
		data->m_colourAdd = SlSimdMath::SlVector4(SlSimdMath::SlVec(renderParams->m_colourAdd) + SlSimdMath::SlVec(colourAdd));
		data->m_colourMul = SlSimdMath::SlVector4(SlSimdMath::SlVec(renderParams->m_colourMul) * SlSimdMath::SlVec(colourMul));
		data->m_flags = static_cast<float>(flags);
	}
	else
	{
		s_lastFlags = flags;
		s_lastColourAdd = colourAdd;
		s_lastColourMul = colourMul;
		s_lastMaterial = material;
		s_lastParams = renderParams;
		s_lastCamera = camera;
		SlConstantBuffer* const buffer = material->m_pConstantBuffers[1];
		ParticleMaterialConstants* const data = buffer != 0 ? reinterpret_cast<ParticleMaterialConstants*>(buffer->Lock(context)) : 0;
		if (data == 0)
		{
			s_lastMaterial = 0;
			return;
		}
		const float nearPlane = camera->m_nearPlane;
		const float farPlane = camera->m_farPlane;
		data->m_clipNearStart = renderParams->m_clipNearStart;
		data->m_clipNearDist = renderParams->m_clipNearDist;
		data->m_clipFarStart = renderParams->m_clipFarStart;
		data->m_clipFarDist = renderParams->m_clipFarDist;
		data->m_nearPlane = nearPlane;
		data->m_farPlane = farPlane;
		data->m_depthScale = (-nearPlane * farPlane) / (farPlane - nearPlane);
		data->m_depthBias = farPlane / (farPlane - nearPlane);
		// the camera offset goes into the buffer a float at a time
		data->m_cameraOffset.X() = style->m_cameraOffset.X();
		data->m_cameraOffset.Y() = style->m_cameraOffset.Y();
		data->m_cameraOffset.Z() = style->m_cameraOffset.Z();
		data->m_cameraOffset.W() = style->m_cameraOffset.W();
		const unsigned int alphaRef = renderParams->m_userData.m_alphaRef;
		data->m_cameraOffset.W() = static_cast<float>(static_cast<int>(alphaRef < 0xFF ? alphaRef : 0xFE)) / 255.0f;

		const SeDefinitionParticleSystemNode* const definition = node->GetDefinitionPtr<SeDefinitionParticleSystemNode*>();
		float maxClipSize = SeParticleManager::ms_pSE_RTTI_SINGLETON->m_paramsScale;
		if (definition != 0 && definition->m_maxClipSize < maxClipSize)
		{
			maxClipSize = definition->m_maxClipSize;
		}
		if (renderParams->m_maxClipSize < maxClipSize)
		{
			maxClipSize = renderParams->m_maxClipSize;
		}
		data->m_maxClipSize = maxClipSize;
		const bool clipSizeOff = (definition != 0 && (definition->m_flags & SeDefinitionParticleSystemNode::kSystemFlag_NoMaxClipSize) != 0) ||
			renderParams->m_userData.m_maxClipSizeDisabled != 0 || SeParticleManager::ms_pSE_RTTI_SINGLETON->m_maxClipParticleDisabled != 0;
		data->m_clipSizeEnabled = clipSizeOff ? 0.0f : 1.0f;

		data->m_colourAdd = SlSimdMath::SlVector4(SlSimdMath::SlVec(renderParams->m_colourAdd) + SlSimdMath::SlVec(colourAdd));
		data->m_colourMul = SlSimdMath::SlVector4(SlSimdMath::SlVec(renderParams->m_colourMul) * SlSimdMath::SlVec(colourMul));
		data->m_modeA = 0.0f;
		data->m_modeB = 0.0f;
		data->m_aspect = 0.0f;
		data->m_velStretchMax = 0.0f;
		const unsigned int materialMode = renderParams->m_userData.m_materialMode;
		switch (materialMode)
		{
		case SlParticleMaterialMode_ScreenRGB:
		{
			const SlTexture* const target = SeWindowManager::ms_pSE_RTTI_SINGLETON->m_pFrameTarget.Get();
			const unsigned int width = target != 0 ? target->m_width : 1280;
			const unsigned int height = target != 0 ? target->m_height : 720;
			data->m_modeA = renderParams->m_screenRGBScX;
			data->m_modeB = renderParams->m_screenRGBScY;
			data->m_aspect = renderParams->m_userData.m_screenRGBAspect != 0 ? static_cast<float>(width) / static_cast<float>(height) : 1.0f;
			data->m_velStretchMax = 0.0f;
			break;
		}
		case SlParticleMaterialMode_SoftParticles:
		{
			data->m_modeA = renderParams->m_softParticlesOffset;
			data->m_modeB = renderParams->m_softParticlesMultiply;
			data->m_aspect = 0.0f;
			data->m_velStretchMax = 0.0f;
			const SlViewport* const viewport = SlRenderer::GetCurrentViewport(context);
			data->m_screenScaleX = 0.5f;
			data->m_screenScaleY = -0.5f;
			data->m_screenOffsetX = 0.5f / static_cast<float>(viewport->m_width) + 0.5f;
			data->m_screenOffsetY = 0.5f / static_cast<float>(viewport->m_height) + 0.5f;
			break;
		}
		}
		if (renderParams->m_userData.m_faceMode == SlParticleFaceMode_Velocity)
		{
			data->m_velStretchMax = renderParams->m_velStretchMax;
		}
		data->m_tonemappingOff = renderParams->m_userData.m_tonemappingOff != 0 ? 1.0f : 0.0f;
		data->m_flags = static_cast<float>(flags);
		data->m_pixelShadow = static_cast<float>(renderParams->m_userData.m_pixelShadow == 1);
		data->m_refractionMul = renderParams->m_particleRefractionMul;
		if (renderParams->m_userData.m_litAndShadow != 0)
		{
			data->m_lightAmbientMul = renderParams->m_lightAmbientMul;
			data->m_lightMul = renderParams->m_lightMul;
		}
	}
	material->UnlockConstants(1);
}

// render thread, after the node was scheduled for deletion: the draw infos' memory freed
void SeInstanceParticleSystemNode::OnScheduledForDeletion_Task(SlRenderContext&, void*)
{
	m_drawInfos.Free();
}

// an instance taken out of the definition's list (the last one moves into its place)
void SlDefinitionParticleSystem::RemoveInstance(SlInstanceParticleSystem* instance)
{
	void** const data = m_instances.m_ppData;
	if (data == 0)
	{
		return;
	}
	void** const end = data + m_instances.m_uCount;
	int index = 0;
	for (void** at = data; at != end; ++at, ++index)
	{
		if (*at == instance)
		{
			if (index != -1)
			{
				m_instances.m_ppData[index] = m_instances.m_ppData[m_instances.m_uCount - 1];
				--m_instances.m_uCount;
			}
			return;
		}
	}
}

// the colours start as no addition and a multiplier of one
SeInstanceParticleSystemNode::SeInstanceParticleSystemNode()
{
	SlSimdMath::SlVec::Zero().Store(m_colourAdd);
	SlSimdMath::SlVec(_mm_set_ps(1.0f, 1.0f, 1.0f, 1.0f)).Store(m_colourMul);
	m_layer = 63;
}

namespace
{
	// the nodes' uncapped loop state (SeParticleSystemFrameState), asked for by the main thread's
	// frame steps and forgotten when a node goes (locked, as a node may be released off the main thread)
	typedef std::map<const SeInstanceParticleSystemNode*, SeParticleSystemFrameState*> SeParticleSystemFrameStates;
	SeParticleSystemFrameStates g_SeParticleSystem_FrameStates;
	SlMutex g_SeParticleSystem_FrameStateLock;

	void SeParticleSystem_ForgetFrameState(const SeInstanceParticleSystemNode* node)
	{
		g_SeParticleSystem_FrameStateLock.Lock();
		const SeParticleSystemFrameStates::iterator found = g_SeParticleSystem_FrameStates.find(node);
		if (found != g_SeParticleSystem_FrameStates.end())
		{
			_aligned_free(found->second);
			g_SeParticleSystem_FrameStates.erase(found);
		}
		g_SeParticleSystem_FrameStateLock.Unlock();
	}
}

SeParticleSystemFrameState& SeParticleSystem_FrameState(const SeInstanceParticleSystemNode* node)
{
	g_SeParticleSystem_FrameStateLock.Lock();
	SeParticleSystemFrameState*& state = g_SeParticleSystem_FrameStates[node];
	if (state == 0)
	{
		state = static_cast<SeParticleSystemFrameState*>(_aligned_malloc(sizeof(SeParticleSystemFrameState), 16));
		state->m_frameSimTick = 0;
		state->m_frameSimStep = 0.0f;
		state->m_frameSimWritten = 0.0;
		state->m_frameSimRead = 0.0;
	}
	SeParticleSystemFrameState& result = *state;
	g_SeParticleSystem_FrameStateLock.Unlock();
	return result;
}

double SeParticleSystem_SteppedTime(const SeInstanceParticleSystemNode* node)
{
	if (g_SeParticle_FrameSim == 0 || node == 0)
	{
		return -1.0;
	}
	return SeParticleSystem_FrameState(node).m_frameSimRead;
}

SeInstanceParticleSystemNode::~SeInstanceParticleSystemNode()
{
	SeParticleSystem_ForgetFrameState(this);
	m_sceneTask = SlSceneRef<SeSceneManagerTask>();
}

// Modifies the node's base flags (NoRenderCallback, NoUpdateCallback), then runs the instance node's OnCreate.
int SeInstanceParticleSystemNode::OnCreate()
{
	ModifyNodeBaseFlags(SeNodeBaseFlag_NoRenderCallback, 0);
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return SeInstanceNode::OnCreate();
}

// On the render thread: the scene task (when there is one) takes the pass flags (1 for a forced
// opaque pass, 4 otherwise) and, with valid bounds, the bounds and (when sent) the world matrix.
void SeInstanceParticleSystemNode::OnUpdateForSceneManagerTask(SlRenderContext& context, void* data)
{
	SeParticleSystemSceneUpdate* const update = static_cast<SeParticleSystemSceneUpdate*>(data);
	if (update == 0 || m_sceneTask.Get() == 0)
	{
		return;
	}
	m_sceneTask->m_passFlags = update->m_forceOpaquePass != 0 ? 1 : 4;
	if (update->m_hasBounds != 0)
	{
		if (update->m_hasMatrix != 0)
		{
			SetAABB(context, m_sceneTask.Get(), update->m_bounds, &update->m_world);
			return;
		}
		SetAABB(context, m_sceneTask.Get(), update->m_bounds, 0);
	}
}

// the system shut down and freed, the scene task dropped
void SeInstanceParticleSystemNode::OnDelete()
{
	if (m_pSystem != 0)
	{
		// not in the original: out of the manager's queues first
		if (SeParticleManager::ms_pSE_RTTI_SINGLETON != 0)
		{
			SeParticleManager::ms_pSE_RTTI_SINGLETON->ForgetSystem(m_pSystem);
		}
		m_pSystem->Shutdown();
		SlInstanceParticleSystem* const system = m_pSystem;
		if (system != 0)
		{
			system->~SlInstanceParticleSystem();
			g_SlParticleAllocator.m_pFree(system);
		}
		m_pSystem = 0;
	}
	m_sceneTask = SlSceneRef<SeSceneManagerTask>();
	SeParticleSystem_ForgetFrameState(this);
	SeInstanceNode::OnDelete();
}

// a new particle system scene task (0xE0 bytes from the scene allocator) handed back counted
SlSceneRef<SeParticleSystemSceneTask> SeParticleSystemSceneTask::Create()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SeParticleSystemSceneTask), 16);
	return SlSceneRef<SeParticleSystemSceneTask>(new (memory) SeParticleSystemSceneTask());
}

SePtr<SeInstanceNode> SeDefinitionParticleSystemNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceParticleSystemNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceParticleSystemNode>(this, name);
	}
	else
	{
		instance = SeCreateNode<SeInstanceParticleSystemNode>(this, GetName(), m_uid);
	}
	SeInstanceParticleSystemNode* const node = instance.Get();
	if (node->m_pSystem == 0 && node->GetDefinitionPtr() != 0)
	{
		SlDefinitionParticleSystem* const system = static_cast<SeDefinitionParticleSystemNode*>(node->m_pDefinition.Get())->m_pSystem;
		if (system != 0)
		{
			SlInstanceParticleSystem* const created = system->CreateAddInstance(0);
			node->m_pSystem = created;
		}
	}
	SeDefinitionNode::InstanceDataAndHeirarchy(node, parent, flags);
	InstanceData(node);
	return SePtr<SeInstanceNode>(node);
}

// the node's scene task: drawn in every window, on the particle layers, in pass 2
int SeInstanceParticleSystemNode::OnCreateObjects()
{
	m_sceneTask = SeParticleSystemSceneTask::Create();
	m_sceneTask->SetLayerMask(0);
	m_sceneTask->SetWindowMask(SlSceneLayer_AllViews | SlSceneLayer_ViewsExtra);
	m_sceneTask->SetDrawFlags(SlSceneLayer_Views | SlSceneLayer_Camera);
	m_sceneTask->m_passFlags = SlScenePass_Translucent;
	return 1;
}

void SeInstanceParticleSystemNode::OnAddedToGraph()
{
	SlRenderer::AddRenderTask(this, &SeInstanceParticleSystemNode::OnAddToSceneManagerTask, 0, 0);
}

void SeInstanceParticleSystemNode::OnRemovedFromGraph()
{
	if (SeTickRate::g_keepHistory == 0)
	{
		ForgetInterpolation(this);
	}
	SlRenderer::AddRenderTask(this, &SeInstanceParticleSystemNode::OnRemoveFromSceneManagerTask, 0, 0);
}

// A container's draw setup from its style's render settings: the material technique (the face
// mode picks the shader family, the material mode and "Lit & Shadow" the variant; a force-opaque
// system only keeps the plain material modes and uses the opaque block of techniques, 0x38 on),
// the style's texture and, for the screen materials, the window's depth (mode 2) or colour copy
// (mode 3) target as the second texture, then the render state: depth test on, depth write as
// the style says (never for mode 2, always when opaque), the culling, and the blend.
void SeInstanceParticleSystemNode::SetupParticleDrawInfo(SlRenderContext&, SeWindowNode* window, SeParticleSystemDrawInfo* drawInfo, SeParticleStyleRenderParams* userData)
{
	if (GetDefinitionPtr() == 0)
	{
		return;
	}
	const SeDefinitionParticleSystemNode* const definition = static_cast<SeDefinitionParticleSystemNode*>(m_pDefinition.Get());
	const unsigned int forceOpaque = (definition->m_flags & SeDefinitionParticleSystemNode::kSystemFlag_ForceOpaque) != 0;
	if (window == 0 || drawInfo == 0 || userData == 0)
	{
		return;
	}

	unsigned int family = 0;
	switch (userData->m_userData.m_faceMode)
	{
	case SlParticleFaceMode_Velocity:
		family = (definition == 0 || (definition->m_flags & SeDefinitionParticleSystemNode::kSystemFlag_WorldSpace) == 0) ? 4 : 3;
		break;
	case SlParticleFaceMode_FlatXZ:
		family = 1;
		break;
	case SlParticleFaceMode_LockY:
		family = 2;
		break;
	case SlParticleFaceMode_PlaneVel:
		if (definition != 0)
		{
			family = 6 - ((definition->m_flags & SeDefinitionParticleSystemNode::kSystemFlag_WorldSpace) != 0);
		}
		break;
	}
	unsigned int materialMode = userData->m_userData.m_materialMode;
	if (forceOpaque != 0 && materialMode != SlParticleMaterialMode_Plain && materialMode != SlParticleMaterialMode_ScreenRGB)
	{
		materialMode = SlParticleMaterialMode_Plain;
	}
	unsigned int lit = 0;                           // "Lit & Shadow"
	if (userData->m_userData.m_litAndShadow)
	{
		lit = 1;
	}
	drawInfo->m_technique = ((materialMode + family * 4) * 2) + lit;
	if (forceOpaque != 0)
	{
		drawInfo->m_technique += 56;
	}

	if (userData->m_texture.Get() != 0)
	{
		drawInfo->m_texture = SlResPtr<SlTexture>(userData->m_texture.Get());
	}
	drawInfo->m_texture2 = SlResPtr<SlTexture>();
	if (materialMode == SlParticleMaterialMode_SoftParticles)
	{
		drawInfo->m_texture2 = window->m_targets[1];
	}
	else if (materialMode == SlParticleMaterialMode_Refraction)
	{
		drawInfo->m_texture2 = window->m_targets[4];
	}

	SlRenderState& state = drawInfo->m_renderState;
	state.m_bits.m_depthEnable = 1;                 // depth test on
	state.m_masks[0] |= SlRenderStateMask0_DepthEnable;
	state.m_bits2.m_depthEnable = 0;
	unsigned int depthWrite = userData->m_userData.m_depthWrite;
	if (materialMode == SlParticleMaterialMode_SoftParticles)
	{
		depthWrite = 0;
	}
	else if (forceOpaque != 0)
	{
		depthWrite = 1;
	}
	state.m_masks[0] |= SlRenderStateMask0_DepthWriteEnable;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_values[0] ^= ((depthWrite << 27) ^ state.m_values[0]) & SlRenderStateMask0_DepthWriteEnable;
	switch (userData->m_userData.m_backfaceCulling)
	{
	case SlParticleBackfaceCulling_Normal:
		state.SetCullEnable(1, 0);
		state.SetCullCounterClockwise(0, 0);
		break;
	case SlParticleBackfaceCulling_Inverted:
		state.SetCullEnable(1, 0);
		state.SetCullCounterClockwise(1, 0);
		break;
	case SlParticleBackfaceCulling_Off:
		state.SetCullEnable(0, 0);
		break;
	}
	SetRenderStateBlend(forceOpaque != 0 ? SlParticleBlendOp_Src : userData->m_userData.m_blendOp, state);
}

// One particle container drawn: the primitive takes the draw info's vertex and index ranges, the
// material its sampler 0 (filter bits cleared), the draw info's render state (when the material
// has states) and its two textures (the second only when there is one). A material without a
// shader only reports "Bad Shader or bad Material Technique" with the ranges; otherwise its
// technique is set, the primitive drawn and the material unset. The textures are taken off the
// material again afterwards.
void SeInstanceParticleSystemNode::SubmitDraw(SlRenderContext& context, SlResPtr<SlPrimitive>& primitive, SlMaterial2* material, SeParticleSystemDrawInfo* info)
{
	primitive->SetDrawRange(info->m_baseVertex, 0, info->m_vertexCount, info->m_baseIndex, info->m_indexCount);
	SlSamplerState sampler;
	sampler.SetAddressU(SlTextureAddress_Wrap);
	sampler.SetAddressV(SlTextureAddress_Wrap);
	material->SetSamplerState(context, 0, sampler);
	if (material->m_stateCount > 0)
	{
		material->m_pStates->Set(info->m_renderState);
	}
	material->SetTexture(context, 0, &info->m_texture);
	const SlResPtr<SlTexture>& texture2 = info->m_texture2;
	if (texture2.Get() != 0)
	{
		material->SetTexture(context, 1, &texture2);
	}
	const int hasShader = material->GetShader(context).Get() != 0;
	if (hasShader)
	{
		material->Set(context, info->m_technique, 0);
		primitive->Draw(context);
		material->Unset(context);
	}
	else
	{
		SlDebugPrintf(SlDebugLevel_Error, "Bad Shader or bad Material Technique");
		const char* name = GetName();
		SlDebugPrintfNoLevel("BV:%i VS:%i BI:%i IC:%i T:%i Name:%s\n", info->m_baseVertex, info->m_vertexCount, info->m_baseIndex, info->m_indexCount,
			info->m_technique, name);
	}
	{
		const SlResPtr<SlTexture> none;
		material->SetTexture(context, 0, &none);
	}
	if (texture2.Get() != 0)
	{
		const SlResPtr<SlTexture> none;
		material->SetTexture(context, 1, &none);
	}
}

// leaving the scene: the particle manager forgets the node, the system leaves its definition's
// list, and the render thread frees the draw infos
int SeInstanceParticleSystemNode::OnScheduledForDeletion()
{
	ForgetInterpolation(this);
	SeParticleManager::ms_pSE_RTTI_SINGLETON->RemoveActiveParticleSystem(this);
	SlInstanceParticleSystem* const system = m_pSystem;
	if (system != 0 && system->m_pDefinition != 0)
	{
		system->m_pDefinition->RemoveInstance(system);
		m_pSystem->m_pDefinition = 0;
	}
	SlRenderer::AddRenderTask(this, &SeInstanceParticleSystemNode::OnScheduledForDeletion_Task, 0, 0);
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

// The draw infos: their textures are counted references; clearing drops them and marks the vertex
// range unwritten.
SeParticleSystemDrawInfo::~SeParticleSystemDrawInfo()
{
}

void SeParticleSystemDrawInfo::Clear()
{
	m_baseVertex = 0;
	m_baseIndex = 0;
	m_vertexCount = -1;
	m_indexCount = 0;
	m_texture.Reset();
	m_texture2.Reset();
	m_technique = 0;
}

// Each frame an active system with anything to draw in the buffer being written sends a render command:
// its bounds when they are not empty and, when the node has moved away from the scene task, the world
// matrix too.
void SeInstanceParticleSystemNode::OnRender()
{
	using namespace SlSimdMath;

	if ((m_nodeFlags & (SeNodeBaseFlag_Suspended | SeNodeBaseFlag_InLimbo | SeNodeBaseFlag_ReadyForDeletion | SeNodeBaseFlag_NeedsToBeResolved)) != 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeParticleSystem.cpp", 350);
		const char* name = GetName();
		SlDebugPrintf(SlDebugLevel_Warning, "SeInstanceParticleSystemNode::OnRender() Attempted to draw Node in Bad State (%s)", name);
		return;
	}
	if (m_pSystem == 0 || m_pSystem->m_bRendering == 0)
	{
		return;
	}
	const unsigned int count = m_pSystem->m_containers.m_uCount;
	bool done = false;
	for (unsigned int i = 0; i < count && !done; ++i)
	{
		const SlParticleContainer* const container = static_cast<const SlParticleContainer*>(m_pSystem->m_containers.m_ppData[i]);
		if (container->m_buffers[g_SlParticle_BufferIndex.Get()].m_streams[0] == 0 ||
			container->m_buffers[g_SlParticle_BufferIndex.Get()].m_count == 0)
		{
			continue;
		}
		const SlAABB_MinMax& bounds = m_pSystem->m_bounds[g_SlParticle_BufferIndex.Get() ^ 1];
		if (MoveMask(CmpLe(SlVec(bounds.m_min), SlVec(bounds.m_max))) == 0xF)
		{
			SeParticleSystemSceneUpdate* const update =
				SeQueueMemberRenderCommand<SeInstanceParticleSystemNode, SeParticleSystemSceneUpdate>(this, &SeInstanceParticleSystemNode::OnUpdateForSceneManagerTask);
			update->m_hasBounds = 1;
			const SlAABB_MinMax& sent = m_pSystem->m_bounds[g_SlParticle_BufferIndex.Get() ^ 1];
			update->m_bounds.m_min = sent.m_min;
			update->m_bounds.m_max = sent.m_max;
			const SeNodeBase* const definition = GetDefinition();
			update->m_forceOpaquePass =
				definition != 0 && (static_cast<const SeDefinitionParticleSystemNode*>(definition)->m_flags & SeDefinitionParticleSystemNode::kSystemFlag_ForceOpaque) != 0 ? 1 : 0;
			update->m_hasMatrix = 0;
			if (_mm_movemask_ps(_mm_cmpeq_ps(SlVec(m_sceneTask->m_matrix.row[3]).m, SlVec(m_world.row[3]).m)) != 0xF)
			{
				update->m_hasMatrix = 1;
				CopyMatrix(update->m_world, m_world);
			}
			RenderCommand_Submit(update);
		}
		done = true;
	}
}

namespace
{
	// the uncapped loop's moved systems (InterpolateRenderFrame)
	SeInterpolation::Set g_SeParticleSystem_Interpolation;
}

// (not in the original: under the tick loop the display frame sends it, InterpolateRenderFrame)
void SeInstanceParticleSystemNode::OnUpdatedWorldMatrix()
{
	g_SeParticleSystem_Interpolation.Record(this, &m_world.row[0].X(), SeTickRate::g_simTick, SeTickRate::g_tickLoop);
	if (SeTickRate::g_tickLoop != 0)
	{
		return;
	}
	SeParticleSystemSceneUpdate* const update =
		SeQueueMemberRenderCommand<SeInstanceParticleSystemNode, SeParticleSystemSceneUpdate>(this, &SeInstanceParticleSystemNode::OnUpdateForSceneManagerTask);
	update->m_hasBounds = 1;
	SlInstanceParticleSystem* const system = m_pSystem;
	if (system != 0)
	{
		const SlAABB_MinMax& bounds = system->m_bounds[g_SlParticle_BufferIndex.Get() ^ 1];
		update->m_bounds.m_min = bounds.m_min;
		update->m_bounds.m_max = bounds.m_max;
	}
	update->m_hasMatrix = 1;
	SlSimdMath::CopyMatrix(update->m_world, m_world);
	update->m_forceOpaquePass =
		GetDefinition() != 0 && (static_cast<const SeDefinitionParticleSystemNode*>(GetDefinition().Get())->m_flags & SeDefinitionParticleSystemNode::kSystemFlag_ForceOpaque) != 0 ? 1 : 0;
	if (_mm_movemask_ps(_mm_cmple_ps(SlSimdMath::SlVec(update->m_bounds.m_min).m, SlSimdMath::SlVec(update->m_bounds.m_max).m)) != 0xF)
	{
		update->m_hasBounds = 0;
	}
	RenderCommand_Submit(update);
}

// the blended world of one system for this display frame, with the bounds the tick sent (the scene task only
// takes a matrix with valid bounds)
void SeParticleSystem_SendInterpolatedWorld(void* key, const float* world, void*)
{
	using namespace SlSimdMath;
	SeInstanceParticleSystemNode* const node = static_cast<SeInstanceParticleSystemNode*>(key);
	SlInstanceParticleSystem* const system = node->m_pSystem;
	if (system == 0)
	{
		return;
	}
	const SlAABB_MinMax& bounds = system->m_bounds[g_SlParticle_BufferIndex.Get() ^ 1];
	if (MoveMask(CmpLe(SlVec(bounds.m_min), SlVec(bounds.m_max))) != 0xF)
	{
		return;
	}
	SeParticleSystemSceneUpdate* const update =
		SeQueueMemberRenderCommand<SeInstanceParticleSystemNode, SeParticleSystemSceneUpdate>(node, &SeInstanceParticleSystemNode::OnUpdateForSceneManagerTask);
	update->m_hasBounds = 1;
	update->m_bounds.m_min = bounds.m_min;
	update->m_bounds.m_max = bounds.m_max;
	update->m_hasMatrix = 1;
	memcpy(&update->m_world.row[0].X(), world, 16 * sizeof(float));
	const SeNodeBase* const definition = node->GetDefinition();
	update->m_forceOpaquePass =
		definition != 0 && (static_cast<const SeDefinitionParticleSystemNode*>(definition)->m_flags & 0x40) != 0 ? 1 : 0;
	RenderCommand_Submit(update);
	++SeTickRate::g_statBlendSends;
}

// Not in the original: any graph node; a particle system is sent world for this display frame (a joint follower's,
// SeInstanceEntityNode::FollowJointAtFrameTime). 0: not a particle system.
int SeParticleSystem_SendFrameWorld(SeGraphNode* node, const float* world)
{
	if (node->DerivesFrom(SeInstanceParticleSystemNode::m_SE_RTTI) == 0)
	{
		return 0;
	}
	SeParticleSystem_SendInterpolatedWorld(static_cast<SeInstanceParticleSystemNode*>(node), world, 0);
	return 1;
}

void SeInstanceParticleSystemNode::InterpolateRenderFrame(unsigned int tick, float alpha)
{
	g_SeParticleSystem_Interpolation.Emit(tick, alpha, &SeParticleSystem_SendInterpolatedWorld, 0);
}

// any graph node: a no-op unless it is a particle system that moved (SeWindowManager_SnapTree)
void SeParticleSystem_SnapInterpolationKey(void* key)
{
	SeTickRate::g_statSnapNodes += g_SeParticleSystem_Interpolation.Snap(key, SeTickRate::g_simTick);
}

void SeInstanceParticleSystemNode::ForgetInterpolation(SeInstanceParticleSystemNode* node)
{
	g_SeParticleSystem_Interpolation.Remove(node);
}

// The billboards of a container's read buffer written into the particle manager's shared streams
// (the primitive's first vertex stream and its index stream): four vertices and six indices are
// reserved per particle (none when they do not fit; a reservation past the streams' ends clears
// the draw info and fails). Each particle bright enough to see (its alpha, scaled and offset by
// the node's and the style's colour w, at least 1) becomes a quad: the corners from the two corner
// vectors (turned by the style's rotation offsets when it has any), the texture rectangle, the
// colour (times its multiplier, as bytes) and the velocity; the others give their reservation
// back. If the buffer's count changed meanwhile everything is given back and it fails. Without
// streams nothing is written (and it succeeds); otherwise it succeeds when a quad was written.
int SeInstanceParticleSystemNode::SetRenderVertexData(SlRenderContext& context, SlResPtr<SlPrimitive>& primitive,
	SlParticleContainer* container, SeParticleStyleRenderParams* renderParams,
	SeParticleSystemDrawInfo* drawInfo)
{
	using namespace SlSimdMath;
	drawInfo->m_vertexCount = 0;
	const SlResPtr<SlVertexStream> vertexStream = primitive.Get()->m_streams[0];
	const SlResPtr<SlIndexStream> indexStream = primitive.Get()->m_indices;
	if (vertexStream.Get() == 0 || indexStream.Get() == 0)
	{
		return 1;
	}
	const SlParticleContainerBuffer& buffer = container->m_buffers[g_SlParticle_BufferIndex.Get() ^ 1];
	const unsigned int count = buffer.m_count;
	const unsigned int vertexCount = count * 4;
	const unsigned int indexCount = count * 6;
	unsigned int baseVertex = 0xFFFFFFFF;
	const unsigned int usedVertices = SeParticleManager::ms_pSE_RTTI_SINGLETON->m_usedVertices;
	if (usedVertices + vertexCount < SeParticleManager::ms_pSE_RTTI_SINGLETON->m_vertexCapacity)
	{
		SeParticleManager::ms_pSE_RTTI_SINGLETON->m_usedVertices = usedVertices + vertexCount;
		baseVertex = usedVertices;
	}
	unsigned int baseIndex = 0xFFFFFFFF;
	const unsigned int usedIndices = SeParticleManager::ms_pSE_RTTI_SINGLETON->m_usedIndices;
	if (usedIndices + indexCount < SeParticleManager::ms_pSE_RTTI_SINGLETON->m_indexCapacity)
	{
		baseIndex = usedIndices;
		SeParticleManager::ms_pSE_RTTI_SINGLETON->m_usedIndices = usedIndices + indexCount;
	}
	if (baseVertex > vertexStream.Get()->m_vertexCount || baseIndex > indexStream.Get()->m_indexCount)
	{
		drawInfo->Clear();
		if (baseVertex <= vertexStream.Get()->m_vertexCount)
		{
			SeParticleManager::ms_pSE_RTTI_SINGLETON->ReleaseVertices(context, vertexCount);
		}
		if (baseIndex <= indexStream.Get()->m_indexCount)
		{
			SeParticleManager::ms_pSE_RTTI_SINGLETON->ReleaseIndices(context, indexCount);
		}
		return 0;
	}
	unsigned int drawn = 0;
	unsigned int skipped = 0;
	SlVertexStreamLockResult vertexLock = { vertexStream.Get()->m_stride, 0 };
	// Not in the original: the frame's first vertices take new memory. The two primitives take turns, which keeps them apart
	// only while the GPU is less than two frames behind; further behind, it drew this frame's particles with the older
	// frame's camera and constants (the menu's worlds white for a frame).
	vertexStream.Get()->m_platform.Lock(context, vertexLock.stride * baseVertex, vertexLock.stride * vertexCount, &vertexLock,
		baseVertex == 0 && count != 0);
	SlIndexStreamLockResult indexLock = { indexStream.Get()->m_indexSize, 0 };
	indexStream.Get()->m_platform.Lock(context, baseIndex * 2, indexCount * 2, &indexLock, baseIndex == 0 && count != 0);
	const SlParticleStyleParams& style = container->m_pStyle->m_params;
	int rotated;
	if (style.m_rotOffsetX == 0.0f && style.m_rotOffsetY == 0.0f)
	{
		rotated = 0;
	}
	else
	{
		rotated = 1;
	}
	const SlVec rotationX = SlVec::Splat(-style.m_rotOffsetX);
	const SlVec rotationY = SlVec::Splat(style.m_rotOffsetY);
	const SlVec alphaScale = SplatW(SlVec(m_colourMul) * renderParams->m_colourMul);
	const SlVec alphaOffset = SplatW(SlVec(m_colourAdd) + renderParams->m_colourAdd);
	SeParticleVertex* const vertices = static_cast<SeParticleVertex*>(vertexLock.data);
	unsigned short* const indices = static_cast<unsigned short*>(indexLock.data);
	if (vertices != 0 && indices != 0)
	{
		const SlVector4* const positions = buffer.m_streams[1];
		const SlVector4* const velocities = buffer.m_streams[2];
		const SlVector4* const colourMuls = buffer.m_streams[3];
		const SlVector4* const colours = buffer.m_streams[4];
		const SlVector4* const rects = buffer.m_streams[7];
		const SlVector4* const sides = buffer.m_streams[8];
		const SlVector4* const ups = buffer.m_streams[9];
		const SlVec scale255 = SlVec::Splat(255.0f);
		// (not in the original: the particles are stepped on each display frame, SeParticleManager_Frame, so they are
		// already where the frame is)
		if (buffer.m_count != count)
		{
			vertexStream.Get()->m_platform.Unlock(context);
			indexStream.Get()->m_platform.Unlock(context);
			drawInfo->Clear();
			SeParticleManager::ms_pSE_RTTI_SINGLETON->ReleaseVertices(context, vertexCount);
			SeParticleManager::ms_pSE_RTTI_SINGLETON->ReleaseIndices(context, indexCount);
			return 0;
		}
		for (unsigned int i = 0; i < count; ++i)
		{
			const SlVec colour = SlVec(colourMuls[i]) * colours[i] * scale255;
			const float alpha = (SplatW(colour) * alphaScale + alphaOffset).X();
			if (alpha < SlVec::Splat(1.0f).X())
			{
				++skipped;
				continue;
			}
			const SlVec side(sides[i]);
			const SlVec up(ups[i]);
			SlVector4 corner0 = up - side;
			SlVector4 corner1 = side + up;
			SlVector4 corner2 = SlVec(g_SlVector4_Zero) - side - up;
			SlVector4 corner3 = side - up;
			if (rotated != 0)
			{
				const SlVec offset = rotationX * side + rotationY * up;
				corner0 = offset + SlVec(corner0);
				corner1 = SlVec(corner1) + offset;
				corner2 = SlVec(corner2) + offset;
				corner3 = SlVec(corner3) + offset;
			}
			const SlVector4 position = positions[i];
			const unsigned short first = static_cast<unsigned short>(static_cast<unsigned short>(drawn) * 4);
			const unsigned short second = static_cast<unsigned short>(first + 1);
			const unsigned short third = static_cast<unsigned short>(first + 2);
			const SlVector4 rect = rects[i];
			const unsigned short fourth = static_cast<unsigned short>(first + 3);
			const SlVector4 velocity = velocities[i];
			const SlVector4 colourValue = colour;
			const unsigned short velocityX = half(velocity.X()).m_bits;
			const unsigned short velocityY = half(velocity.Y()).m_bits;
			const unsigned short velocityZ = half(velocity.Z()).m_bits;
			const unsigned short u0 = half(rect.X()).m_bits;
			const unsigned short u1 = half(rect.Z() + rect.X()).m_bits;
			const unsigned short v0 = half(rect.Y()).m_bits;
			const unsigned short v1 = half(rect.W() + rect.Y()).m_bits;
			SlColour<0, 1, 2, 3> rgba;
			rgba.m_v[2] = static_cast<unsigned char>(static_cast<int>(colourValue.Z()));
			rgba.m_v[3] = static_cast<unsigned char>(static_cast<int>(colourValue.W()));
			rgba.m_v[0] = static_cast<unsigned char>(static_cast<int>(colourValue.X()));
			rgba.m_v[1] = static_cast<unsigned char>(static_cast<int>(colourValue.Y()));
			const float x = position.X();
			const float y = position.Y();
			const float z = position.Z();
			vertices[first].Set(x, y, z, rgba.m_packed, u0, v0, corner0, velocityX, velocityY, velocityZ, 2);
			vertices[second].Set(x, y, z, rgba.m_packed, u1, v0, corner1, velocityX, velocityY, velocityZ, 3);
			vertices[third].Set(x, y, z, rgba.m_packed, u0, v1, corner2, velocityX, velocityY, velocityZ, 0);
			vertices[fourth].Set(x, y, z, rgba.m_packed, u1, v1, corner3, velocityX, velocityY, velocityZ, 1);
			unsigned short* const quad = indices + static_cast<unsigned short>(drawn) * 6;
			++drawn;
			quad[0] = second;
			quad[1] = first;
			quad[2] = third;
			quad[3] = second;
			quad[4] = third;
			quad[5] = fourth;
		}
		vertexStream.Get()->m_platform.Unlock(context);
		indexStream.Get()->m_platform.Unlock(context);
		drawInfo->m_baseVertex = baseVertex;
		drawInfo->m_baseIndex = baseIndex;
		drawInfo->m_vertexCount = static_cast<int>(drawn * 4);
		drawInfo->m_indexCount = drawn * 6;
	}
	SeParticleManager::ms_pSE_RTTI_SINGLETON->ReleaseVertices(context, skipped * 4);
	SeParticleManager::ms_pSE_RTTI_SINGLETON->ReleaseIndices(context, skipped * 6);
	if (drawn == 0)
	{
		return 0;
	}
	return 1;
}

// One particle container drawn as billboards: nothing for a node being deleted or without a
// definition, a container without a style or render parameters, or a context without a window;
// without the particle manager's material only "No material to draw with" is reported. The
// manager's primitive for this frame (held counted) gets the container's vertices when the draw
// info has none yet; with vertices the draw info is set up, the material's constants set and the
// container submitted.
void SeInstanceParticleSystemNode::DrawBillboards(SlRenderContext& context, SlParticleContainer* container, unsigned int flags, SeParticleSystemDrawInfo* drawInfo)
{
	if (container == 0 || drawInfo == 0 || GetDefinitionPtr() == 0)
	{
		return;
	}
	SlParticleStyle* const style = container->m_pStyle;
	if (style == 0)
	{
		return;
	}
	SeParticleStyleRenderParams* const renderParams = style->m_pRenderParams;
	if (renderParams == 0)
	{
		return;
	}
	SeParticleManager* const manager = SeParticleManager::ms_pSE_RTTI_SINGLETON;
	SlMaterial2* const material = manager->m_material.Get();
	if (material == 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeParticleSystem.cpp", 1885);
		SlDebugPrintf(SlDebugLevel_Error, "SeInstanceParticleSystemNode::Draw() No material to draw with");
		return;
	}
	SeWindowNode* const window = context.m_pWindow;
	if (window == 0)
	{
		return;
	}
	SlResPtr<SlPrimitive> primitive = manager->GetCurrentPrimitive(context);
	if (primitive.Get() != 0)
	{
		if (drawInfo->m_vertexCount == -1 && !SetRenderVertexData(context, primitive, container, renderParams, drawInfo))
		{
			return;
		}
		if (drawInfo->m_vertexCount > 0)
		{
			SetupParticleDrawInfo(context, window, drawInfo, renderParams);
			SetMaterialConstants(context, window, style, renderParams, material, flags, this, m_colourAdd, m_colourMul);
			SubmitDraw(context, primitive, material, drawInfo);
		}
	}
}

void SeInstanceParticleSystemNode::RenderSystem()
{
	SeInstanceParticleSystemNode::OnRender();
}

// a style's vertex declaration changed: every draw info drops its textures
void SeInstanceParticleSystemNode::OnStyleVertexDeclChanged(SeDefinitionParticleStyleNode*)
{
	for (unsigned int i = 0; i < m_drawInfos.m_count; ++i)
	{
		SeParticleSystemDrawInfo& info = m_drawInfos.m_pItems[i];
		info.m_texture.Reset();
		info.m_texture2.Reset();
	}
}

// Drawing the system: nothing when the node's render is disabled. Otherwise
// the particle material's first constant buffer takes the world-view and world-view-projection
// matrices, then, holding the system's semaphore, the billboards of each container whose read buffer
// (the one not being written) has particles are drawn, one draw info per container.
void SeInstanceParticleSystemNode::Draw(SlRenderContext& context, unsigned int flags)
{
	// Not from the original game: the system's rendering flag is not asked, as it is the main thread's. The ticks after
	// this frame may have switched the system off already (a camera cut), and it was missing from the last frame
	// before. The scene task's layer mask says the same in order with the frames (SeGraphNode::OnDeactivateRender); the
	// node's own flag counts only until the graph has acted on it.
	const unsigned int hidden = SeNodeBaseFlag_DisableThisRender | SeNodeBaseFlag_RenderActive;
	if ((m_nodeFlags & hidden) == hidden || m_pSystem == 0)
	{
		return;
	}
	SlMaterial2* const material = SeParticleManager::ms_pSE_RTTI_SINGLETON->m_material.Get();
	if (material != 0 && material->m_pConstantBuffers[0] != 0)
	{
		SlConstantBuffer* const buffer = material->m_pConstantBuffers[0];
		float* const data = buffer->Lock(context);
		if (data != 0)
		{
			SlMatrix4_StoreTransposed(data, context.m_worldView);
			SlMatrix4_StoreTransposed(data + 16, context.m_worldViewProjection);
			material->UnlockConstants(0);
		}
	}
	m_pSystem->m_semaphore.Wait();
	const unsigned int count = m_pSystem->m_containers.m_uCount;
	for (unsigned int i = 0; i < count; ++i)
	{
		SlParticleContainer* const container = static_cast<SlParticleContainer*>(m_pSystem->m_containers.m_ppData[i]);
		const SlParticleContainerBuffer& buffer = container->m_buffers[g_SlParticle_BufferIndex.Get() ^ 1];
		if (i < m_drawInfos.m_count && buffer.m_count != 0 && buffer.m_streams[0] != 0)
		{
			DrawBillboards(context, container, flags, GetDrawInfo(context, i));
		}
	}
	m_pSystem->m_semaphore.Signal();
}

// `count` draw infos: new ones constructed, the ones past it destroyed
void SeParticleDrawInfoArray::Resize(unsigned int count)
{
	if (count > m_capacity)
	{
		Reserve(count);
		if (count > m_capacity)
		{
			return;
		}
	}
	if (m_count < count)
	{
		for (unsigned int i = m_count; i < count; ++i)
		{
			new (&m_pItems[i]) SeParticleSystemDrawInfo();
		}
	}
	else
	{
		for (unsigned int i = count; i < m_count; ++i)
		{
			m_pItems[i].~SeParticleSystemDrawInfo();
		}
	}
	m_count = count;
}

// the scene manager's run of the node's task: drawn with the node's world matrix (the identity
// for a world space system, or one without a definition); a node in a bad state only says so
void SeInstanceParticleSystemNode::OnSceneManager_Task(SlRenderContext& context, const SlSimdMath::SlMatrix4& world, unsigned int flags)
{
	if ((m_nodeFlags & (SeNodeBaseFlag_Suspended | SeNodeBaseFlag_InLimbo | SeNodeBaseFlag_ReadyForDeletion | SeNodeBaseFlag_NeedsToBeResolved)) != 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeParticleSystem.cpp", 663);
		const char* name = GetName();
		SlDebugPrintf(SlDebugLevel_Warning, "SeInstanceParticleSystemNode::OnSceneManager_Task() Attempted to draw Node in Bad State (%s)", name);
		return;
	}
	const SlSimdMath::SlMatrix4* matrix = &world;
	if (GetDefinitionPtr() == 0
		|| (static_cast<SeDefinitionParticleSystemNode*>(m_pDefinition.Get())->m_flags & SeDefinitionParticleSystemNode::kSystemFlag_WorldSpace) != 0)
	{
		matrix = &g_SlMatrix4_Identity;  // the shared identity is a float[16]
	}
	SlModelLibrary::SetWorldMatrix(context, *matrix);
	Draw(context, flags);
}

// after the frame is drawn every draw info is cleared, and the array follows the system's
// container count again (unless the node is being deleted or not set up)
void SeInstanceParticleSystemNode::OnRenderingComplete(SlRenderContext&)
{
	for (unsigned int i = 0; i < m_drawInfos.m_count; ++i)
	{
		m_drawInfos.m_pItems[i].Clear();
	}
	if ((m_nodeFlags & (SeNodeBaseFlag_Suspended | SeNodeBaseFlag_InLimbo | SeNodeBaseFlag_ReadyForDeletion)) == 0 && m_pSystem != 0)
	{
		m_drawInfos.Resize(m_pSystem->m_containers.m_uCount);
	}
}
