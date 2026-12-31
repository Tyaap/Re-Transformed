#include "SeCore/Common/SeRTTI.h"
#include "SeParticleEmitter.h"
#include "SeCore/Common/SePtrBase.h"
#include "SlParticle/Common/SlParticleEmitter.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeCore/Common/SeApp.h"
#include "SeParticleStyle.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeParticleManager.h"
#include "SlParticle/Common/SePointerArray.h"
#include "SlParticle/Common/SlParticleSystem.h"
#include "SeParticleSystem_Attributes.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SlParticle/Common/SlParticleAllocator.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SlParticle/Common/SlParticleContainer.h"
#include "SlParticle/Common/SlParticleStyle.h"
#include "SeParticleSystem.h"
#include "SlCore/Common/SlMutex.h"
#include "SlMaths/Common/SlVector4.h"
#include "SeParticleAffector.h"
#include "SeParticleAffectorNode.inl"
#include "SlRender/Common/SlInterlocked.h"
#include "SlParticle/Common/SlParticleAffectorClasses.h"
#include "SlParticle/Common/SlInterlockedS32.h"
#include "SlParticle/Common/SlParticle.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlCore/Common/SlDebug.h"
#include "SeAudio_Wwise/Common/SeGameResult.h"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeTickRate.h"
#include "SeCore/Common/SeInterpolation.h"
#include <xmmintrin.h>
#include <new>
#include <string.h>

namespace
{
	const unsigned int kEmitterAlignment = 16;

	const unsigned int kManager_StyleLock = 2;              // SeParticleManager::m_locks
}

// The run-time class information accessors of the node classes above: GetManager returns the manager the
// class' SE_RTTI block points at (when set), GetManagerListVisible and Get/SetMetaFileSerialise read or
// write words of the block, and GetSE_RTTI returns the block itself. The blocks are statics; each is
// declared extern below. The g_<Class>_RTTI names are descriptive. The member names of the two node
// classes and of the parameter blocks are the attribute names their OnRegisterAttributes register
// (SeParticleEmitter_Attributes.cpp); guessed: SePointerArray, SlParticleEmitterSpawnParams /
// TimingParams as type names, the library functions' names (AddToSystem, RemoveFromOwnerSystem, Instance,
// RegisterParticleStyle, FindAndFixupSpawnEventEmitter, SetPreviousWorld, AddChangeStyleTask,
// OnEmitterSystemFound), the k* constants, kApp_ToolMode, the meaning of the instance's members and of the
// library emitter's flag bits.
SeManagerBase* SeDefinitionParticleEmitterNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeDefinitionParticleEmitterNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionParticleEmitterNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionParticleEmitterNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// Removing the emitter definition from the project clears its style pointer.
void SeDefinitionParticleEmitterNode::OnRemoveFromProject()
{
	m_style = 0;
}

// The multipliers start at one, the channels at none (-1), the previous world matrix at the
// identity; 0xADADADAD marks words nothing sets.
SeInstanceParticleEmitterNode::SeInstanceParticleEmitterNode()
{
	using namespace SlSimdMath;
	SlVec(cOne).Store(m_scaleMul);
	m_fLifeMul = 1.0f;
	m_fOffsetU = 0.0f;
	SlVec(cOne).Store(m_colourMul);
	m_fOffsetV = 0.0f;
	SlVec(cOne).Store(m_velocityMul);
	m_pad19C = 0xADADADAD;
	m_iSpawnRateChannel = -1;
	m_iSpawnSpeedChannel = -1;
	m_pad1A8 = 0xADADADAD;
	m_pad1AC = 0xADADADAD;
	m_fSpawnRateModifier = 1.0f;
	m_iSpawnRateFlag = 0;
	m_fNoiseOffset = 0.0f;
	m_unknown208 = 0;
	// (the system node pointer is cleared once more, through a checked assignment)
	m_pSystemNode = 0;
	SlVec(cXAxis).Store(m_previousWorld.row[0]);
	SlVec(cYAxis).Store(m_previousWorld.row[1]);
	SlVec(cZAxis).Store(m_previousWorld.row[2]);
	SlVec(cWAxis).Store(m_previousWorld.row[3]);
}

SE_RTTI* SeInstanceParticleEmitterNode::GetSE_RTTI() const
{
	return &SeInstanceParticleEmitterNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceParticleEmitterNode::GetSE_RTTIPtr() const
{
	return &SeInstanceParticleEmitterNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceParticleEmitterNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeInstanceParticleEmitterNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceParticleEmitterNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceParticleEmitterNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeDefinitionParticleEmitterNode::GetSE_RTTI() const
{
	return &SeDefinitionParticleEmitterNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionParticleEmitterNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionParticleEmitterNode::m_SE_RTTI;
}

// 0x0051F460 folded into SeInstanceParticleAffectorNode::RemoveFromGraph on PC (identical code)
long SeInstanceParticleEmitterNode::RemoveFromGraph(unsigned int deleting)
{
	if (deleting != 0 && InterlockedExchangeAdd(&SlParticle::ms_ParticleThreadsActive.m_value, 0) != 0)
	{
		OnStopTrigger();
		{
			SePtr<SeNodeBase> self(this);
			SeParticleManager::ms_pSE_RTTI_SINGLETON->AddDeletingNode(self);
		}
		return m_refCount.Get();
	}
	return SeGraphNode::RemoveFromGraph(deleting);
}

SeInstanceParticleEmitterNode::~SeInstanceParticleEmitterNode()
{
}

SeOnGameResult SeInstanceParticleEmitterNode::OnGameStart(unsigned int restart)
{
	if (restart == 0 && m_pEmitter != 0)
	{
		m_pEmitter->ResetTimingVariables();
	}
	SeOnGameResult result;
	result.m_flags = SeOnGameResult::Ok;
	return result;
}

int SeInstanceParticleEmitterNode::OnReset()
{
	if (m_pEmitter != 0)
	{
		m_pEmitter->ResetTimingVariables();
	}
	return SeInstanceTransformNode::OnReset();
}

namespace
{
	// Not in the original (uncapped, the particles stepped on each display frame): the world space emitters that
	// moved, blended to the frame's time as the systems and the cars are, so they spawn where the car is drawn
	SeInterpolation::Set g_SeParticleEmitter_Interpolation;

	void SeParticleEmitter_SendFrameWorld(void* key, const float* world, void*)
	{
		SlInstanceParticleEmitter* const emitter = static_cast<SeInstanceParticleEmitterNode*>(key)->m_pEmitter;
		if (emitter != 0)
		{
			memcpy(&emitter->m_world.row[0].X(), world, 16 * sizeof(float));
		}
	}
}

// the library emitters of the world space systems that moved, at the frame's time (SeParticleManager_Frame)
void SeParticleEmitter_InterpolateFrame(unsigned int tick, float alpha)
{
	g_SeParticleEmitter_Interpolation.Emit(tick, alpha, &SeParticleEmitter_SendFrameWorld, 0);
}

// any graph node: a no-op unless it is an emitter that moved (SeWindowManager_SnapTree, a teleport)
void SeParticleEmitter_SnapInterpolationKey(void* key)
{
	if (g_SeParticleEmitter_Interpolation.Count() != 0)
	{
		SeTickRate::g_statSnapNodes += g_SeParticleEmitter_Interpolation.Snap(key, SeTickRate::g_simTick);
	}
}

void SeInstanceParticleEmitterNode::OnRemovedFromGraph()
{
	g_SeParticleEmitter_Interpolation.Remove(this);
	SeGraphNode::OnRemovedFromGraph();
	if (m_pEmitter != 0)
	{
		m_pEmitter->RemoveFromOwnerSystem();
	}
}

void SeInstanceParticleEmitterNode::OnDelete()
{
	g_SeParticleEmitter_Interpolation.Remove(this);
	if (m_pEmitter != 0)
	{
		m_pEmitter->RemoveFromOwnerSystem();
		m_pEmitter->RemoveFromOwnerSystem();
		if (m_pEmitter != 0)
		{
			SlInstanceParticleEmitter* const emitter = m_pEmitter;
			emitter->~SlInstanceParticleEmitter();
			g_SlParticleAllocator.m_pFree(emitter);
		}
		m_pEmitter = 0;
	}
	SeInstanceNode::OnDelete();
}

// A library emitter's defaults: the identity transform, zero spawn vectors and shape (radial and
// polar sizes and the emitter velocity scale 1), the timing defaults (flags 1, rate, duration and
// delay 1, NumSpawns -1), no style and no system.
SlDefinitionParticleEmitter::SlDefinitionParticleEmitter()
{
	m_pBurstShape = 0;
	m_unknownEC = 0;
	m_unknownF0 = 0;
	SlSimdMath::SlVec(1.0f, 0.0f, 0.0f, 0.0f).Store(m_transform.row[0]);
	SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(m_transform.row[1]);
	SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f).Store(m_transform.row[2]);
	SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f).Store(m_transform.row[3]);
	if (m_pSystem != 0)
	{
		m_pSystem = 0;
	}
	m_padFC = 0xADADADAD;
}

void SeInstanceParticleEmitterNode::OnTrigger()
{
	if (m_pEmitter != 0)
	{
		m_pEmitter->Trigger();
	}
}

// room for more pointers: the array grows by its step into a cleared, 16-aligned block
// from the particle allocator and the old one is freed; 0 when there is no step or no memory
int SePointerArray::Add_grow()
{
	if (m_uGrowBy == 0)
	{
		return 0;
	}
	const unsigned int capacity = m_uCapacity + m_uGrowBy;
	void** const data = static_cast<void**>(g_SlParticleAllocator.m_pAllocLow(capacity * sizeof(void*), 16));
	if (data == 0)
	{
		return 0;
	}
	memset(data, 0, capacity * sizeof(void*));
	if (m_ppData != 0)
	{
		memcpy(data, m_ppData, m_uCapacity * sizeof(void*));
		if (m_ppData != 0)
		{
			g_SlParticleAllocator.m_pFree(m_ppData);
		}
	}
	m_ppData = data;
	m_uCapacity = capacity;
	return 1;
}

int SeDefinitionParticleEmitterNode::OnScheduledForDeletion()
{
	m_style = 0;
	return SeDefinitionTransformNode::OnScheduledForDeletion();
}

// Copies the settings into the library emitter and, when the style changed, queues the change
// with the particle manager (which applies it under its lock).
void SeDefinitionParticleEmitterNode::ReflectAttributeChanges()
{
	if (m_pEmitter == 0)
	{
		return;
	}
	m_pEmitter->m_spawnParams = m_spawnParams;
	m_pEmitter->m_timingParams = m_timingParams;
	SeDefinitionParticleStyleNode* const style = m_style;
	if (style != 0 && m_pEmitter->m_pStyle != style->m_pStyle)
	{
		SeParticleManager::ms_pSE_RTTI_SINGLETON->AddChangeStyleTask(m_pSystemNode, this, style->m_pStyle);
		if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
		{
			m_styleName = style->GetName();
			m_uStyleHash = HashName(style->GetName(), kFnvOffsetBasis);
		}
	}
}

// Finds the particle system instance above and puts the library emitter instance in its library
// system: made from the definition's library emitter the first time, re-joined after it left.
// Answers whether the system and the emitter are both there.
int SeInstanceParticleEmitterNode::FindAndAddToSystem()
{
	int added = 0;
	SeGraphNode* const system = FindAncestorThatDerivesFrom(SeInstanceParticleSystemNode::m_SE_RTTI);
	m_pSystemNode = system;
	SeDefinitionParticleEmitterNode* const definition =
		(m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0 ? 0 : static_cast<SeDefinitionParticleEmitterNode*>(m_pDefinition.Get());
	SlInstanceParticleSystem* library;
	if (m_pSystemNode == 0 || (library = static_cast<SeInstanceParticleSystemNode*>(m_pSystemNode.Get())->m_pSystem) == 0)
	{
		added = 0;
	}
	else if (m_pEmitter == 0)
	{
		if (definition != 0 && definition->m_pEmitter != 0)
		{
			SlInstanceParticleEmitter* const emitter = definition->m_pEmitter->Instance(library);
			m_pEmitter = emitter;
			added = 1;
		}
	}
	else if (m_pEmitter->m_pSystem == 0)
	{
		m_pEmitter->AddToSystem(library);
		added = 1;
	}
	if (m_pSystemNode != 0)
	{
		SeParticleManager::ms_pSE_RTTI_SINGLETON->OnEmitterSystemFound(m_pSystemNode);
	}
	return added != 0 && m_pSystemNode != 0 && m_pEmitter != 0;
}

// Copies the multipliers that no animation channel drives into the library emitter.
void SeInstanceParticleEmitterNode::ReflectAttributeChanges()
{
	if (m_pEmitter == 0)
	{
		return;
	}
	m_pEmitter->m_bOn = m_nodeBits.m_enableUpdate & m_nodeBits.m_enabled;
	m_fSpawnRateModifier = m_fSpawnRateModifier > 0.0f ? m_fSpawnRateModifier : 0.0f;
	if (m_iSpawnRateChannel == -1)
	{
		m_pEmitter->m_fSpawnRateModifier = m_fSpawnRateModifier;
		m_pEmitter->m_bRateAsIs = m_iSpawnRateFlag;
	}
	if (m_iSpawnSpeedChannel == -1)
	{
		m_pEmitter->m_scaleMul = m_scaleMul;
		m_pEmitter->m_colourMul = m_colourMul;
		m_pEmitter->m_velocityMul = m_velocityMul;
		m_pEmitter->m_fLifeMul = m_fLifeMul;
		m_pEmitter->m_fOffsetU = m_fOffsetU;
		m_pEmitter->m_fOffsetV = m_fOffsetV;
		m_pEmitter->m_padCC = m_pad19C;
		m_pEmitter->m_fNoiseOffset = m_fNoiseOffset;
	}
	else
	{
		m_pEmitter->m_fLifeMul = m_fLifeMul;
		m_pEmitter->m_colourMul = m_colourMul;
		m_pEmitter->m_scaleMul = m_scaleMul;
		m_pEmitter->m_fNoiseOffset = m_fNoiseOffset;
	}
}

// The library emitter's world matrix: the node's world matrix when the system simulates in world
// space, its local matrix when the system is the direct parent and nothing animates the node, and
// otherwise the world matrix taken into the system's space (as SeInstanceParticleAffectorNode
// does). Then the channel-driven values.
void SeInstanceParticleEmitterNode::OnUpdatedWorldMatrix()
{
	using namespace SlSimdMath;
	const SeGraphNode* const system = m_pSystemNode;
	if (m_pEmitter != 0 && system != 0)
	{
		SlMatrix4& out = m_pEmitter->m_world;
		// the emitter's system node is a particle system instance
		const SeDefinitionParticleSystemNode* const systemDefinition =
			static_cast<const SeDefinitionParticleSystemNode*>(static_cast<const SeInstanceNode*>(system)->m_pDefinition.Get());
		if ((system->m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0 && systemDefinition != 0 &&
			(systemDefinition->m_flags & SeDefinitionParticleSystemNode::kSystemFlag_WorldSpace) != 0)
		{
			CopyMatrix(out, m_world);
			CopyMatrix(m_pEmitter->m_previousWorld, m_previousWorld);
			if (g_SeParticle_FrameSim != 0)
			{
				g_SeParticleEmitter_Interpolation.Record(this, &m_world.row[0].X(), SeTickRate::g_simTick);
			}
		}
		else if (GetParent().Get() == m_pSystemNode && m_pAnimator == 0)
		{
			CopyMatrix(out, m_local);
			m_pEmitter->SetPreviousWorld(m_previousWorld);
		}
		else
		{
			// the system's frame: x normalised, z = x cross y (y normalised), y = z cross x
			const SlMatrix4& frame = static_cast<const SeInstanceTransformNode*>(system)->m_world;
			const SlVec x = Normalise3(SlVec(frame.row[0]));
			const SlVec y = Normalise3(SlVec(frame.row[1]));
			const SlVec position(frame.row[3]);
			const SlVec z = Cross3(x, y);
			const SlVec u = Cross3(z, x);
			// the adjugate rows over the determinant, and the translation taken back
			const SlVec c0 = Cross3(u, z);
			const SlVec c1 = Cross3(z, x);
			const SlVec c2 = Cross3(x, u);
			const SlVec inv = Recip(SplatX(Dot3(c0, x)));
			__m128 t0 = c0.m, t1 = c1.m, t2 = c2.m, t3 = position.m;
			_MM_TRANSPOSE4_PS(t0, t1, t2, t3);
			__declspec(align(64)) SlMatrix4R inverse;
			(inv * SlVec(t0)).Store(inverse.row[0]);
			inverse.row[0].w = 0.0f;
			(SlVec(t1) * inv).Store(inverse.row[1]);
			inverse.row[1].w = 0.0f;
			(SlVec(t2) * inv).Store(inverse.row[2]);
			inverse.row[2].w = 0.0f;
			Xor((SplatY(position) * SlVec(t1) + SplatX(position) * SlVec(t0) + SplatZ(position) * SlVec(t2)) * inv, SignMask()).Store(inverse.row[3]);
			inverse.row[3].w = 1.0f;
			SlMatN(Transform(SlVec(m_world.row[0]), inverse.AsMatrix4()), Transform(SlVec(m_world.row[1]), inverse.AsMatrix4()),
				Transform(SlVec(m_world.row[2]), inverse.AsMatrix4()), Transform(SlVec(m_world.row[3]), inverse.AsMatrix4()))
				.Store(out);
			CopyMatrix(m_pEmitter->m_previousWorld, m_previousWorld);
		}
		CopyMatrix(m_previousWorld, m_pEmitter->m_world);
	}
	if (m_pEmitter != 0 && m_iSpawnRateChannel > -1)
	{
		SeInstanceAnimatorNode* const animator = static_cast<SeInstanceAnimatorNode*>(m_pAnimator.Get());
		if (animator != 0)
		{
			float rate = animator->GetChannelValue(m_iSpawnRateChannel);
			if (0.0 > rate)
			{
				rate = 0.0f;
			}
			m_pEmitter->m_bRateAsIs = 1;
			m_pEmitter->m_fSpawnRateModifier = m_fSpawnRateModifier * rate;
		}
		else
		{
			m_pEmitter->m_bRateAsIs = 0;
			m_pEmitter->m_fSpawnRateModifier = m_fSpawnRateModifier;
		}
	}
	if (m_pEmitter != 0 && m_iSpawnSpeedChannel > -1)
	{
		SeInstanceAnimatorNode* const animator = static_cast<SeInstanceAnimatorNode*>(m_pAnimator.Get());
		if (animator != 0)
		{
			const float speed = static_cast<float>(animator->GetChannelValue(m_iSpawnSpeedChannel) * 0.01f);
			SlVec::Splat(speed).Store(m_pEmitter->m_velocityMul);
		}
		else
		{
			SlVec(cOne).Store(m_pEmitter->m_velocityMul);
		}
	}
}

void SeInstanceParticleEmitterNode::OnAddedToGraph()
{
	SeGraphNode::OnAddedToGraph();
	FindAndAddToSystem();
}

void SePointerArray::Remove(void* item)
{
	void** const data = m_ppData;
	if (data == 0)
	{
		return;
	}
	void** const end = data + m_uCount;
	int index = 0;
	for (void** at = data; at != end; ++at, ++index)
	{
		if (*at == item)
		{
			if (index != -1)
			{
				data[index] = end[-1];
				--m_uCount;
			}
			return;
		}
	}
}

int SeDefinitionParticleEmitterNode::OnCreate()
{
	void* const memory = g_SlParticleAllocator.m_pAllocLow(sizeof(SlDefinitionParticleEmitter), kEmitterAlignment);
	m_pEmitter = new (memory) SlDefinitionParticleEmitter();
	if (m_pEmitter != 0)
	{
		m_pEmitter->Init();
		return 1;
	}
	return 0;
}

// Once the node has no parent, its library emitter leaves its system.
void SeDefinitionParticleEmitterNode::OnRemovedFromGraph()
{
	if (GetParent().Get() != 0)
	{
		return;
	}
	SlDefinitionParticleEmitter* const emitter = m_pEmitter;
	if (emitter != 0 && emitter->m_pSystem != 0)
	{
		emitter->m_pSystem->Remove(emitter);
		emitter->m_pSystem = 0;
	}
}

void SeDefinitionParticleEmitterNode::OnDelete()
{
	m_style = 0;
	// not in the original: out of the manager's queue first
	if (SeParticleManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		SeParticleManager::ms_pSE_RTTI_SINGLETON->ForgetStyleChanges(this);
	}
	if (m_pEmitter != 0)
	{
		m_pEmitter->~SlDefinitionParticleEmitter();
		if (m_pEmitter != 0)
		{
			g_SlParticleAllocator.m_pFree(m_pEmitter);
		}
		m_pEmitter = 0;
	}
	SeDefinitionNode::OnDelete();
}

// The spawn parameters copied member by member (the four low flag bits one by one, then the rest
// of the flags, then the whole flags word again).
SlParticleEmitterSpawnParams& SlParticleEmitterSpawnParams::operator=(const SlParticleEmitterSpawnParams& other)
{
	m_positionAngle = other.m_positionAngle;
	m_positionAngleRandom = other.m_positionAngleRandom;
	m_velocitySpin = other.m_velocitySpin;
	m_velocitySpinRandom = other.m_velocitySpinRandom;
	m_shape = other.m_shape;
	m_flagBits.m_linkPosAndVel = other.m_flagBits.m_linkPosAndVel;
	m_flagBits.m_interFrameInterpolation = other.m_flagBits.m_interFrameInterpolation;
	m_flagBits.m_emitterVelocity = other.m_flagBits.m_emitterVelocity;
	m_flagBits.m_normaliseVelocity = other.m_flagBits.m_normaliseVelocity;
	m_flagBits.m_reservedBits = other.m_flagBits.m_reservedBits;
	m_flags = other.m_flags;
	m_radiusA = other.m_radiusA;
	m_radiusB = other.m_radiusB;
	m_radialStart = other.m_radialStart;
	m_radialSize = other.m_radialSize;
	m_polarStart = other.m_polarStart;
	m_polarSize = other.m_polarSize;
	m_emitterVelocityMul = other.m_emitterVelocityMul;
	m_offsetU = other.m_offsetU;
	m_offsetV = other.m_offsetV;
	m_debugFill = other.m_debugFill;
	return *this;
}

SlParticleEmitterSpawnParams::SlParticleEmitterSpawnParams()
{
	m_radiusA = 0.0f;
	m_radiusB = 0.0f;
	m_shape = Shape_Default;
	m_radialStart = 0.0f;
	m_flags = 0;
	m_radialSize = 1.0f;
	SlSimdMath::SlVec(_mm_setzero_ps()).Store(m_positionAngle);
	m_polarSize = 1.0f;
	SlSimdMath::SlVec(_mm_setzero_ps()).Store(m_positionAngleRandom);
	m_emitterVelocityMul = 1.0f;
	SlSimdMath::SlVec(_mm_setzero_ps()).Store(m_velocitySpin);
	SlSimdMath::SlVec(_mm_setzero_ps()).Store(m_velocitySpinRandom);
	m_polarStart = 0.0f;
	m_offsetU = 0.0f;
	m_offsetV = 0.0f;
	m_debugFill = 0xADADADAD;
}

// Resolved when the base is, the emitter is in its system and its style instance is ready (and
// the definition is not marked unresolvable).
int SeInstanceParticleEmitterNode::OnPostLoadResolve()
{
	int resolved = SeInstanceTransformNode::OnPostLoadResolve();
	if (m_pSystemNode == 0 || m_pEmitter == 0)
	{
		resolved &= FindAndAddToSystem();
	}
	SlMutexLock lock(SeParticleManager::ms_pSE_RTTI_SINGLETON->m_locks[kManager_StyleLock]);
	SlInstanceParticleEmitter* const emitter = m_pEmitter;
	if (emitter != 0 && emitter->m_pDefinition->m_pStyle != 0 && emitter->m_pStyle == 0)
	{
		if (emitter->m_pSystem != 0)
		{
			SlParticleContainer* const style = emitter->m_pSystem->RegisterParticleStyle(emitter->m_pDefinition->m_pStyle);
			m_pEmitter->m_pStyle = style;
		}
		else
		{
			resolved = 0;
		}
	}
	const SeNodeBase* const definition = (m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0 ? 0 : m_pDefinition.Get();
	if (definition != 0 && (definition->m_nodeFlags & SeNodeBaseFlag_NeedsToBeResolved) != 0)
	{
		resolved = 0;
	}
	if (m_pEmitter == 0 || m_pEmitter->m_pStyle == 0)
	{
		resolved = 0;
	}
	else
	{
		resolved &= m_pEmitter->m_pStyle->FindAndFixupSpawnEventEmitter();
	}
	ReflectAttributeChanges();
	return resolved != 0;
}

void SeInstanceParticleEmitterNode::SetParent(const SePtr<SeGraphNode>& parent)
{
	if (parent.Get() == GetParent().Get())
	{
		return;
	}
	ResetUnResolvedParent();
	m_pParent = parent;
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		m_pInitialParent = m_pParent;
	}
	if (m_pEmitter != 0)
	{
		m_pEmitter->RemoveFromOwnerSystem();
	}
	if (parent.Get() != 0)
	{
		FindAndAddToSystem();
	}
}

// A library emitter that is in no system yet joins the given one (whose emitter list is its first
// member).
void SlDefinitionParticleEmitter::AddToSystem(SePointerArray* system)
{
	if (m_pSystem != 0)
	{
		return;
	}
	m_pSystem = system;
	SePointerArray* const list = m_pSystem;
	if (list->m_uCount >= list->m_uCapacity && list->Add_grow() == 0)
	{
		return;
	}
	if (list->m_uCount < list->m_uCapacity)
	{
		list->m_ppData[list->m_uCount] = this;
		++list->m_uCount;
	}
}

// Resolves the style from its name hash (looking the definition up in the particle manager) and,
// in the tools, refreshes the name from the style found. Answers whether the style is known.
int SeDefinitionParticleEmitterNode::FixupPointers()
{
	int resolved = 1;
	if (m_styleName.m_pData != 0 && m_styleName.m_pData[0] != 0 && m_uStyleHash == 0)
	{
		m_uStyleHash = m_styleName.GetHash();
	}
	if (m_uStyleHash != 0 && m_style == 0)
	{
		m_style = static_cast<SeDefinitionParticleStyleNode*>(SeParticleManager::ms_pSE_RTTI_SINGLETON->FindDefinition(m_uStyleHash).Get());
		resolved = m_style != 0;
	}
	if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0 && m_style != 0)
	{
		m_styleName = m_style->GetName();
	}
	return resolved;
}

void SeDefinitionParticleEmitterNode::SetParent(const SePtr<SeGraphNode>& parent)
{
	ResetUnResolvedParent();
	m_pParent = parent;
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		m_pInitialParent = m_pParent;
	}
	SeGraphNode* const system = FindAncestorThatDerivesFrom(SeDefinitionParticleSystemNode::m_SE_RTTI);
	m_pSystemNode = system;
	if (m_pSystemNode != 0 && m_pEmitter != 0)
	{
		SlDefinitionParticleSystem* const library = static_cast<SeDefinitionParticleSystemNode*>(m_pSystemNode.Get())->m_pSystem;
		if (library != 0)
		{
			m_pEmitter->AddToSystem(&library->m_emitters);
		}
	}
}

// Resolved when the base is and the style is known.
int SeDefinitionParticleEmitterNode::OnPostLoadResolve()
{
	int resolved = SeGraphNode::OnPostLoadResolve();
	resolved &= FixupPointers();
	ReflectAttributeChanges();
	return resolved;
}

// Makes the instance node. A library emitter without a style first tries to resolve it, and in
// the tools takes the first style definition among the node's children.
SePtr<SeInstanceNode> SeDefinitionParticleEmitterNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	if (m_pEmitter == 0)
	{
		return SePtr<SeInstanceNode>();
	}
	if (m_pEmitter->m_pStyle == 0)
	{
		FixupPointers();
		if (m_style != 0)
		{
			m_pEmitter->m_pStyle = m_style->m_pStyle;
		}
	}
	if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0 && m_pEmitter->m_pStyle == 0)
	{
		for (SeGraphNode* child = m_pFirstChild;
			child != 0 && m_pEmitter->m_pStyle == 0;
			child = child->m_pNextSibling)
		{
			if (child->DerivesFrom(SeDefinitionParticleStyleNode::m_SE_RTTI))
			{
				SeDefinitionParticleStyleNode* const style = static_cast<SeDefinitionParticleStyleNode*>(child);
				m_pEmitter->m_pStyle = style->m_pStyle;
				m_styleName = child->GetName();
				unsigned int hash = kFnvOffsetBasis;
				for (const char* text = child->GetName(); *text != 0; ++text)
				{
					hash = hash * kFnvPrime ^ static_cast<int>(*text);
				}
				m_uStyleHash = hash;
				m_style = style;
			}
		}
	}
	if (m_pEmitter->m_pStyle == 0)
	{
		SlDebugPrintf(SlDebugLevel_Warning, "SeDefinitionParticleEmitterNode::Instance. Emitter Has No Style (%s) - looking for ( %08x ). Loading From File?",
			GetName(), m_uStyleHash);
	}
	ReflectAttributeChanges();
	SePtr<SeInstanceParticleEmitterNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceParticleEmitterNode>(this, name);
	}
	else
	{
		instance = SeCreateNode<SeInstanceParticleEmitterNode>(this, GetName(), m_uid);
	}
	InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	InstanceData(instance.Get());
	instance->m_iSpawnRateChannel = m_iSpawnRateChannel;
	instance->m_iSpawnSpeedChannel = m_iSpawnSpeedChannel;
	instance->m_pad1A8 = m_pad178;
	instance->m_pad1AC = m_pad17C;
	return SePtr<SeInstanceNode>(instance.Get());
}
