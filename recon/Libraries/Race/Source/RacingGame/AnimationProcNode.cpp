// A procedurally animated part of a vehicle model (VehicleModel::m_parts): a transform node it turns
// about one axis, or a bone of the animator whose phase it advances, driven by the racer's throttle or
// speed (m_input) from the racer's animation parameters (m_pData).
#include "AnimationProcNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuaternionSimd.h"

#include "Libraries/Race/Source/RacerAnimParams.h"
#include "SeCore/Common/SeClockManager.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuaternion.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// Update: the part's spin speed eases (at most 0.1 a step, by pi times the frame time) towards
// half its input (the racer's throttle, or its speed over 200) kept within 0.05..0.5. A part on a
// transform node turns the node's local matrix by the speed about its axis (x, y or z); a part on
// a bone advances its phase (60 times the speed a second), wrapped at a full turn.
void AnimationProcNode::Update()
{
	using namespace SlSimdMath;
	if ((m_boneIndex < 0 && m_pTransform.Get() == 0) || m_pData == 0)
	{
		return;
	}
	const float dt = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	if (dt == 0.0f)
	{
		return;
	}
	switch (m_input)
	{
	case kInput_Throttle:
		m_targetSpeed = m_pData->m_current.m_throttle;
		break;
	case kInput_Speed:
		m_targetSpeed = m_pData->m_current.m_speed / 200.0f;
		break;
	}
	float target = m_targetSpeed * 0.5f;
	m_targetSpeed = target;
	if (target < 0.05f)
	{
		target = 0.05f;
	}
	else if (0.5f < target)
	{
		target = 0.5f;
	}
	m_targetSpeed = target;
	float change = target - m_spinSpeed;
	if (change < -0.1f)
	{
		change = -0.1f;
	}
	else if (change > 0.1f)
	{
		change = 0.1f;
	}
	const float speed = static_cast<float>(change * static_cast<double>(kPi) * dt + m_spinSpeed);
	m_spinSpeed = speed;
	SeInstanceTransformNode* const node = m_pTransform.Get();
	if (node == 0)
	{
		if (m_boneIndex >= 0 && m_pAnimator.Get() != 0)
		{
			const float phase = speed * 60.0f * dt + m_phase;
			m_phase = phase;
			if (static_cast<double>(kTwoPi) < phase)
			{
				m_phase = static_cast<float>(phase - static_cast<double>(kTwoPi));
			}
		}
		return;
	}
	SlQuaternion rotation;
	switch (m_axis)
	{
	case kAxis_X:
		rotation = QuaternionAxisAngle(SlVec(g_SlVector4_XAxis), speed * 0.5f);
		break;
	case kAxis_Y:
		rotation = QuaternionAxisAngle(SlVec(g_SlVector4_YAxis), speed * 0.5f);
		break;
	case kAxis_Z:
		rotation = QuaternionAxisAngle(SlVec(g_SlVector4_ZAxis), speed * 0.5f);
		break;
	}
	SlVec row0;
	SlVec row1;
	SlVec row2;
	QuaternionRows(rotation, row0, row1, row2);
	Multiply(SlMat(row0, row1, row2, SlVec(cWAxis)), node->m_local).Store(node->m_local);
	node->m_bLocalChanged = 1;
	node->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		SlSimdMath::CopyMatrix(node->m_initialMatrix, node->m_local);
	}
}

// A part starts and ends without its nodes and bone; Init gives it a random phase within half a turn.
AnimationProcNode::AnimationProcNode()
{
	m_pAnimator = static_cast<SeInstanceAnimatorNode*>(0);
	m_pTransform = static_cast<SeInstanceTransformNode*>(0);
	m_pData = 0;
	m_boneIndex = -1;
}

AnimationProcNode::~AnimationProcNode()
{
	m_pAnimator = static_cast<SeInstanceAnimatorNode*>(0);
	m_pTransform = static_cast<SeInstanceTransformNode*>(0);
	m_pData = 0;
	m_boneIndex = -1;
}

void AnimationProcNode::Init(SePtr<SeInstanceTransformNode> transform, SePtr<SeInstanceAnimatorNode> animator, const char* name, AnimationProcNode::eAxis axis, AnimationProcNode::eInput input, void* data)
{
	m_boneIndex = -1;
	m_pAnimator = animator;
	m_pTransform = transform;
	if (m_pAnimator.Get() != 0)
	{
		m_boneIndex = m_pAnimator->GetBoneIndex(name);
	}
	m_pData = static_cast<RacerAnimParams*>(data);
	m_axis = axis;
	m_input = input;
	m_phase = RandDraw.genrand_f32(0.0f, kPi);
	m_spinSpeed = 0.0f;
	m_targetSpeed = 0.1f;
}
