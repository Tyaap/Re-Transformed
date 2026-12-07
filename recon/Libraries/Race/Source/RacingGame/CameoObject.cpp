#include "Libraries/Race/Source/RacingGame/CameoObject.h"
#include "CameoBehaviourBase.h"

#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Event_Node.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"

#include "Libraries/Race/Source/StateMachine.h"
#include "Libraries/WeaponPodManager/Common/Source/WeaponPodNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeGraphNodeVisit.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SlCore/Common/SlColourf.h"
#include <math.h>
#include "Libraries/Race/Source/CameoObjectManager.h"
#include "SeUtils/Common/SeSpline.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeApp.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeManagerBase.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlAeroplane.h"
#include <float.h>
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SeInstanceEntityNode;
class SeMenu;

// A cameo object runs a state machine of behaviours (its current behaviour is a member of it). The behaviour
// table (eight entries of name, behaviour type and state id) maps a behaviour type to the state the machine
// is asked to go to. The objects it drops are kept in a list and are taken out of the scene graph
// (RemoveFromGraph, with 1) when cleaned up; stopping the game also restores one field from another and
// sets a flag to 2. A transform node keeps its animator in a member.
struct CameoBehaviourEntry
{
	const char* m_name;
	unsigned int m_type;
	StateID m_state;
};
CameoBehaviourEntry g_CameoBehaviours[8] = {
	{ "StaticFidget", CameoObjectInstanceNode::Behaviour_StaticFidget, StateID_CameoBehaviourStaticFidget },
	{ "StaticFidgetFacePlayer", CameoObjectInstanceNode::Behaviour_StaticFidgetFacePlayer, StateID_CameoBehaviourStaticFidgetFacePlayer },
	{ "AnimatedHazard", CameoObjectInstanceNode::Behaviour_AnimatedHazard, StateID_CameoBehaviourAnimatedHazard },
	{ "AnimatedDropper", CameoObjectInstanceNode::Behaviour_AnimatedDropper, StateID_CameoBehaviourDropper },
	{ "AnimatedDropperFollowTrack", CameoObjectInstanceNode::Behaviour_AnimatedDropperFollowTrack, StateID_CameoBehaviourDropperFollowTrack },
	{ "AttackerFollowTrack", CameoObjectInstanceNode::Behaviour_AttackerFollowTrack, StateID_CameoBehaviourAttackerFollowTrack },
	{ "AttackStatic", CameoObjectInstanceNode::Behaviour_AttackStatic, StateID_CameoBehaviourAttackerStatic },
	{ "Flagman", CameoObjectInstanceNode::Behaviour_Flagman, StateID_CameoBehaviourFlagman }
};              // 0x00B62AF8 (descriptive name)

namespace
{
	// Guessed: the names but Stopped. The cameo's game state, in m_gameState: Start runs Init on the next
	// update, Running runs the state machine.
	enum
	{
		kGameState_Start = 0,
		kGameState_Running = 1,
		kGameState_Stopped = 2
	};

	const unsigned int kAlignFlag_SplineFrame = 0x40;

	const unsigned int kCameo_MaxDropItems = 0x20;
}

// AlignToDir / AlignCameoToSpline: the rotation rows of a matrix facing along a direction:
// forward (row 2) the normalised direction, side (row 0) up x forward and up (row 1) forward x
// side, both normalised; when the direction is (within 1e-7) parallel to the up vector the
// fallback up is used, and when either cross product is too short (squared length 1e-5) the
// rows are the identity's. The translation row is not touched. The two have the same code; the
// normalisations are the SIMD ones.
// SetSplinePosition places the cameo on its spline at a distance: only the position
// when not aligning; otherwise either the spline frame (flag 0x40 of its flags; also into the
// initial transform in edit mode) or a frame turned to the spline tangent with the
// world up (0, 1, 0) (fallback (1, 0, 0)). Each change marks the transform (bit 2, and the node dirty bit).
// OnReset stops the sounds of the object audio, goes back to the start behaviour, notes the current
// behaviour in the shared state, restores its flags and resets the transform. OnUpdate (while not disabled,
// 0x4000, and the cameo manager runs) initialises the object in state 0 and updates the state machine
// in state 1. OnGameStart creates the drop items and goes to state 0.
void AlignToDir(const SlSimdMath::SlVector4& direction, const SlSimdMath::SlVector4& up, const SlSimdMath::SlVector4& fallback, SlSimdMath::SlMatrix4& out)
{
	using namespace SlSimdMath;
	const SlVec forward = Normalise3(SlVec(direction));
	SlVec u(up);
	if (0.9999999f < fabsf(Dot3(u, forward).X()))
	{
		u = SlVec(fallback);
	}
	const SlVec side = Cross3(u, forward);
	if (LengthSq3(side).X() > 1e-05f)
	{
		const SlVec s = Normalise3(side);
		const SlVec v = Cross3(forward, s);
		if (LengthSq3(v).X() > 1e-05f)
		{
			s.Store(out.row[0]);
			Normalise3(v).Store(out.row[1]);
			forward.Store(out.row[2]);
			return;
		}
	}
	SlVec(g_SlVector4_XAxis).Store(out.row[0]);
	SlVec(g_SlVector4_YAxis).Store(out.row[1]);
	SlVec(g_SlVector4_ZAxis).Store(out.row[2]);
}

CameoObjectDefinitionNode::CameoObjectDefinitionNode()
{
}

SE_RTTI* CameoObjectDefinitionNode::GetSE_RTTI() const
{
	return &CameoObjectDefinitionNode::m_SE_RTTI;
}

SE_RTTI* CameoObjectDefinitionNode::GetSE_RTTIPtr() const
{
	return &CameoObjectDefinitionNode::m_SE_RTTI;
}

int CameoObjectDefinitionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int CameoObjectDefinitionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void CameoObjectDefinitionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

CameoObjectDefinitionNode::~CameoObjectDefinitionNode()
{
}

void CameoObjectInstanceNode::AlignCameoToSpline(const SlSimdMath::SlVector4& direction, const SlSimdMath::SlVector4& up, const SlSimdMath::SlVector4& fallback, SlSimdMath::SlMatrix4& out)
{
	using namespace SlSimdMath;
	const SlVec forward = Normalise3(SlVec(direction));
	SlVec u(up);
	if (0.9999999f < fabsf(Dot3(u, forward).X()))
	{
		u = SlVec(fallback);
	}
	const SlVec side = Cross3(u, forward);
	if (LengthSq3(side).X() > 1e-05f)
	{
		const SlVec s = Normalise3(side);
		const SlVec v = Cross3(forward, s);
		if (LengthSq3(v).X() > 1e-05f)
		{
			s.Store(out.row[0]);
			Normalise3(v).Store(out.row[1]);
			forward.Store(out.row[2]);
			return;
		}
	}
	SlVec(g_SlVector4_XAxis).Store(out.row[0]);
	SlVec(g_SlVector4_YAxis).Store(out.row[1]);
	SlVec(g_SlVector4_ZAxis).Store(out.row[2]);
}

// the fader forwards to its callback (with the same two arguments) when it has one
void CameoFader::UpdateVisibility(SeInstanceEntityNode* entity, SlColourf<0, 1, 2, 3>& colour)
{
	if (m_pBehaviour != 0)
	{
		m_pBehaviour->UpdateVisibility(entity, colour);
	}
}

SeManagerBase* CameoObjectDefinitionNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

void CameoObjectInstanceNode::GoToBehaviour(unsigned int type)
{
	for (unsigned int i = 0; i < 8; ++i)
	{
		if (g_CameoBehaviours[i].m_type == type && m_pStateMachine != 0)
		{
			m_pStateMachine->ReqGoto(g_CameoBehaviours[i].m_state);
		}
	}
}

void CameoObjectInstanceNode::CleanDropItems()
{
	if (m_dropItems.GetSize() == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < m_dropItems.GetSize(); ++i)
	{
		m_dropItems[i]->RemoveFromGraph(1);
		m_dropItems[i] = 0;
	}
	m_dropItems.m_count = 0;
}

int CameoObjectInstanceNode::OnReset()
{
	if (m_audio.Get() != 0)
	{
		SlAudio_Wwise::StopAll(m_audio->m_gameObject);
	}
	if (m_pStateMachine != 0)
	{
		GoToBehaviour(m_initialBehaviour);
	}
	if (m_pFader != 0 && m_pStateMachine != 0)
	{
		m_pFader->m_pBehaviour = static_cast<CameoBehaviourBase*>(m_pStateMachine->m_pCurrent);
	}
	m_cameoFlags = m_initialCameoFlags;
	return SeInstanceTransformNode::OnReset();
}

CameoBehaviourBase* CameoObjectInstanceNode::GetBehaviour()
{
	const StateMachine* const machine = m_pStateMachine;
	if (machine == 0)
	{
		return 0;
	}
	return static_cast<CameoBehaviourBase*>(machine->m_pCurrent);
}

SeOnGameResult CameoObjectInstanceNode::OnGameStop(unsigned int)
{
	CleanDropItems();
	m_cameoFlags = m_initialCameoFlags;
	m_gameState = kGameState_Stopped;
	SeOnGameResult result;
	result.m_flags = SeOnGameResult::Ok;
	return result;
}

int CameoObjectInstanceNode::OnCreate()
{
	const SlSimdMath::SlVec zero(0.0f, 0.0f, 0.0f, 0.0f);
	zero.Store(m_splineState[0]);
	zero.Store(m_splineState[1]);
	m_gameState = kGameState_Start;
	m_dropDefinition = SeCreateNode<WeaponPodDefinitionNode>();
	const char* ownName = GetName();
	SlStringT<char> name(ownName);
	name += "_CameoDropped";
	m_dropDefinition->SetUidName(name.AsChar(), 1);
	m_dropDefinition->m_respawnTime = FLT_MAX;
	m_cameoFlags &= 0xFF;
	m_initialCameoFlags = m_cameoFlags;
	m_dropItems.m_count = 0;
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	CameoFader* const fader = new CameoFader();
	if (fader != 0)
	{
		fader->m_pBehaviour = 0;
	}
	m_pFader = fader;
	return 1;
}

int CameoObjectInstanceNode::OnScheduledForDeletion()
{
	m_animator = static_cast<SeNodeBase*>(0);
	m_dropDefinition = static_cast<WeaponPodDefinitionNode*>(0);
	if (m_audio.Get() != 0)
	{
		SlAudio_Wwise::StopAll(m_audio->m_gameObject);
	}
	m_audio = static_cast<SeAudio_Wwise_Event_InstanceNode*>(0);
	if (m_pStateMachine != 0)
	{
		m_pStateMachine->Flush();
	}
	void* const buffer = m_animations.m_ppItems;
	if (buffer != 0 && (m_animations.m_flags & 0x20000) == 0)
	{
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(buffer, 1);
		m_animations.m_ppItems = 0;
	}
	m_animations.m_count = 0;
	m_animations.m_capacity = 0;
	m_spline = static_cast<SeInstanceSplineNode*>(0);
	m_dropMesh = static_cast<SeDefinitionNode*>(0);
	if (m_pStateMachine != 0)
	{
		delete m_pStateMachine;
		m_pStateMachine = 0;
	}
	if (m_pFader != 0)
	{
		delete m_pFader;
		m_pFader = 0;
	}
	CleanDropItems();
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

SePtr<SeNodeBase> CameoObjectInstanceNode::GetDropItem(unsigned int index)
{
	if (index < kCameo_MaxDropItems && index < m_dropItems.GetSize())
	{
		return SePtr<SeNodeBase>(static_cast<SeNodeBase*>(m_dropItems[index]));
	}
	return SePtr<SeNodeBase>();
}

// PlayAnimation: every animation of the cameo (the count, the stream nodes)
// stops (its loop count and weight cleared), then the given stream gets the blend time
// and full weight and the loop count and is triggered (OnTrigger). By index:
// the stream of that index (none past the end), when the cameo has an animator.

SeInstanceAnimationStreamNode* CameoObjectInstanceNode::PlayAnimation(SeInstanceAnimationStreamNode* stream, unsigned int loops, float blendTime)
{
	for (unsigned int i = 0; i != m_animations.GetSize(); ++i)
	{
		const SePtr<SeInstanceAnimationStreamNode> animation(static_cast<SeInstanceAnimationStreamNode*>(m_animations[i]));
		animation->m_playLooped = 0;
		animation->Stop();
		animation->m_weight = 0.0f;
	}
	if (stream == 0)
	{
		return 0;
	}
	stream->m_speed = blendTime;
	stream->m_weight = 1.0f;
	stream->OnTrigger();
	stream->m_playLooped = loops;
	return stream;
}

SeInstanceAnimationStreamNode* CameoObjectInstanceNode::PlayAnimation(unsigned int index, unsigned int loops, float blendTime)
{
	const unsigned int count = m_animations.GetSize();
	if (m_animator.Get() == 0 || count == 0)
	{
		return 0;
	}
	SePtr<SeInstanceAnimationStreamNode> stream;
	if (index < count)
	{
		stream = SePtr<SeInstanceAnimationStreamNode>(static_cast<SeInstanceAnimationStreamNode*>(m_animations[index]));
	}
	return PlayAnimation(stream.Get(), loops, blendTime);
}

float CameoObjectInstanceNode::SetSplinePosition(float distance, unsigned int align, const Se_TDataArray<float>* frameData)
{
	using namespace SlSimdMath;
	SeInstanceSplineNode* const spline = m_spline.Get();
	if (spline != 0)
	{
		if (align != 0)
		{
			if ((m_cameoFlags & kAlignFlag_SplineFrame) != 0)
			{
				SlMatrix4 frame;
				spline->GetSplineFrame(distance, frame, frameData);
				CopyMatrix(m_local, frame);
				m_bLocalChanged = 1;
				SignalDirty();
				if (SeNodeBase::ms_SystemIsInEditMode != 0)
				{
					CopyMatrix(m_initialMatrix, m_local);
				}
				return 1.0f;
			}
			SlVector4 tangent;
			const SlVec position(SlSimdMath::SlVec(spline->GetSplinePos(distance, &tangent)));
			SignalDirty();
			m_bLocalChanged = 1;
			AlignCameoToSpline(tangent, g_SlVector4_YAxis, g_SlVector4_XAxis, m_local);
			SignalDirty();
			m_bLocalChanged = 1;
			position.Store(m_local.row[3]);
		}
		else
		{
			SlVector4 tangent;
			SignalDirty();
			m_bLocalChanged = 1;
			m_local.row[3] = spline->GetSplinePos(distance, &tangent);
		}
	}
	return 1.0f;
}

// A new cameo object: spline state zero, no animator, spline, state machine, fader, audio, drop
// mesh or drop definition, no spline speed or radii, the flags above the low byte cleared (the
// initial flags keep that copy), drop scale 1.
CameoObjectInstanceNode::CameoObjectInstanceNode()
{
	const SlSimdMath::SlVec zero(0.0f, 0.0f, 0.0f, 0.0f);
	zero.Store(m_splineState[0]);
	zero.Store(m_splineState[1]);
	m_gameState = kGameState_Start;
	m_initialBehaviour = Behaviour_StaticFidgetFacePlayer;
	m_animator = static_cast<SeNodeBase*>(0);
	m_splineUid = 0;
	m_spline = static_cast<SeInstanceSplineNode*>(0);
	m_pStateMachine = 0;
	m_activateRadius = 0.0f;
	m_deActivateRadius = 0.0f;
	m_pFader = 0;
	m_spawnTime = 0.0f;
	m_splineSpeed = 0.0f;
	m_splineStartPos = 0.0f;
	m_dropMesh = static_cast<SeDefinitionNode*>(0);
	m_cameoFlags &= 0xFF;
	m_unknown1EC = 1.0f;
	m_dropMeshUid = 0;
	m_dropItems.m_count = 0;
	m_initialCameoFlags = m_cameoFlags;
	m_audio = static_cast<SeAudio_Wwise_Event_InstanceNode*>(0);
	m_minSplineSpeed = 0.0f;
	m_dropDefinition = static_cast<WeaponPodDefinitionNode*>(0);
	m_debugSplinePos = 0.0f;
	m_unknown21C = 0;
}

SE_RTTI* CameoObjectInstanceNode::GetSE_RTTI() const
{
	return &CameoObjectInstanceNode::m_SE_RTTI;
}

SE_RTTI* CameoObjectInstanceNode::GetSE_RTTIPtr() const
{
	return &CameoObjectInstanceNode::m_SE_RTTI;
}

int CameoObjectDefinitionNode::OnReset()
{
	return 1;
}

void CameoObjectDefinitionNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x0065AC90 folded on PC with SurfaceWaveSwapInstanceNode::OnCreatedObjectFromFile
int CameoObjectInstanceNode::OnCreatedObjectFromFile()
{
	OnCreate();
	return 1;
}

int CameoObjectInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int CameoObjectInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void CameoObjectInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* CameoObjectInstanceNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int CameoObjectInstanceNode::ResolveLinks()
{
	int resolved = 1;
	if (m_spline.Get() == 0 && m_splineUid != 0)
	{
		m_spline = SePtr<SeInstanceSplineNode >(SeApp::ms_pSingleton->FindNodeByUid(m_splineUid, 1, 1));
		if (m_spline.Get() == 0)
		{
			resolved = 0;
		}
	}
	if (m_dropMesh.Get() == 0 && m_dropMeshUid != 0)
	{
		m_dropMesh =
			SePtr<SeDefinitionNode >(SeApp::ms_pSingleton->FindNodeByUid(m_dropMeshUid, 1, 1));
	}
	return resolved;
}

// A cameo that starts in behaviour 2 keeps no spline; the low flags are what it resets to. Both the
// links and the base have to resolve.
int CameoObjectInstanceNode::OnPostLoadResolve()
{
	if (m_initialBehaviour == Behaviour_AnimatedDropper)
	{
		m_spline = static_cast<SeInstanceSplineNode*>(0);
	}
	m_cameoFlags &= 0xFF;
	m_initialCameoFlags = m_cameoFlags;
	const int links = ResolveLinks();
	const int base = SeInstanceTransformNode::OnPostLoadResolve();
	return base != 0 && links != 0;
}

CameoObjectInstanceNode::~CameoObjectInstanceNode()
{
	m_animator = static_cast<SeNodeBase*>(0);
	m_animations.m_count = 0;
	m_spline = static_cast<SeInstanceSplineNode*>(0);
	m_audio = static_cast<SeAudio_Wwise_Event_InstanceNode*>(0);
	m_dropMesh = static_cast<SeDefinitionNode*>(0);
	m_unknown1EC = 1.0f;
	m_dropMeshUid = 0;
	m_dropItems.m_count = 0;
	if (m_pStateMachine != 0)
	{
		delete m_pStateMachine;
	}
	m_pStateMachine = 0;
	if (m_pFader != 0)
	{
		delete m_pFader;
		m_pFader = 0;
	}
}

void CameoObjectInstanceNode::CreateDropItems()
{
	if (m_dropItems.GetSize() != 0 || m_dropMesh.Get() == 0)
	{
		return;
	}
	for (int count = 0x20; count != 0; --count)
	{
		const SePtr<SeNodeBase > root = SePtr<SeNodeBase >(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode());
		SeDefinitionNode* const definition = m_dropDefinition.Get();
		const SePtr<SeNodeBase > item = SePtr<SeNodeBase >(
			definition->Instance(0, static_cast<SeInstanceNode*>(root.Get()), 1));
		SeDefinitionNode* const mesh = m_dropMesh.Get();
		mesh->Instance(0, static_cast<SeInstanceNode*>(item.Get()), 1);
		if (item.Get() != 0)
		{
			item->ModifyNodeBaseFlags(SeNodeBaseFlag_DontSave, 0);
			m_dropItems.Add(static_cast<SeInstanceNode*>(item.Get()));
		}
	}
}

void CameoObjectInstanceNode::FindAudioEvent()
{
	if (m_audio.Get() == 0)
	{
		m_audio = SePtr<SeAudio_Wwise_Event_InstanceNode >(
			FindFirstDecendantInternalThatDeriveFrom(SeAudio_Wwise_Event_InstanceNode::m_SE_RTTI));
	}
}

void CameoObjectInstanceNode::Init()
{
	m_animator = SePtr<SeNodeBase >(FindFirstDecendantInternalThatDeriveFrom(SeInstanceAnimatorNode::m_SE_RTTI));
	SeGraphNode* const animator = static_cast<SeGraphNode*>(m_animator.Get());
	if (animator == 0)
	{
		return;
	}
	{
		Se_TPointerArray<SeGraphNode > streams;
		SeGraphNodeFindVisitor visitor = { &streams };
		animator->VisitDecendantsThatDeriveFrom(SeInstanceAnimationStreamNode::m_SE_RTTI, visitor, 0);
		for (unsigned int i = 0; i < streams.GetSize(); ++i)
		{
			SeGraphNode* const stream = streams[i];
			int isChild;
			{
				const SePtr<SeNodeBase > owner(m_animator.Get());
				isChild = stream->GetParent().Get() == owner.Get();
			}
			if (isChild != 0)
			{
				m_animations.Add(static_cast<SeInstanceAnimationStreamNode*>(stream));
			}
		}
	}
	FindAudioEvent();
	if (m_pStateMachine == 0)
	{
		StateMachine* const machine = new StateMachine();
		m_pStateMachine = machine;
		if (m_pStateMachine != 0)
		{
			m_pStateMachine->m_pOwnerObject = this;
			m_pStateMachine->SetName("CameoBehaviour");
			m_pStateMachine->Flush();
			GoToBehaviour(m_initialBehaviour);
		}
	}
	if (m_animator.Get() != 0 && m_pStateMachine != 0)
	{
		m_gameState = kGameState_Running;
	}
	if (m_pStateMachine != 0)
	{
		m_pStateMachine->OnUpdate();
	}
}

SePtr<SeInstanceNode > CameoObjectDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode > instance;
	if (name != 0)
	{
		instance = SeCreateNode<CameoObjectInstanceNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<CameoObjectInstanceNode>(this, ownName, m_uid);
	}
	CameoObjectDefinitionNode::InstanceDataAndHeirarchy(instance, parent, flags);
	return SePtr<SeInstanceNode >(instance.Get());
}

void CameoObjectInstanceNode::OnUpdate()
{
	if ((m_nodeFlags & SeNodeBaseFlag_ReadyForDeletion) != 0 || CameoObjectManager::ms_pSE_RTTI_SINGLETON->m_enabled == 0)
	{
		return;
	}
	switch (m_gameState)
	{
	case kGameState_Start:
		Init();
		break;
	case kGameState_Running:
	{
		StateMachine* const machine = m_pStateMachine;
		if (machine != 0)
		{
			machine->OnUpdate();
		}
		if (m_pFader != 0)
		{
			m_pFader->m_pBehaviour = static_cast<CameoBehaviourBase*>(m_pStateMachine->m_pCurrent);
		}
		break;
	}
	}
}

SeOnGameResult CameoObjectInstanceNode::OnGameStart(unsigned int)
{
	CreateDropItems();
	m_gameState = kGameState_Start;
	SeOnGameResult result;
	result.m_flags = SeOnGameResult::Ok;
	return result;
}

void CameoObjectInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	SeAttribute* const child1 = attributes->AddChild("Type", SeDataType(1285, 0, 0x7FFFFFFF), &m_initialBehaviour, 1, -1, -1, 0);
	for (unsigned int i = 0; i < 8; ++i)
	{
		child1->AddEnumValue(g_CameoBehaviours[i].m_name, static_cast<int>(g_CameoBehaviours[i].m_type));
	}
	attributes->AddChild("ActivateRadius", SeDataType(7, 0, 0x7FFFFFFF), &m_activateRadius, 1, -1, -1, 0);
	attributes->AddChild("DeActivateRadius", SeDataType(7, 0, 0x7FFFFFFF), &m_deActivateRadius, 1, -1, -1, 0);
	attributes->AddChild("Spline", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_spline, 1, -1, -1, 0);
	attributes->AddChild("SplineHash", SeDataType(0x8040005, 0, 0x7FFFFFFF), &m_splineUid, 1, -1, -1, 0);
	attributes->AddChild("SplineSpeed", SeDataType(7, 0, 0x7FFFFFFF), &m_splineSpeed, 1, -1, -1, 0);
	attributes->AddChild("MinSplineSpeed", SeDataType(7, 0, 0x7FFFFFFF), &m_minSplineSpeed, 1, -1, -1, 0);
	attributes->AddChild("DropMeshEntity", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_dropMesh, 1, -1, -1, 0);
	attributes->AddChild("DropMeshHash", SeDataType(0x8040005, 0, 0x7FFFFFFF), &m_dropMeshUid, 1, -1, -1, 0);
	SeAttribute* const child10 = attributes->AddChild("SplineStartPos", SeDataType(2055, 0, 0x7FFFFFFF), &m_splineStartPos, 1, -1, -1, 0);
	child10->m_type.m_fMin = 0.0f;
	child10->m_type.m_fMax = 1.0f;
	attributes->AddChild("SpawnTime", SeDataType(7, 0, 0x7FFFFFFF), &m_spawnTime, 1, -1, -1, 0);
	attributes->AddChild("m_uCameoFlags", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_cameoFlags, 1, -1, -1, 0);
	attributes->AddChild("BehaviourFlags", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("RespawnAtEndOfSpline", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_cameoFlags, 1, 0, -1, 0);
	attributes->AddChild("AddRemainingTimeToSpawn", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_cameoFlags, 1, 1, -1, 0);
	attributes->AddChild("NeverRespawn", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_cameoFlags, 1, 2, -1, 0);
	attributes->AddChild("SplineTrackLeaderSpeed", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_cameoFlags, 1, 3, -1, 0);
	attributes->AddChild("DontMoveOnSplineInIdle", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_cameoFlags, 1, 4, -1, 0);
	attributes->AddChild("DisbleSplineMovement", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_cameoFlags, 1, 5, -1, 0);
	attributes->AddChild("UseSplineRollValue", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_cameoFlags, 1, 6, -1, 0);
	attributes->AddChild("AttackActive", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_cameoFlags, 1, 7, -1, 0);
	attributes->AddChild("m_uInitialCameoFlags", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_initialCameoFlags, 1, -1, -1, 0);
	attributes->AddChild("Debug", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const child24 = attributes->AddChild("DebugSplinePos", SeDataType(0x10807, 0, 0x7FFFFFFF), &m_debugSplinePos, 1, -1, -1, 0);
	child24->m_type.m_fMin = 0.0f;
	child24->m_type.m_fMax = 1.0f;
}
