#include "CameoBehaviourBase.h"
#include "Libraries/Race/Source/RacingGame/CameoObject.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeRender/Common/SeEntity.h"
#include "SeUtils/Common/SeTimeLineNodes.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SePtrBase.h"

#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeGraphNodeVisit.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlMatrixStack.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlCore/Common/SlStringT.h"
#include <math.h>
#include <string.h>
#include <new>
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SeAnimation/Common/SeAnimatorLocator.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SeSceneGraph/Common/SeLocator.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "Libraries/Race/Source/WaveGen.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include <float.h>
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// Leaving a cameo behaviour drops its playing animation and its object, clears the current record
// and forgets the two closest racers.
// The constructor: the state and message receiver bases, no object or animation, the empty lists
// and time lines, and the trigger ray added to the collision world. The destructor takes the ray
// out again.
// TurnToClosestRacer turns the object about Y towards the closest racer: the angle from the
// object's starting forward to the racer, taken the short way round, is approached at half a
// radian a second from m_yaw, and applied on top of the starting world matrix. The first entity
// below the object and the object's animator go back to identity local matrices.

class Message;

// BuildTimeLines makes the time line records: every time line node, the hash of its tag and its
// parent when that is an animation stream.

void CameoBehaviourBase::OnMsg(Message*)
{
}

int CameoBehaviourBase::IsRacerWithinActivateRadius(unsigned int first)
{
	if (m_activateVolumes.GetSize() != 0)
	{
		for (unsigned int i = 0; i < m_activateVolumes.GetSize(); ++i)
		{
			const TriggerPhantomInstanceNode* const volume = i < m_activateVolumes.GetSize() ? m_activateVolumes[i] : 0;
			if (volume->m_racerHitMask != 0 && TriggerPhantomInstanceNode_GetFirstRacerIndexInMask(volume) != -1)
			{
				return 1;
			}
		}
		return 0;
	}
	if (!(m_object->m_activateRadius <= 0.0f) && m_pClosestRacer != 0 && m_pNextClosestRacer != 0)
	{
		const SeInstanceTransformNode* const node = m_positionNode.Get();
		SlSimdMath::SlVector4 at;
		if (node != 0)
		{
			at = node->m_world.row[3];
		}
		else
		{
			at = m_object.Get()->m_world.row[3];
		}
		Racer* const racer = first != 0 ? m_pClosestRacer : m_pNextClosestRacer;
		const SlSimdMath::SlVec offset = SlSimdMath::SlVec(racer->GetPhysPosition()) - at;
		const float radius = m_object->m_activateRadius;
		return radius * radius > SlSimdMath::LengthSq3(offset).X();
	}
	return 1;
}

int CameoBehaviourBase::IsRacerWithinDeActivateRadius(unsigned int first)
{
	if (m_deactivateVolumes.GetSize() != 0)
	{
		for (unsigned int i = 0; i < m_deactivateVolumes.GetSize(); ++i)
		{
			const TriggerPhantomInstanceNode* const volume = i < m_deactivateVolumes.GetSize() ? m_deactivateVolumes[i] : 0;
			if (volume->m_racerHitMask != 0 && TriggerPhantomInstanceNode_GetFirstRacerIndexInMask(volume) != -1)
			{
				return 1;
			}
		}
		return 0;
	}
	if (!(m_object->m_deActivateRadius <= 0.0f) && m_pClosestRacer != 0 && m_pNextClosestRacer != 0)
	{
		const SeInstanceTransformNode* const node = m_positionNode.Get();
		SlSimdMath::SlVector4 at;
		if (node != 0)
		{
			at = node->m_world.row[3];
		}
		else
		{
			at = m_object.Get()->m_world.row[3];
		}
		Racer* const racer = first != 0 ? m_pClosestRacer : m_pNextClosestRacer;
		const SlSimdMath::SlVec offset = SlSimdMath::SlVec(racer->GetPhysPosition()) - at;
		const float radius = m_object->m_deActivateRadius;
		if (radius * radius > SlSimdMath::LengthSq3(offset).X())
		{
			return 1;
		}
	}
	return 0;
}

// UpdateClosestRacers finds, among the ten car slots, the racer nearest the cameo's position (the
// position node, else the object) that is not a remote / ghost racer (control 7, 8 or 9) for
// m_pClosestRacer, and the nearest of all for m_pNextClosestRacer.
void CameoBehaviourBase::UpdateClosestRacers()
{
	const SeInstanceTransformNode* node = m_positionNode.Get();
	if (node == 0)
	{
		node = m_object.Get();
	}
	const SlSimdMath::SlVector4 at(node->m_world.row[3]);
	float nearestLocal = FLT_MAX;
	float nearest = FLT_MAX;
	m_pClosestRacer = 0;
	m_pNextClosestRacer = 0;
	for (int i = 0; i != 10; ++i)
	{
		if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace)
		{
			continue;
		}
		Racer* const racer = RaceHandler::m_ppCar[i];
		if (racer == 0)
		{
			continue;
		}
		const float distance = SlSimdMath::LengthSq3(SlSimdMath::SlVec(racer->GetPhysPosition()) - SlSimdMath::SlVec(at)).X();
		const int control = racer->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote &&
			nearestLocal > distance)
		{
			m_pClosestRacer = racer;
			nearestLocal = distance;
		}
		if (nearest > distance)
		{
			m_pNextClosestRacer = racer;
			nearest = distance;
		}
	}
}

void CameoBehaviourBase::OnExit()
{
	m_animation = 0;
	m_pCurrent = 0;
	m_object = 0;
	m_pClosestRacer = 0;
	m_pNextClosestRacer = 0;
}

void CameoBehaviourBase::UpdateVisibility(float distanceSq)
{
	if (SeApp::ms_pSingleton->m_settings.m_toolMode == 1 || m_pClosestRacer == 0)
	{
		return;
	}
	const CameoObjectInstanceNode* const object = m_object;
	if (object == 0 || object->m_animator.Get() == 0)
	{
		return;
	}
	SeNodeBase* const node = m_object->m_animator;
	if (RaceHandler::m_eRaceSituation != ::eRaceSituation_Racing ||
		SlSimdMath::LengthSq3(SlSimdMath::SlVec(m_pClosestRacer->GetPhysPosition()) - m_object->m_world.row[3]).X() < distanceSq)
	{
		node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender, 0);
	}
	else
	{
		node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender);
	}
}

// PlayAnimation: the cameo object plays an animation stream, or the animation of an index; the
// behaviour keeps the stream it started and returns it.
SeInstanceAnimationStreamNode* CameoBehaviourBase::PlayAnimation(SeInstanceAnimationStreamNode* stream, unsigned int start, float speed)
{
	return (m_animation = m_object->PlayAnimation(stream, start, speed)).Get();
}

SeInstanceAnimationStreamNode* CameoBehaviourBase::PlayAnimation(unsigned int index, unsigned int loops, float blendTime)
{
	return (m_animation = m_object->PlayAnimation(index, loops, blendTime)).Get();
}

SeInstanceNode* CameoBehaviourBase::PlayTimeLine(unsigned int hash, unsigned int mode, float time)
{
	const int count = static_cast<int>(m_timeLines.size());
	const CameoTimeLine* line = 0;
	for (int i = 0; i != count; ++i)
	{
		if (m_timeLines[i].m_hash == hash)
		{
			line = &m_timeLines[i];
			break;
		}
	}
	if (line == 0)
	{
		return 0;
	}
	line->m_node->OnReset();
	SeInstanceTimelineNode* const node = line->m_node;
	node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	SeInstanceAnimationStreamNode* const animation = line->m_animation;
	if (animation == 0)
	{
		line->m_node->OnTrigger();
		m_animation = 0;
		return line->m_node;
	}
	if (time == -1.0f)
	{
		time = line->m_node->m_speed;
	}
	m_animation = m_object->PlayAnimation(animation, mode, time);
	return line->m_node;
}

void CameoBehaviourBase::TurnToClosestRacer()
{
	if (m_pClosestRacer == 0)
	{
		return;
	}
	using SlSimdMath::SlVec;
	const SeInstanceTransformNode* node = m_positionNode.Get();
	if (node == 0)
	{
		node = m_object.Get();
	}
	SlSimdMath::SlVector4 delta(node->m_world.row[3]);
	delta = SlVec(m_pClosestRacer->GetPhysPosition()) - SlVec(delta);
	float zero = 0.0f;
	delta.Y() = zero;
	const SlVec direction = SlSimdMath::Normalise3(SlVec(delta));

	SlSimdMath::SlMatrix4 matrix;
	SlSimdMath::CopyMatrix(matrix, m_initialWorld);
	SlSimdMath::SlVector4 right(matrix.row[0]);
	SlSimdMath::SlVector4 forward(matrix.row[2]);
	forward.Y() = zero;
	float cosine = SlSimdMath::Dot3(SlSimdMath::Normalise3(SlSimdMath::SlVec(forward)), direction).X();
	cosine = cosine < -1.0f ? -1.0f : (cosine > 1.0f ? 1.0f : cosine);
	float angle = acosf(cosine);

	float preserve = 0.0f;
	right.Y() = preserve;
	if (preserve <SlSimdMath::Dot3(SlSimdMath::Normalise3(SlSimdMath::SlVec(right)), direction).X())
	{
		angle = -angle;
	}
	if (fabsf(m_yaw - angle) > static_cast<double>(kPi))
	{
		if (angle > m_yaw)
		{
			angle = static_cast<float>(angle - static_cast<double>(kTwoPi));
		}
		else
		{
			angle = static_cast<float>(angle + static_cast<double>(kTwoPi));
		}
	}
	const float frameTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	SlMoveTowards(&m_yaw, angle, frameTime * 0.5f);

	SlSimdMath::SlMatrixStack::PushMatrix();
	SlSimdMath::SlMatrixStack::UnitMatrix();
	SlSimdMath::SlMatrixStack::RotateY(m_yaw);
	SlSimdMath::SlMatrixStack::MultiMatrix(matrix);
	SlSimdMath::SlMatrixStack::GetMatrix33on44(&matrix);
	SlSimdMath::SlMatrixStack::PopMatrix();

	const SePtr<SeInstanceEntityNode> entity(m_object->FindFirstDecendantInternalThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI));
	if (entity.Get() != 0)
	{
		entity.Get()->SignalDirty();
		entity.Get()->m_bLocalChanged = 1;
		SlSimdMath::SlVec(1.0f, 0.0f, 0.0f, 0.0f).Store(entity.Get()->m_local.row[0]);
		SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(entity.Get()->m_local.row[1]);
		SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f).Store(entity.Get()->m_local.row[2]);
		SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f).Store(entity.Get()->m_local.row[3]);
		SeInstanceTransformNode* const animator = static_cast<SeInstanceTransformNode*>(m_object->m_animator.Get());
		if (animator != 0)
		{
			animator->SignalDirty();
			animator->m_bLocalChanged = 1;
			SlSimdMath::SlVec(1.0f, 0.0f, 0.0f, 0.0f).Store(animator->m_local.row[0]);
			SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(animator->m_local.row[1]);
			SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f).Store(animator->m_local.row[2]);
			SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f).Store(animator->m_local.row[3]);
		}
	}
	m_object->m_bInheritTransforms = 0;
	SlSimdMath::CopyMatrix(m_object.Get()->m_local, matrix);
	m_object.Get()->m_bLocalChanged = 1;
	m_object.Get()->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		SlSimdMath::CopyMatrix(m_object.Get()->m_initialMatrix, m_object.Get()->m_local);
	}
}

CameoBehaviourBase::CameoBehaviourBase()
{
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Add(&m_ray);
}

CameoBehaviourBase::~CameoBehaviourBase()
{
	m_animation = 0;
	m_pCurrent = 0;
	m_object = 0;
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Remove(&m_ray);
}

void CameoBehaviourBase::BuildTimeLines()
{
	for (unsigned int i = 0; i != m_timeLineNodes.GetSize(); ++i)
	{
		CameoTimeLine line;
		const SePtr<SeInstanceTimelineNode> node(static_cast<SeInstanceTimelineNode*>(m_timeLineNodes[i]));
		line.m_node = node;
		const char* tag = node->m_pTag;
		if (tag == 0)
		{
			tag = "NoTag";
		}
		line.m_hash = Hash(tag);
		line.m_animation = SePtr<SeInstanceAnimationStreamNode>(
			SeApp::ms_pSingleton->RTTIDerivesFrom(*node->GetParent()->GetSE_RTTIPtr(), SeInstanceAnimationStreamNode::m_SE_RTTI) != 0
			? SePtr<SeGraphNode>(node->GetParent())
			: SePtr<SeGraphNode>(SePtr<SeNodeBase>()));
		m_timeLines.push_back(line);
	}
}

// OnEnter: the object and its starting matrices, every list of the nodes below it (the trigger
// volumes sorted by tag into activate, deactivate and phantoms, each told its cameo), the position
// node (tag "TrackerLocator") and the time lines.

void CameoBehaviourBase::OnEnter()
{
	m_object = static_cast<CameoObjectInstanceNode*>(GetOwnerObject());
	SlSimdMath::CopyMatrix(m_initialLocal, m_object->m_local);
	SlSimdMath::CopyMatrix(m_initialWorld, m_object->m_world);

	SeGraphNodeFindVisitor visitor = { &m_triggers };
	m_object->VisitDecendantsThatDeriveFrom(TriggerPhantomInstanceNode::m_SE_RTTI, visitor, 0);
	for (unsigned int i = 0; i < m_triggers.GetSize(); ++i)
	{
		const SlStringT<char> activate("Activate");
		TriggerPhantomInstanceNode* const trigger = static_cast<TriggerPhantomInstanceNode*>(m_triggers[i]);
		const char* tag = trigger->m_pTag;
		if (tag == 0)
		{
			tag = "NoTag";
		}
		if (strcmp(tag, "Activate") == 0)
		{
			m_activateVolumes.Add(trigger);
		}
		else if (strcmp(tag, "DeActivate") == 0)
		{
			m_deactivateVolumes.Add(trigger);
		}
		else
		{
			m_phantoms.Add(trigger);
		}
		trigger->m_pCameo = m_object;
	}
	for (unsigned int i = 0; i < m_phantoms.GetSize(); ++i)
	{
		m_phantoms[i]->m_flags |= 8;
	}

	visitor.m_pArray = &m_particleSystems;
	m_object->VisitDecendantsThatDeriveFrom(SeInstanceParticleSystemNode::m_SE_RTTI, visitor, 0);
	visitor.m_pArray = &m_waveGens;
	m_object->VisitDecendantsThatDeriveFrom(WaveGenInstanceNode::m_SE_RTTI, visitor, 0);
	visitor.m_pArray = &m_animators;
	m_object->VisitDecendantsThatDeriveFrom(SeInstanceAnimatorNode::m_SE_RTTI, visitor, 0);
	visitor.m_pArray = &m_timeLineNodes;
	m_object->VisitDecendantsThatDeriveFrom(SeInstanceTimelineNode::m_SE_RTTI, visitor, 0);
	visitor.m_pArray = &m_locators;
	m_object->VisitDecendantsThatDeriveFrom(SeInstanceLocatorNode::m_SE_RTTI, visitor, 0);
	visitor.m_pArray = &m_animatorLocators;
	m_object->VisitDecendantsThatDeriveFrom(SeInstanceAnimatorLocatorNode::m_SE_RTTI, visitor, 0);

	m_positionNode = SePtr<SeInstanceTransformNode>(m_object->FindChildWithTag("TrackerLocator"));
	BuildTimeLines();
	m_yaw = 0.0f;
	m_pClosestRacer = 0;
	m_pNextClosestRacer = 0;
}
