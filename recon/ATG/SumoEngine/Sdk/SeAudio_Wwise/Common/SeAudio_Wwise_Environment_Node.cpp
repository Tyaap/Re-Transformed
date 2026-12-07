// An environment object (one per audio game object) keeps the environment values to send to Wwise,
// the values last sent, its Wwise game object and its node. An environment instance keeps its
// patrons: the nodes it gives values to, each with its environment object.
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Environment_Node.h"
#include "SeCore/Common/SeApp.h"
#include "SeAudio_WwiseManager.h"

#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeSceneGraph/Common/SeGraphNode.h"

#include "SeCore/Common/SeNodeBase.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "SeAudio_WwiseEnvironmentTypes.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeCore/Common/SePtr.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlCore/Common/SlStringT.h"
#include <math.h>
#include <new>
#include <xmmintrin.h>
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"

// an environment loaded from a file gets its patron list when it has none, then is created
int SeAudio_Wwise_Environment_InstanceNode::OnCreatedObjectFromFile()
{
	if (m_pPatrons == 0)
	{
		SeAudio_WwiseEnvironmentPatrons* const patrons = new SeAudio_WwiseEnvironmentPatrons();
		m_pPatrons = patrons;
	}
	OnCreate();
	return 1;
}

int SeAudio_Wwise_Environment_DefinitionNode::OnCreate()
{
	m_environmentId = 0;
	m_volumeRtpc = 0;
	return 1;
}

// the node and its Wwise game object (none without a node)
void SeAudio_Wwise_Environment_Object::SetObject(SeInstanceTransformNode* node)
{
	if (node == 0)
	{
		m_pNode = 0;
		m_objectId = 0;
		return;
	}
	const unsigned int id = SeAudio_WwiseManager::GetObjectId(node);
	m_pNode = node;
	m_objectId = id;
}

float SlAbs(float value)
{
	if (!(value > 0.0f))
	{
		value = -value;
	}
	return value;
}

SE_RTTI* SeAudio_Wwise_Environment_InstanceNode::GetSE_RTTI() const  // 0x004F8D90
{
	return &SeAudio_Wwise_Environment_InstanceNode::m_SE_RTTI;
}

SE_RTTI* SeAudio_Wwise_Environment_InstanceNode::GetSE_RTTIPtr() const
{
	return &SeAudio_Wwise_Environment_InstanceNode::m_SE_RTTI;
}

SeManagerBase* SeAudio_Wwise_Environment_InstanceNode::GetManager() const  // 0x004F8DA0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeAudio_Wwise_Environment_InstanceNode::GetManagerListVisible()  // 0x004F8DC0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeAudio_Wwise_Environment_InstanceNode::GetMetaFileSerialise() const  // 0x004F8DD0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

// An environment joins the audio manager's environments when made, with flag 0x2000 cleared, and
// leaves them when deleted, its patron list freed. Each update (with a named definition) looks up
// the environment's Wwise id again in the editor (or when it has none), finds the listeners'
// effect (UpdateListeners) and, while that is above 0, gives the patrons their values; the first
// update at 0 sets every patron's value to 0 (StopProcessing) once.
void SeAudio_Wwise_Environment_InstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeAudio_Wwise_Environment_DefinitionNode::GetSE_RTTI() const  // 0x004F8E10
{
	return &SeAudio_Wwise_Environment_DefinitionNode::m_SE_RTTI;
}

SE_RTTI* SeAudio_Wwise_Environment_DefinitionNode::GetSE_RTTIPtr() const
{
	return &SeAudio_Wwise_Environment_DefinitionNode::m_SE_RTTI;
}

SeManagerBase* SeAudio_Wwise_Environment_DefinitionNode::GetManager() const  // 0x004F8E20
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeAudio_Wwise_Environment_DefinitionNode::GetManagerListVisible()  // 0x004F8E40
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeAudio_Wwise_Environment_DefinitionNode::GetMetaFileSerialise() const  // 0x004F8E50
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeAudio_Wwise_Environment_DefinitionNode::SetMetaFileSerialise(unsigned int serialise)  // 0x004F8E60
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// The environment instance: a sphere (shape 0, the radius on the local matrix's x axis) or a box
// (shape 1, half extents radius / height / length on its x, y and z axes) with a fade fraction
// (0.25); OnTrigger caches the inverse of its world matrix. The effect on a point is 1 deep
// inside, fading to 0 at the edge:
//   sphere  (radius^2 * fade) / distance^2, clamped (1 when the fade is 0), 0 outside;
//   box     inside the box (after a bounding sphere test), per axis the distance to the face
//           over the extent's fading part, clamped; the least of the three (1 without a fade).
// The patrons each get the effect at their node as the environment's value (the definition's
// Wwise id); the listeners (the listener definition's instances) give the environment's mean
// effect. The definition names its volume RTPC "<name>_Volume".
SeAudio_Wwise_Environment_InstanceNode::SeAudio_Wwise_Environment_InstanceNode()
{
	m_pPatrons = 0;
	m_fade = 0.25f;
	m_shape = Shape_Sphere;
	m_stopped = 0;
	m_radius = 100.0f;
	m_width = 100.0f;
	m_height = 100.0f;
	m_length = 100.0f;
	m_value = 0.0f;
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 0.0f, 1.0f)).Store(m_inverseMatrix.row[0]);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f)).Store(m_inverseMatrix.row[1]);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f)).Store(m_inverseMatrix.row[2]);
	SlSimdMath::SlVec(_mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f)).Store(m_inverseMatrix.row[3]);
}

float SeAudio_Wwise_Environment_InstanceNode::GetScaledRadius()
{
	const SlSimdMath::SlVec axis(m_local.row[0]);
	return m_radius * (SlSimdMath::LengthSq3(axis) * SlSimdMath::SplatX(SlSimdMath::InvLength(SlSimdMath::LengthSq3(axis)))).X();
}

float SeAudio_Wwise_Environment_InstanceNode::GetScaledHeight()
{
	const SlSimdMath::SlVec axis(m_local.row[1]);
	return m_height * (SlSimdMath::LengthSq3(axis) * SlSimdMath::SplatX(SlSimdMath::InvLength(SlSimdMath::LengthSq3(axis)))).X();
}

float SeAudio_Wwise_Environment_InstanceNode::GetScaledLength()
{
	const SlSimdMath::SlVec axis(m_local.row[2]);
	return m_length * (SlSimdMath::LengthSq3(axis) * SlSimdMath::SplatX(SlSimdMath::InvLength(SlSimdMath::LengthSq3(axis)))).X();
}

// the inverse of the world matrix, kept for the box test
void SeAudio_Wwise_Environment_InstanceNode::OnTrigger()
{
	SlSimdMath::SlMat(m_world).Store(m_inverseMatrix);
	SlSimdMath::Inverse(SlSimdMath::SlMat(m_inverseMatrix)).Store(m_inverseMatrix);
}

SeOnGameResult SeAudio_Wwise_Environment_InstanceNode::OnGameStart(unsigned int restart)
{
	if (restart == 0)
	{
		OnTrigger();
	}
	SeOnGameResult result;
	result.m_flags = SeOnGameResult::Ok;
	return result;
}

// 0x0044C020 folded on PC with SeInstanceEntityNode::OnDelete
void SeAudio_Wwise_Environment_InstanceNode::OnDelete()
{
	this->::SeInstanceNode::OnDelete();
}

// The environment definition: its name and the volume RTPC id.
SeAudio_Wwise_Environment_DefinitionNode::SeAudio_Wwise_Environment_DefinitionNode()
{
	m_environmentId = 0;
	m_volumeRtpc = 0;
	m_unknownF8 = 0;
	m_unknownFC = 0;
}

SeAudio_Wwise_Environment_DefinitionNode::~SeAudio_Wwise_Environment_DefinitionNode()
{
}

// the volume RTPC of the environment: "<name>_Volume"
void SeAudio_Wwise_Environment_DefinitionNode::SetVolumeRTCPFromEnvironmentName()
{
	if (m_envName.IsEmpty())
	{
		return;
	}
	SlStringT<char> rtpc(m_envName);
	rtpc += "_Volume";
	m_volumeRtpc = SlAudio_Wwise::GetIDFromString(rtpc.AsChar());
}

// the patron list is made when the instance resolves without one
int SeAudio_Wwise_Environment_InstanceNode::OnPostLoadResolve()
{
	if (m_pPatrons == 0)
	{
		SeAudio_WwiseEnvironmentPatrons* const patrons = new SeAudio_WwiseEnvironmentPatrons();
		m_pPatrons = patrons;
	}
	return SeInstanceTransformNode::OnPostLoadResolve();
}

float SeAudio_Wwise_Environment_InstanceNode::GetEffectValue(const SlSimdMath::SlMatrix4& matrix)
{
	const SlSimdMath::SlVector4& point = matrix.row[3];
	const float distanceSq = SlSimdMath::LengthSq3(SlSimdMath::SlVec(m_world.row[3]) - SlSimdMath::SlVec(point)).X();
	const float fade = m_fade;
	switch (m_shape)
	{
	case Shape_Sphere:
	{
		const float radius = GetScaledRadius();
		const float radiusSq = radius * GetScaledRadius();
		if (!(distanceSq < radiusSq))
		{
			return 0.0f;
		}
		const float inner = radiusSq * fade;
		if (inner == 0.0f)
		{
			return 1.0f;
		}
		const float ratio = inner / distanceSq;
		if (ratio < 0.0f)
		{
			return 0.0f;
		}
		return ratio > 1.0f ? 1.0f : ratio;
	}
	case Shape_Box:
		break;
	default:
		return 0.0f;
	}
	// a bounding sphere of the largest full extent first
	const float length = GetScaledLength();
	const float height = GetScaledHeight();
	const float radius = GetScaledRadius();
	const float widest = radius + radius > height + height ? radius + radius : height + height;
	const float bound = widest > length + length ? widest : length + length;
	if (distanceSq >= bound * bound)
	{
		return 0.0f;
	}
	// the point in the box's frame
	const SlSimdMath::SlVec at(point);
	SlSimdMath::SlVector4 transformed;
	transformed = SlSimdMath::SplatY(at) * SlSimdMath::SlVec(m_inverseMatrix.row[1]) +
		SlSimdMath::SplatX(at) * SlSimdMath::SlVec(m_inverseMatrix.row[0]) +
		(SlSimdMath::SplatZ(at) * SlSimdMath::SlVec(m_inverseMatrix.row[2]) + SlSimdMath::SlVec(m_inverseMatrix.row[3]));
	const float* const local = &transformed.X();
	if (!(-GetScaledRadius() < local[0] && local[0] < GetScaledRadius() && -GetScaledHeight() < local[1] && local[1] < GetScaledHeight() &&
		-GetScaledLength() < local[2] && local[2] < GetScaledLength()))
	{
		return 0.0f;
	}
	if (fade == 1.0f)
	{
		return 1.0f;
	}
	const float edgeX = SlAbs(SlAbs(local[0]) - GetScaledRadius());
	const float edgeY = SlAbs(SlAbs(local[1]) - GetScaledHeight());
	const float edgeZ = SlAbs(SlAbs(local[2]) - GetScaledLength());
	const float fading = 1.0f - fade;
	const float rx = edgeX / (GetScaledRadius() * fading);
	const float tx = rx < 0.0f ? 0.0f : (rx > 1.0f ? 1.0f : rx);
	const float ry = edgeY / (GetScaledHeight() * fading);
	const float ty = ry < 0.0f ? 0.0f : (ry > 1.0f ? 1.0f : ry);
	const float rz = edgeZ / (GetScaledLength() * fading);
	const float tz = rz < 0.0f ? 0.0f : (rz > 1.0f ? 1.0f : rz);
	const float yz = SlMinFloat(&ty, &tz);
	return SlMinFloat(&tx, &yz);
}

// the volume RTPC named from the attributes, then the graph node's resolve
int SeAudio_Wwise_Environment_DefinitionNode::OnPostLoadResolve()
{
	SetVolumeRTCPFromEnvironmentName();
	return SeGraphNode::OnPostLoadResolve();
}

int SeAudio_Wwise_Environment_InstanceNode::OnCreate()
{
	SeAudio_WwiseManager* const manager = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON;
	if (manager != 0)
	{
		manager->m_environments.Add(this);
	}
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return 1;
}

// The environment object.
void SeAudio_Wwise_Environment_Object::Reset()
{
	m_values.DestroyAll();
	m_sent.DestroyAll();
}

// an instance by name (or its own name with its stamp), set up and given its patron list
SePtr<SeInstanceNode> SeAudio_Wwise_Environment_DefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeAudio_Wwise_Environment_InstanceNode> instance;
	if (name == 0)
	{
		const char* const own = GetName();
		instance = SeCreateNode<SeAudio_Wwise_Environment_InstanceNode>(this, own, m_uid);
	}
	else
	{
		instance = SeCreateNode<SeAudio_Wwise_Environment_InstanceNode>(this, name);
	}
	InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	InstanceData(instance.Get());
	SeAudio_WwiseEnvironmentPatrons* const patrons = new SeAudio_WwiseEnvironmentPatrons();
	instance.Get()->m_pPatrons = patrons;
	return SePtr<SeInstanceNode>(instance.Get());
}

// every instance is triggered
void SeAudio_Wwise_Environment_DefinitionNode::OnTrigger()
{
	for (unsigned int i = 0; i < GetInstances()->GetSize(); ++i)
	{
		const SePtr<SeAudio_Wwise_Environment_InstanceNode> held = GetInstance(i);
		held.Get()->OnTrigger();
	}
}

// a node leaves the patrons (the last one moves into its place)
void SeAudio_Wwise_Environment_InstanceNode::RemovePatron(SeInstanceTransformNode* node)
{
	SeAudio_WwiseEnvironmentPatrons& patrons = *m_pPatrons;
	const unsigned int count = patrons.m_count;
	unsigned int i = 0;
	for (; i < count; ++i)
	{
		if (patrons[i].m_nodeId == node->m_uid)
		{
			break;
		}
	}
	if (i == count)
	{
		return;
	}
	patrons.RemoveAtSwap(i);
}

// the environment's mean effect over every listener, then (unused on the PC) the strongest
// environment of the definition
void SeAudio_Wwise_Environment_InstanceNode::UpdateListeners()
{
	SeAudio_Wwise_Environment_DefinitionNode* const definition =
		(m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0 ? 0 : static_cast<SeAudio_Wwise_Environment_DefinitionNode*>(m_pDefinition.Get());
	// The name is read only when there is NO definition, and a definition is not otherwise
	// required here; OnUpdate, the caller, has already checked both.
	if (definition == 0 && !definition->m_envName.IsEmpty())
	{
		return;
	}
	if (SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON == 0)
	{
		return;
	}
	SeDefinitionNode* const listeners = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->m_pListenerDefinition;
	const Se_TPointerArray<SeInstanceNode >* const instances = listeners->GetInstances();
	const unsigned int count = instances->GetSize();
	float total = 0.0f;
	for (unsigned int i = 0; i < count; ++i)
	{
		// the listeners are transform instances
		const SeInstanceTransformNode* const listener = static_cast<const SeInstanceTransformNode*>(instances->m_ppItems[i]);
		if (listener != 0)
		{
			total += GetEffectValue(listener->m_world);
		}
	}
	m_value = total == 0.0f || count == 0 ? 0.0f : total / static_cast<float>(count);
	float strongest = 0.0f;
	const Se_TPointerArray<SeInstanceNode >* const environments = definition->GetInstances();
	for (unsigned int i = 0; i < environments->GetSize(); ++i)
	{
		const SePtr<SeAudio_Wwise_Environment_InstanceNode> held = definition->GetInstance(i);
		const SeAudio_Wwise_Environment_InstanceNode* const environment = held.Get();
		if (environment != 0 && environment->m_value > strongest)
		{
			strongest = environment->m_value;
		}
	}
}

SeAudio_Wwise_Environment_Object::SeAudio_Wwise_Environment_Object()
{
	m_objectId = 0;
	m_pNode = 0;
}

SeAudio_Wwise_Environment_Object::~SeAudio_Wwise_Environment_Object()
{
	m_objectId = 0;
	m_values.DestroyAll();
	m_sent.DestroyAll();
	m_pNode = 0;
}

// a node joins the patrons with its environment object
void SeAudio_Wwise_Environment_InstanceNode::AddPatron(SeInstanceTransformNode* node)
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0 || m_pDefinition == 0 || node == 0)
	{
		return;
	}
	SeAudio_Wwise_EnvironmentPatron patron;
	patron.m_nodeId = node->m_uid;
	patron.m_pObject = SeAudio_WwiseManager::GetEnvironmentObject(node);
	m_pPatrons->Add(patron);
}

// an environment's value: updated when the environment has one, else added (at most five values;
// a zero value is not added)
void SeAudio_Wwise_Environment_Object::SetEnvironmentValue(unsigned int environment, float value)
{
	if (environment == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < m_values.m_count; ++i)
	{
		if (m_values[i].m_environment == environment)
		{
			m_values[i].m_value = value;
			return;
		}
	}
	if (m_values.m_count < 5 && value != 0.0f)
	{
		EnvironmentVal entry;
		entry.m_environment = environment;
		entry.m_value = value;
		m_values.Add(entry);
	}
}

// unless the values are the ones last sent: the object's environments cleared in Wwise, the zero
// values dropped, the rest kept as the last sent and sent
void SeAudio_Wwise_Environment_Object::SendValuesToWise()
{
	if (m_sent.m_count == m_values.m_count)
	{
		unsigned int i = 0;
		if (m_values.m_count == 0)
		{
			return;
		}
		while (m_values[i].m_value == m_sent[i].m_value && m_sent[i].m_environment == m_values[i].m_environment)
		{
			++i;
			if (m_values.m_count <= i)
			{
				return;
			}
		}
	}
	SlAudio_Wwise::SetEnvironmentsValues(m_objectId, 0, 0);
	for (unsigned int i = m_values.m_count; i != 0;)
	{
		--i;
		if (m_values[i].m_value == 0.0f)
		{
			m_values.RemoveAtSwap(i);
		}
	}
	if (m_values.m_count == 0)
	{
		m_values.m_count = 0;
	}
	m_sent.DestroyAll();
	for (unsigned int i = 0; i < m_values.m_count; ++i)
	{
		m_sent.Add(m_values[i]);
	}
	SlAudio_Wwise::SetEnvironmentsValues(m_objectId, m_values.m_pData, m_values.m_count);
}

int SeAudio_Wwise_Environment_InstanceNode::OnScheduledForDeletion()
{
	SeAudio_WwiseManager* const manager = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON;
	if (manager != 0)
	{
		Se_TPointerArray<SeAudio_Wwise_Environment_InstanceNode >& environments = manager->m_environments;
		if (environments.GetSize() == 0 || environments.m_ppItems != 0)
		{
			for (unsigned int i = 0; i < environments.GetSize(); ++i)
			{
				if (environments[i] == this)
				{
					environments.RemoveAtSwap(i);
					break;
				}
			}
		}
	}
	SeAudio_WwiseEnvironmentPatrons* const patrons = m_pPatrons;
	if (patrons != 0)
	{
		patrons->DestroyAll();
		delete patrons;
		m_pPatrons = 0;
	}
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

// every patron gets the effect at its node (0 for a node not shown) as this environment's value
void SeAudio_Wwise_Environment_InstanceNode::UpdatePatrons()
{
	SeAudio_Wwise_Environment_DefinitionNode* const definition =
		(m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0 ? 0 : static_cast<SeAudio_Wwise_Environment_DefinitionNode*>(m_pDefinition.Get());
	if (definition == 0 && !definition->m_envName.IsEmpty())
	{
		return;
	}
	SeAudio_WwiseEnvironmentPatrons& patrons = *m_pPatrons;
	for (unsigned int i = 0; i < patrons.m_count; ++i)
	{
		SeAudio_Wwise_Environment_Object* const object = patrons[i].m_pObject;
		const SeInstanceTransformNode* const node = object->m_pNode;
		if (node == 0)
		{
			continue;
		}
		float value = 0.0f;
		const unsigned int flags = node->m_nodeFlags;
		if ((flags & SeNodeBaseFlag_Enabled) != 0 && (flags & SeNodeBaseFlag_EnableUpdate) != 0)
		{
			value = GetEffectValue(node->m_world);
		}
		object->SetEnvironmentValue(definition->m_environmentId, value);
	}
}

// every patron's value of this environment set to 0
void SeAudio_Wwise_Environment_InstanceNode::StopProcessing()
{
	SeAudio_Wwise_Environment_DefinitionNode* const definition =
		(m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0 ? 0 : static_cast<SeAudio_Wwise_Environment_DefinitionNode*>(m_pDefinition.Get());
	if (definition == 0)
	{
		return;
	}
	SeAudio_WwiseEnvironmentPatrons& patrons = *m_pPatrons;
	for (unsigned int i = 0; i < patrons.m_count; ++i)
	{
		patrons[i].m_pObject->SetEnvironmentValue(definition->m_environmentId, 0.0f);
	}
}

void SeAudio_Wwise_Environment_InstanceNode::OnUpdate()
{
	SeAudio_Wwise_Environment_DefinitionNode* const definition =
		(m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0 ? 0 : static_cast<SeAudio_Wwise_Environment_DefinitionNode*>(m_pDefinition.Get());
	if (definition == 0)
	{
		return;
	}
	const SlStringT<char>& name = definition->m_envName;
	if (name.m_pData == 0 || name.m_pData[0] == '\0')
	{
		return;
	}
	if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0 || definition->m_environmentId == 0)
	{
		definition->m_environmentId = SlAudio_Wwise::GetIDFromString(name.AsChar());
	}
	UpdateListeners();
	if (m_value > 0.0f)
	{
		m_stopped = 0;
		UpdatePatrons();
	}
	if (m_value == 0.0f && m_stopped == 0)
	{
		m_stopped = 1;
		StopProcessing();
	}
}
