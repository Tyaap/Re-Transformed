#include "RacerCarriedObject.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include "Libraries/Race/Source/Driver.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "SlCore/Common/SlDebug.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// An object a racer carries above its driver (a can, a chao...): the instance (a node under the
// driver model) for the racer while shown. It floats 2.5 m above, bobbing by 0.1 m (the
// bob flag, its phase at 4 radians a second) and, with the pulse flag, pulses its scale by 15% (its
// phase at 8 radians a second). The node's local matrix is that uniform scale at that height (copied
// to the initial matrix in edit mode). Disabling removes the node from the graph and lets it go.

float g_RacerCarriedObject_Height = 2.5f;                                   // 0x00BA9A14  (2.5)

namespace
{
	const float kBobHeight = 0.1f;
	const float kBobRate = 4.0f;
	const float kPulseSize = 0.15f;
	const float kPulseRate = 8.0f;
}

void RacerCarriedObject::UpdateService(float dt)
{
	SeInstanceTransformNode* const node = m_pNode.Get();
	if (m_pRacer == 0 || m_shown == 0 || node == 0)
	{
		return;
	}
	float height = g_RacerCarriedObject_Height;
	if (m_bob != 0)
	{
		height = sinf(m_bobPhase) * kBobHeight + height;
		const float phase = dt * kBobRate + m_bobPhase;
		m_bobPhase = phase;
		if (kTwoPi < phase)
		{
			m_bobPhase = phase - kTwoPi;
		}
	}
	float scale = m_scale;
	using namespace SlSimdMath;
	const SlVec position(0.0f, height, 0.0f, 1.0f);
	const SlVec xAxis = SlVec(g_SlVector4_XAxis);
	const SlVec yAxis = SlVec(g_SlVector4_YAxis);
	const SlVec zAxis = SlVec(g_SlVector4_ZAxis);
	if (m_pulse != 0)
	{
		scale = scale + scale * kPulseSize * sinf(m_pulsePhase);
		const float phase = dt * kPulseRate + m_pulsePhase;
		m_pulsePhase = phase;
		if (kTwoPi < phase)
		{
			m_pulsePhase = phase - kTwoPi;
		}
	}
	SlMatN(SlVec::Splat(scale) * xAxis, SlVec::Splat(scale) * yAxis, SlVec::Splat(scale) * zAxis, position).Store(node->m_local);
	node->m_bLocalChanged = 1;
	node->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		SlSimdMath::CopyMatrix(node->m_initialMatrix, node->m_local);
	}
}

void RacerCarriedObject::Disable()
{
	if (m_shown == 0)
	{
		return;
	}
	m_shown = 0;
	RemoveObject();
}

// the node taken out of the graph and let go
void RacerCarriedObject::RemoveObject()
{
	SeInstanceTransformNode* const node = m_pNode.Get();
	if (node != 0)
	{
		node->RemoveFromGraph(1);
		m_pNode = 0;
	}
}

RacerCarriedObject::RacerCarriedObject()
{
	m_pRacer = 0;
	m_shown = 0;
	m_pNode = 0;
	m_scale = 1.0f;
	m_bob = 0;
	m_pulse = 0;
	m_pulsePhase = 0.0f;
	m_bobPhase = 0.0f;
}

// the node leaves the graph and goes; the node pointer's own release follows
RacerCarriedObject::~RacerCarriedObject()
{
	RemoveObject();
}

// CreateObject: any old node goes; the definition with the given hash is looked up in the entity
// manager and instanced (no name, flags 1) under the racer's driver model, or, without one, the
// vehicle model's body node (an assert message without that either).
void RacerCarriedObject::CreateObject(int definitionHash)
{
	RemoveObject();
	SeDefinitionNode* const definition = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(static_cast<unsigned int>(definitionHash)).Get();
	SeInstanceNode* parent = m_pRacer->m_pDriver->GetDriverModel();
	if (parent == 0)
	{
		VehicleModel* const model = m_pRacer->GetVehicleModel(static_cast<::eVehicleTypes>(m_pRacer->GetVehicleModelType()));
		if (model != 0 && model->m_pBodyNode.Get() != 0)
		{
			parent = static_cast<SeInstanceNode*>(model->m_pBodyNode.Get());
		}
		if (parent == 0)
		{
			SlDebugPrintfNoLevel("ASSERT:: Cannot create RacerCarriedObject as racer does not have a valid driver node");
		}
	}
	if (definition != 0 && parent != 0)
	{
		const SePtr<SeGraphNode > instance(definition->Instance(0, parent, 1).Get());
		m_pNode = SePtr<SeInstanceTransformNode >(instance);
	}
}

void RacerCarriedObject::InitialiseService()
{
}

// 0x005028B0 folded on PC with RacerNavMarker::SetServiceObject
void RacerCarriedObject::SetServiceObject(void* object)
{
	m_pRacer = static_cast<Racer*>(object);
}

void RacerCarriedObject::Enable(int object)
{
	if (m_shown != 0)
	{
		return;
	}
	m_shown = 1;
	m_bob = 0;
	m_scale = 1.0f;
	m_pulse = 0;
	if (m_pRacer != 0)
	{
		CreateObject(object);
	}
}
