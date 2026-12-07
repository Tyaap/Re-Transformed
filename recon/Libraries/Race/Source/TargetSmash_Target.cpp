#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.h"
#include "TargetSmash_Target.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"

#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/GameEventTypeHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

using SlSimdMath::SlVector4;

// 0x004016D0 (cdecl, unnamed): called with a node and its old and new flag words right before the new
// flags are stored; marks the node in global bit sets according to which flags changed.

namespace
{
	// RaceHandler event sent when a racer's weapon hits a target; also stored in the collision node.

	const float kMaxTravelDistanceSquared = 25.0f;
}

// Sends the "target hit" race event for the first racer flagged in the collision node's hit mask.
void TargetSmash_Target::CheckHitByWeapon()
{
	if ((m_pCollisionNode->m_racerHitMask & TriggerPhantomInstanceNode::kHitMask_Weapons) != 0)
	{
		const int racerIndex = m_pCollisionNode->GetFirstRacerIndexInHitMask();
		Racer* const racer = RaceHandler::GetCar(racerIndex);
		if (racer != 0)
		{
			TriggerPhantomInstanceNode* const collisionNode = m_pCollisionNode;
			const int targetIndex = collisionNode->m_linkUids[0];
			if (racer->IsLocallyControlled())
			{
				RaceHandler::RaceEventInterface(racer->m_index, HASH_TargetSmash, targetIndex,
					collisionNode);
			}
		}
	}
}

// With a non-zero argument, raises m_popup by a twentieth of m_popupMax up to m_popupMax; with zero,
// resets it.
void TargetSmash_Target::SetPopup(unsigned int popup)
{
	if (popup != 0)
	{
		const float step = static_cast<float>(m_popupMax * 0.05f);
		m_popup = step + m_popup;
		if (m_popupMax < m_popup)
		{
			m_popup = m_popupMax;
		}
	}
	else
	{
		m_popup = 0.0f;
	}
}

void TargetSmash_Target::Init()
{
	m_pObjectNode = 0;
	m_pCollisionNode = 0;
	m_popup = 0.0f;
	m_active = 1;
	m_unknown7C = 0;
	m_popupMax = 1.0f;
	m_unknown80 = 0xF;
	m_justReset = 0;
	m_lap = 0xFFFFFFFF;
	m_regenTimer = 0.0f;
}

// FUN_0088f3f0: takes both nodes out of the scene graph and drops the references to them.
void TargetSmash_Target::Destroy()
{
	if (m_pObjectNode != 0)
	{
		m_pObjectNode->RemoveFromGraph(1);
	}
	m_pObjectNode = 0;
	if (m_pCollisionNode != 0)
	{
		m_pCollisionNode->RemoveFromGraph(1);
	}
	m_pCollisionNode = 0;
}

// Replaces the object node's local matrix. Everything here is most likely a SeInstanceTransformNode
// function; Race_GameTypeTargetSmash has the same flag sequence.
// Only the dirty-bit part tests the node pointer.
void TargetSmash_Target::SetObjectMatrix(SlSimdMath::SlMatrix4& matrix)
{
	SeInstanceTransformNode* const node = m_pObjectNode;
	node->SignalDirty();
	node->m_bLocalChanged = 1;

	SlVector4* const nodeRows = &node->m_local.row[0];
	nodeRows[0] = matrix.row[0];
	nodeRows[1] = matrix.row[1];
	nodeRows[2] = matrix.row[2];
	nodeRows[3] = matrix.row[3];
}

// Moves a moving target one step along the move axis, turning it round whenever it is more than 5 units
// from where it started.
void TargetSmash_Target::MoveTarget()
{
	if (m_justReset != 0)
	{
		m_justReset = 0;
	}

	if (m_moveSpeed > 0.0f && m_pObjectNode != 0)
	{
		using namespace SlSimdMath;
		const SlVec fromStart = SlVec(m_pObjectNode->m_world.row[3]) - SlVec(m_startPosition);
		const SlVec axis(m_matrix.row[0]);
		if (Dot3(fromStart, fromStart).X() > kMaxTravelDistanceSquared)
		{
			m_moveFlags ^= 1;
		}

		const SlVec step = axis * m_moveSpeed;
		SlVec moved(m_matrix.row[3]);
		if ((m_moveFlags & 1) != 0)
		{
			moved = moved - step;
		}
		else
		{
			moved = moved + step;
		}
		SlVector4 position;
		moved.Store(position);
		position.W() = 1.0f;
		m_matrix.row[3] = position;

		SetObjectMatrix(m_matrix);
	}
}

// the element constructor of the target arrays
TargetSmash_Target::TargetSmash_Target()
{
	Init();
}

void TargetSmash_Target::Activate(unsigned int active)
{
	if (active != 0)
	{
		m_pObjectNode->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
	else
	{
		m_pObjectNode->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
	if (active != 0)
	{
		m_pCollisionNode->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
	else
	{
		m_pCollisionNode->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
	m_active = active;
}

// Instances the given definition (a trigger phantom) under the object node and tags the new node with
// the "target hit" event and the target's index.
void TargetSmash_Target::AddCollisionNode(unsigned int targetIndex, SeDefinitionNode* definition)
{
	if (definition != 0)
	{
		{
			// Virtual call to SeDefinitionNode::Instance(name, parent, flags); called through
			// TriggerPhantomDefinitionNode only because the generated SeDefinitionNode header declares
			// no virtual functions.
			SePtr<SeInstanceNode > instance =
				static_cast<TriggerPhantomDefinitionNode*>(definition)->Instance(0, m_pObjectNode, 0);
			m_pCollisionNode = SePtr<TriggerPhantomInstanceNode >(
				static_cast<TriggerPhantomInstanceNode*>(instance.Get()));
		}

		if (m_pCollisionNode != 0)
		{
			TriggerPhantomInstanceNode* const collisionNode = m_pCollisionNode;
			collisionNode->m_messageHashes[0] = HASH_TargetSmash;
			collisionNode->m_linkUids[0] = targetIndex;
			m_pCollisionNode->m_flags |= TriggerPhantomInstanceNode::kFlag_Weapon;
		}
	}
}

// Back at its start, down, and active.
void TargetSmash_Target::Reset()
{
	m_popup = 0.0f;
	m_regenTimer = 0.0f;
	m_active = 1;
	m_unknown7C = 0;
	m_unknown80 = 15;
	m_justReset = 1;
	m_matrix.row[3] = m_startPosition;
	Activate(1);
}
