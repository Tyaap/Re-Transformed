// A collision definition finds its collision resource (by its own id) after loading. Its
// instances make a rigid body from it: the resource's shape (a mesh, box, sphere, cylinder or a
// group of them) with full friction and restitution, collision type 2 against everything, named
// after the node's leaf name, placed at the node's world matrix and added to the physics manager,
// static for a mesh and dynamic otherwise. The body is in the broad phase while the node updates
// (m_active) and takes part in dirty tracking (flag 0x8000). A dynamic node's movement is handed to
// its body as velocities worked out from the last two world matrices each time the world matrix
// changes (zero when they are too fast: a teleport); a static node is marked dirty while its body
// moves.
//
// CreateShape, the create helpers and
// SlBody::GetRateFromTransforms are descriptive names.
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeClockManager.h"
#include "SePhysics/Common/SeCollisionNode.h"
#include "SeSceneGraph/Common/SeGraphNode.h"

#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SePhysicsManager.h"
#include "SlPhysics/Common/SlPhysicsRigidBody.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlResourceCollision.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <new>
#include <string.h>
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

class SeMenu;

// the shapes and the body, made by the physics allocator
template SlCollShapeMesh* SlPhysicsAllocator::Construct<SlCollShapeMesh >();
template SlRigidBody* SlPhysicsAllocator::Construct<SlRigidBody >();

SE_RTTI* SeDefinitionCollisionNode::GetSE_RTTI() const  // 0x00529CE0
{
	return &SeDefinitionCollisionNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionCollisionNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionCollisionNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionCollisionNode::GetManager() const  // 0x00529CF0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionCollisionNode::GetManagerListVisible()  // 0x00529D10
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionCollisionNode::GetMetaFileSerialise() const  // 0x00529D20
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionCollisionNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00529D30
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeInstanceCollisionNode::GetSE_RTTI() const  // 0x00529D40
{
	return &SeInstanceCollisionNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceCollisionNode::GetSE_RTTIPtr() const
{
	return &SeInstanceCollisionNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceCollisionNode::GetManager() const  // 0x00529D50
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceCollisionNode::GetManagerListVisible()  // 0x00529D70
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceCollisionNode::GetMetaFileSerialise() const  // 0x00529D80
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceCollisionNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00529D90
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// SeDefinitionCollisionNode

SeDefinitionCollisionNode::SeDefinitionCollisionNode()
{
	m_pResource = 0;
}

void SeDefinitionCollisionNode::OnDelete()
{
	m_pResource = 0;
	SeDefinitionNode::OnDelete();
}

// SeInstanceCollisionNode
SeInstanceCollisionNode::SeInstanceCollisionNode()
{
	m_pBody = 0;
	m_collisionCount = 0;
	if (m_pBody != 0)
	{
		m_pBody = 0;
	}
	m_active = 0;
}

// the body is in the broad phase while the node updates and takes part in dirty tracking
void SeInstanceCollisionNode::UpdateCollisionEnabled()
{
	SlRigidBody* const body = m_pBody;
	if (body != 0)
	{
		body->SetActive((m_active != 0 && (m_nodeFlags & SeNodeBaseFlag_InGraph) != 0));
	}
}

void SeInstanceCollisionNode::OnRemovedFromGraph()
{
	SeInstanceTransformNode::OnRemovedFromGraph();
	UpdateCollisionEnabled();
}

void SeInstanceCollisionNode::OnActivateUpdate()
{
	m_active = 1;
	UpdateCollisionEnabled();
}

void SeInstanceCollisionNode::OnDeactivateUpdate()
{
	m_active = 0;
	UpdateCollisionEnabled();
}

// a shape from its description (see SlResourceCollision.h); none for none or an unknown type
SlCollShape* SeInstanceCollisionNode::CreateShape(void* data, int type)
{
	SlCollShapeGroup* group = 0;
	if (data != 0)
	{
		if (type == SlResourceCollision::kShape_Mesh)
		{
			SlCollShapeMesh* const mesh = SlPhysicsAllocator::Construct<SlCollShapeMesh>();
			mesh->SetResource(static_cast<SlResourceMesh*>(data));
			return mesh;
		}
		if (type == SlResourceCollision::kShape_Box)
		{
			const SlCollisionBoxDesc* const desc = static_cast<const SlCollisionBoxDesc*>(data);
			return SlCollShapeBox::CreateBox(SlSimdMath::SlVector4(SlSimdMath::SlVec(desc->m_halfExtents[0], desc->m_halfExtents[1], desc->m_halfExtents[2], 0.0f)));
		}
		if (type != 2)
		{
			if (type == SlResourceCollision::kShape_Sphere)
			{
				SlCollShapeSphere* const sphere = SlPhysicsAllocator::Construct<SlCollShapeSphere>();
				sphere->m_radius = static_cast<const SlCollisionSphereDesc*>(data)->m_radius;
				return sphere;
			}
			if (type == SlResourceCollision::kShape_Cylinder)
			{
				SlCollShapeCylinder* const cylinder = SlPhysicsAllocator::Construct<SlCollShapeCylinder>();
				const SlCollisionCylinderDesc* const desc = static_cast<const SlCollisionCylinderDesc*>(data);
				cylinder->m_radius = desc->m_radius;
				cylinder->m_axis = 1;
				cylinder->m_halfHeight = desc->m_halfHeight;
				return cylinder;
			}
			if (type == SlResourceCollision::kShape_Group)
			{
				group = SlPhysicsAllocator::Construct<SlCollShapeGroup>();
				const SlCollisionGroupDesc* const desc = static_cast<const SlCollisionGroupDesc*>(data);
				for (unsigned int i = 0; i < desc->m_count; ++i)
				{
					group->AddShape(desc->m_pTransforms[i], CreateShape(desc->m_pShapes[i], desc->m_pTypes[i]));
				}
			}
		}
	}
	return group;
}

// the body made once the definition is known; then the body follows the world matrix
int SeInstanceCollisionNode::OnPostLoadResolve()
{
	int resolved = SeInstanceTransformNode::OnPostLoadResolve();
	if (m_pBody == 0)
	{
		resolved &= OnCreatePhysics(GetDefinitionPtr<SeDefinitionCollisionNode*>());
	}
	if (resolved != 0)
	{
		OnUpdatedWorldMatrix();
	}
	return resolved;
}

void SeInstanceCollisionNode::OnDelete()
{
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->RemoveBody(m_pBody);
	SlPhysicsAllocator::Destruct(m_pBody);
	m_pBody = 0;
	SeInstanceNode::OnDelete();
}

// a dynamic node's body moves at the velocity between the previous world matrix and this one
// (none when that is over 200 m/s or about 31.6 rad/s)
void SeInstanceCollisionNode::OnUpdatedWorldMatrix()
{
	if (m_pBody != 0 && m_isDynamic == 0)
	{
		const float frameTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		const float invFrameTime = frameTime == 0.0f ? 0.0f : 1.0f / frameTime;
		SlSimdMath::SlVector4 timeScale;
		SlSimdMath::SlVec(_mm_set_ss(invFrameTime)).Store(&timeScale.X());
		if (m_pPreviousWorld == 0)
		{
			m_pPreviousWorld = new (0x10) SlSimdMath::SlMatrix4;
			SlSimdMath::CopyMatrix(*m_pPreviousWorld, m_world);
		}
		SlPhysTransformRate rate;
		m_pBody->GetRateFromTransforms(m_world, *m_pPreviousWorld, timeScale, rate);
		const float linearSq = SlSimdMath::LengthSq3(SlSimdMath::SlVec(rate.m_linear)).X();
		const float angularSq = SlSimdMath::LengthSq3(SlSimdMath::SlVec(rate.m_angular)).X();
		if (linearSq > 40000.0f || angularSq > 1000.0)
		{
			m_pBody->SetLinearVelocity(g_SlVector4_Zero);
			m_pBody->SetAngularVelocity(g_SlVector4_Zero);
		}
		else
		{
			m_pBody->SetAngularVelocity(rate.m_angular);
			m_pBody->SetLinearVelocity(rate.m_linear);
		}
		m_pBody->SetWorldTransform(m_world);
	}
}

// the collision resource with the node's id
int SeDefinitionCollisionNode::OnPostLoadResolve()
{
	void* found;
	SlResourceCollision* const resource = static_cast<SlResourceCollision*>(
		*SlResourceDatabase_GetResourceInto(&found, m_uid, SlStringIdHash<20>::Calc("SlResourceCollision", kFnvOffsetBasis) >> 4, 1));
	if (resource != 0)
	{
		m_pResource = resource;
		return 1;
	}
	return 0;
}

// the body for the definition's collision resource (see the file comment); 0 without one
int SeInstanceCollisionNode::OnCreatePhysics(SeDefinitionCollisionNode* definition)
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	if (definition == 0)
	{
		return 0;
	}
	SlResourceCollision* const resource = definition->m_pResource;
	if (resource == 0)
	{
		return 0;
	}

	SlCollShape* const shape = CreateShape(resource->m_pShapeData, resource->m_shapeType);
	shape->m_friction = 1.0f;
	shape->m_restitution = 1.0f;
	shape->m_collisionType = 2;
	shape->m_collisionFlags = 0xFFFFFFFF;

	SlRigidBody* const body = SlPhysicsAllocator::Construct<SlRigidBody>();
	body->SetShape(shape);
	body->m_userFlags = 0;
	body->m_collisionEnabled = 1;
	body->m_pUserData = 0;
	body->m_stateFlags |= SlCollisionObjectBase::kState_KeepInBroadphase;

	// named after the node's short name
	const char* const leaf = GetShortName();
	body->SetName(leaf);

	body->SetActive(m_active);
	body->SetWorldTransform(m_world);
	if (resource->m_shapeType == SlResourceCollision::kShape_Mesh)
	{
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->AddStaticBody(body);
		m_isDynamic = 0;
	}
	else
	{
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->AddDynamicBody(body);
		m_isDynamic = 1;
	}
	if (m_pBody != 0)
	{
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->RemoveBody(m_pBody);
		SlPhysicsAllocator::Destruct(m_pBody);
		m_pBody = 0;
	}
	m_pBody = body;
	m_collisionCount = 0;
	return 1;
}

// a static node is dirty while its body moves
void SeInstanceCollisionNode::OnUpdate()
{
	const SlRigidBody* const body = m_pBody;
	if (body != 0 && m_isDynamic == 0)
	{
		if (SlSimdMath::LengthSq3(SlSimdMath::SlVec(body->m_velocity.m_linear)).X() > 0.001f
			|| SlSimdMath::LengthSq3(SlSimdMath::SlVec(body->m_velocity.m_angular)).X() > 0.001f)
		{
			SignalDirty();
		}
	}
}

SePtr<SeInstanceNode> SeDefinitionCollisionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceCollisionNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceCollisionNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeInstanceCollisionNode>(this, ownName, m_uid);
	}
	SeInstanceCollisionNode* const node = instance.Get();
	InstanceDataAndHeirarchy(node, parent, flags);
	InstanceData(node);
	return SePtr<SeInstanceNode>(node);
}

void SeDefinitionCollisionNode::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x0052AA20
{
	m_SE_RTTI.m_managerListVisible = 0;
	m_SE_RTTI.m_pszNamePrefix = "SE_COLLISION_";
}

void SeInstanceCollisionNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x00529F10 folded on PC with SeInstanceCollisionNode::OnRemovedFromGraph
void SeInstanceCollisionNode::OnAddedToGraph()
{
	SeInstanceTransformNode::OnRemovedFromGraph();
	UpdateCollisionEnabled();
}
