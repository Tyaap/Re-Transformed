
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Attributes.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Environment_Node.h"
#include "SeAudio_WwiseManager.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "SeCore/Common/SePtr.h"
#include "SlMemory/Common/SlMemory.h"
#include <math.h>
#include <new>
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Event_Node.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeManagerBaseTypes.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeManagerBase.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"

namespace
{
	// how far (in any axis) a new position has to be from the old one to count as a move
	const SlSimdConst::Vec4 kMoveTolerance = { { 0.1f, 0.1f, 0.1f, 0.1f } };   // 0x009C43F0

	// the box's half bounds negated (w cleared) for its lower corner
	const SlSimdConst::Vec4 kNegateXYZ = { { -1.0f, -1.0f, -1.0f, 0.0f } };   // 0x009C4410
}

int SeAudio_Wwise_Event_Volume_InstanceNode::OnReset()
{
	m_followListener = 0;
	return SeAudio_Wwise_Event_InstanceNode::OnReset();
}

SeAudio_Wwise_Event_Volume_InstanceNode::SeAudio_Wwise_Event_Volume_InstanceNode()
{
	m_minimumDistanceFromListener = 5e+04f;
	m_radius = 1e+01f;
	SlSimdMath::SlVec(_mm_setr_ps(10.0f, 10.0f, 10.0f, 0.0f)).Store(m_halfBounds);
	SlSimdMath::SlVec(_mm_setr_ps(0.0f, -10.0f, 0.0f, 0.0f)).Store(m_endPoint1);
	SlSimdMath::SlVec(_mm_setr_ps(0.0f, 10.0f, 0.0f, 0.0f)).Store(m_endPoint2);
	m_shape = 0;
	m_pad0 = 0;
	m_moved = 0;
	m_pad2_0 = 0;
	m_pad2_1 = 0;
}

SeAudio_Wwise_Event_Volume_InstanceNode::~SeAudio_Wwise_Event_Volume_InstanceNode()
{
}

// a new position for the volume, ignored unless it is more than the tolerance away in some axis;
// a volume not following the listener is marked moved, then the Wwise object is told
void SeAudio_Wwise_Event_Volume_InstanceNode::SetNewPosition(const SlSimdMath::SlVector4& position)
{
	const SlSimdMath::SlVec next(position);
	const SlSimdMath::SlVec distance = SlSimdMath::Abs(SlSimdMath::SlVec(m_position.row[3]) - next);
	if ((SlSimdMath::MoveMask(SlSimdMath::CmpLe(distance, SlSimdMath::ConstantAt(&kMoveTolerance))) & 0xF) == 0xF)
	{
		return;
	}
	next.Store(m_position.row[3]);
	if (m_followListener == 0)
	{
		m_moved = 1;
	}
	UpdatePosition(0);
}

void SeAudio_Wwise_Event_Volume_InstanceNode::OnUpdate()
{
	using namespace SlSimdMath;
	SeAudio_Wwise_Event_InstanceNode::OnUpdate();
	SlVector4 listener = SlVec(cZero);
	if (SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		const Se_TPointerArray<SeInstanceNode >* const instances = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->m_pListenerDefinition->GetInstances();
		const unsigned int count = instances->GetSize();
		for (unsigned int i = 0; i < count; ++i)
		{
			const SeInstanceTransformNode* const node = static_cast<const SeInstanceTransformNode*>(i < count ? instances->m_ppItems[i] : 0);
			if (node != 0)
			{
				listener = SlSimdMath::SlVec(listener) + node->m_world.row[3];
			}
		}
		const float listeners = static_cast<float>(count);
		listener.X() /= listeners;
		listener.Y() /= listeners;
		listener.Z() /= listeners;
		listener.W() /= listeners;
	}
	const SlVec centre(m_world.row[3]);
	const float distanceSq = LengthSq3(centre - SlSimdMath::SlVec(listener)).X();
	if (m_minimumDistanceFromListener * m_minimumDistanceFromListener - distanceSq > 0.0f)
	{
		switch (m_shape)
		{
		case VolumeShape_Sphere:
			if (m_radius * m_radius <= distanceSq)
			{
				const SlVec toListener = SlVec(listener) - centre;
				SetNewPosition(SlVector4(Normalise3(toListener) * SlVec::Splat(m_radius) + centre));
			}
			else
			{
				m_position.row[3] = listener;
			}
			break;
		case VolumeShape_Box:
		{
			SlVector4 local = TransformPoint(SlVec(listener), m_inverseWorld);
			const SlVector4 low = ConstantAt(&kNegateXYZ) * m_halfBounds;
			if (local.X() < low.X())
			{
				local.X() = low.X();
			}
			else if (m_halfBounds.X() < local.X())
			{
				local.X() = m_halfBounds.X();
			}
			if (local.Y() < low.Y())
			{
				local.Y() = low.Y();
			}
			else if (m_halfBounds.Y() < local.Y())
			{
				local.Y() = m_halfBounds.Y();
			}
			if (local.Z() < low.Z())
			{
				local.Z() = low.Z();
			}
			else if (m_halfBounds.Z() < local.Z())
			{
				local.Z() = m_halfBounds.Z();
			}
			SetNewPosition(SlVector4(TransformPoint(SlVec(local), m_world)));
			break;
		}
		case VolumeShape_Line:
		{
			const SlVec start = TransformPoint(SlVec(m_endPoint1), m_world);
			const SlVec end = TransformPoint(SlVec(m_endPoint2), m_world);
			const SlVec line = end - start;
			const float lengthSq = LengthSq3(line).X();
			if (lengthSq == 0.0f)
			{
				SetNewPosition(SlVector4(start));
				break;
			}
			const float t = Dot3(SlSimdMath::SlVec(listener) - start, line).X() / lengthSq;
			if (t < 0.0f)
			{
				SetNewPosition(SlVector4(start));
			}
			else if (t > 1.0f)
			{
				SetNewPosition(SlVector4(end));
			}
			else
			{
				SetNewPosition(SlVector4(SlVec::Splat(t) * line + start));
			}
			break;
		}
		}
	}
	const float offsetSq = LengthSq3(SlVec(m_position.row[3]) - SlVec(listener)).X();
	if (offsetSq > 0.01f)
	{
		m_followListener = 0;
	}
	else if (m_followListener == 0)
	{
		m_followListener = 1;
	}
	else if (m_followListener == 1)
	{
		m_followListener = 2;
	}
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0)
	{
		return;
	}
	const SeAudio_Wwise_Event_DefinitionNode* const definition = static_cast<const SeAudio_Wwise_Event_DefinitionNode*>(m_pDefinition.Get());
	if (definition == 0)
	{
		return;
	}
	const float scale = m_attenuationOverride != 0.0f ? m_attenuationOverride : definition->m_attenuationScale;
	if (m_attenuationSent != scale)
	{
		SlAudio_Wwise::SetGameObjAttenuationScale(m_gameObject, scale);
		m_attenuationSent = scale;
	}
}

int SeAudio_Wwise_Event_Volume_InstanceNode::OnCreatedObjectFromFile()
{
	return 1;
}

// the node's flag 0x2000 cleared (with the change notified, and the edit copy updated in edit
// mode) before the event node is created
int SeAudio_Wwise_Event_Volume_InstanceNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return SeAudio_Wwise_Event_InstanceNode::OnCreate();
}

void SeAudio_Wwise_Event_Volume_InstanceNode::UpdatePosition(unsigned int force)
{
	const unsigned int bit = m_cacheIndex;
	if ((SeSceneGraphCache_v2::ms_tDirtyFlags.m_tWorldTransform.m_pData[bit >> 5] & 1u << (bit & 0x1F)) != 0)
	{
		m_moved = 1;
		if (m_shape == VolumeShape_Box)
		{
			SlSimdMath::Inverse(SlSimdMath::SlMat(m_world)).Store(m_inverseWorld);
		}
	}
	if (m_followListener == 1)
	{
		SlAudio_Wwise::SetGameObjPosition(m_gameObject, m_position, 0);
	}
	if ((force != 0 || m_moved != 0) && m_followListener == 0)
	{
		SlAudio_Wwise::SetGameObjPosition(m_gameObject, m_position, 0xFFFFFFFF);
	}
}

// a volume made from the definition, its position taken from its first world matrix, an environment
// object (0x48 bytes) made, and the volume subscribed to the environments when the definition asks.
SePtr<SeInstanceNode> SeAudio_Wwise_Event_Volume_DefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeAudio_Wwise_Event_Volume_InstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeAudio_Wwise_Event_Volume_InstanceNode>(this, name);
	}
	else
	{
		instance = SeCreateNode<SeAudio_Wwise_Event_Volume_InstanceNode>(this, GetName(), m_uid);
	}
	InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	SeAudio_Wwise_Event_Volume_InstanceNode* const node = instance.Get();
	InstanceData(node);
	SlSimdMath::SlMat(node->m_world).Store(node->m_position);
	SeAudio_Wwise_Environment_Object* const environment = new SeAudio_Wwise_Environment_Object();
	node->m_pEnvironment = environment;
	if (m_environmental != 0 && node != 0 && SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->AddEnvironmentSubscriber(node);
	}
	return SePtr<SeInstanceNode>(instance.Get());
}
