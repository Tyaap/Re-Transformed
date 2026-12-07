#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "GameEffectParticleSystem.h"
#include "Libraries/Race/Source/Inventory.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerGhost.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionObjectClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

void RacerGhost::SetServiceObject(void* object)
{
	m_pRacer = static_cast<Racer*>(object);
}

// The ghost while its racer is set and it is on: the lives shown (the racer stats) light that many
// of the three life nodes (flag 2), and the effect height moves towards 0.15 (-0.1 for a plane) at
// five units a second, the effect placed that high. Disabling stops both effects and hides the
// ghost's model.
void RacerGhost::Disable()
{
	if (m_enabled == 0)
	{
		return;
	}
	GameEffectParticleSystem* const ghost = &m_ghostEffect;
	ghost->Stop();
	GameEffectParticleSystem* const intoGhost = &m_intoGhostEffect;
	intoGhost->Stop();
	SeInstanceTransformNode* const model = m_pModel.Get();
	m_enabled = 0;
	if (model != 0)
	{
		model->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
}

void RacerGhost::UpdateLifeContainer()
{
	for (int i = 0; i < 3; ++i)
	{
		SeInstanceNode* const node = m_lifeNodes[i].Get();
		if (node == 0)
		{
			continue;
		}
		if (i < static_cast<int>(m_livesShown))
		{
			node->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
		}
		else
		{
			node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
		}
	}
}

RacerGhost::RacerGhost()
{
	m_trailLength = 1.0f;
	m_trailLengthBoat = 1.0f;
	m_pRacer = 0;
	m_trailLengthPlane = 1.0f;
	m_livesShown = 0;
	m_enabled = 0;
	m_height = 0.0f;
}

// The hearts and the ghost model leave the graph, and both effects are destroyed.
RacerGhost::~RacerGhost()
{
	for (int i = 0; i < 3; ++i)
	{
		if (m_lifeNodes[i].Get() != 0)
		{
			m_lifeNodes[i]->RemoveFromGraph(1);
		}
	}
	if (m_pModel.Get() != 0)
	{
		m_pModel->RemoveFromGraph(1);
	}
	// two separate particle-system members, not an array; member names guessed from these locals.
	GameEffectParticleSystem* const ghost = &m_ghostEffect;
	ghost->Destroy();
	GameEffectParticleSystem* const intoGhost = &m_intoGhostEffect;
	intoGhost->Destroy();
}

// The vehicle lengths come from the collision shapes, the effects are made on the racer's shadow
// node and stopped, and the ghost starts off. With a model, the three heart entity names are
// hashed and the results go unused.
void RacerGhost::InitialiseService()
{
	if (m_pRacer == 0)
	{
		return;
	}
	if (m_pModel.Get() != 0)
	{
		const unsigned int bottom = SlStringIdHash<84>::Calc("assets/default/gamemodes/scenes/heart_bottom_entity.mb:se_entity_heart_bottom.model", kFnvOffsetBasis);
		const unsigned int middle = SlStringIdHash<84>::Calc("assets/default/gamemodes/scenes/heart_middle_entity.mb:se_entity_heart_middle.model", kFnvOffsetBasis);
		const unsigned int top = SlStringIdHash<78>::Calc("assets/default/gamemodes/scenes/heart_top_entity.mb:se_entity_heart_top.model", kFnvOffsetBasis);
		(void)bottom;
		(void)middle;
		(void)top;
	}
	const SlCollShape* shape = m_pRacer->m_models[::eVehicleType_Car].m_pBody->m_pShape;
	if (shape->m_shapeType == SlCollShape::kShape_Group)
	{
		const SlAABB_CE& bounds = static_cast<const SlCollShapeGroup*>(shape)->m_localAABB;
		m_trailLength = bounds.m_extent.Z() - bounds.m_centre.Z();
	}
	shape = m_pRacer->m_models[::eVehicleType_Boat].m_pBody->m_pShape;
	if (shape->m_shapeType == SlCollShape::kShape_Group)
	{
		const SlAABB_CE& bounds = static_cast<const SlCollShapeGroup*>(shape)->m_localAABB;
		m_trailLengthBoat = bounds.m_extent.Z() - bounds.m_centre.Z();
	}
	shape = m_pRacer->m_models[::eVehicleType_Plane].m_pBody->m_pShape;
	if (shape->m_shapeType == SlCollShape::kShape_Group)
	{
		const SlAABB_CE& bounds = static_cast<const SlCollShapeGroup*>(shape)->m_localAABB;
		m_trailLengthPlane = bounds.m_extent.Z() - bounds.m_centre.Z();
	}

	GameEffectParticleSystem* const ghost = &m_ghostEffect;
	ghost->Destroy();
	ghost->OnInstance(0, "SeDefinitionParticleSystem_GHOST_01", 0, 1);
	ghost->Reparent(m_pRacer->GetShadowNode().Get());
	ghost->Stop();

	GameEffectParticleSystem* const intoGhost = &m_intoGhostEffect;
	intoGhost->Destroy();
	intoGhost->OnInstance(0, "SeDefinitionParticleSystem_INTOGHOST_01", 0, 1);
	intoGhost->Reparent(m_pRacer->GetShadowNode().Get());
	intoGhost->Stop();

	m_height = 0.0f;
	m_livesShown = 0;
	UpdateLifeContainer();
	m_enabled = 1;
	Disable();
}

void RacerGhost::UpdateService(float dt)
{
	if (m_pRacer == 0 || m_enabled == 0)
	{
		return;
	}
	const RacerStats* const stats = m_pRacer->m_pRacerStats;
	if (stats != 0)
	{
		m_livesShown = stats->m_ghostLives;
	}
	UpdateLifeContainer();
	const float target = m_pRacer->m_driveMode == ::eDriveMode_Plane ? -0.1f : 0.15f;
	SlMoveTowards(&m_height, target, dt * 5.0f);
	SlSimdMath::SlVector4 height(SlSimdMath::SlVec(0.0f, m_height, 0.0f, 1.0f));
	GameEffectParticleSystem* const ghost = &m_ghostEffect;
	ghost->SetParticleSystemWorldTransform(height, 0);
}

// The ghost model follows the racer at 0.6 scale, 0.3 below and behind it by the vehicle's length
// plus 0.2, on the identity frame raised by 0.9 of the racer's node up row.
void RacerGhost::UpdateTransform()
{
	SeInstanceTransformNode* const model = m_pModel.Get();
	if (model == 0)
	{
		return;
	}
	float length = m_trailLength;
	const int mode = m_pRacer->m_driveMode;
	if (mode == ::eDriveMode_Boat)
	{
		length = m_trailLengthBoat;
	}
	if (mode == ::eDriveMode_Plane)
	{
		length = m_trailLengthPlane;
	}
	// scaled to 0.6, behind the racer by the trail's length
	const SlSimdMath::SlVec scale = SlSimdMath::SplatX(SlSimdMath::SlVec(_mm_set_ss(0.6f)));
	const SlSimdMath::SlMat local(scale * SlSimdMath::SlVec(1.0f, 0.0f, 0.0f, 0.0f), scale * SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f),
		scale * SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f), SlSimdMath::SlVec(0.0f, -0.3f, -length - 0.2f, 1.0f));
	SlSimdMath::SlMat frame(g_SlMatrix4_Identity);
	const SlSimdMath::SlVector4 lift = SlSimdMath::SimdFloat(0.9f);
	{
		const SePtr<SeInstanceNode > racerNode = m_pRacer->GetNode();
		const SlSimdMath::SlVector4& up = static_cast<SeInstanceTransformNode*>(racerNode.Get())->m_local.row[1];
		frame.r[3] = SlSimdMath::SplatX(SlSimdMath::SlVec(lift)) * SlSimdMath::SlVec(up) + frame.r[3];
	}
	SlSimdMath::Multiply(local, frame).Store(model->m_local);
	model->m_bLocalChanged = 1;
	model->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		SlSimdMath::CopyMatrix(model->m_initialMatrix, model->m_local);
	}
}

// The ghost comes on: effects started, model shown, the racer's weapon taken, and the lives left
// from the three (the count is the lives lost).
void RacerGhost::Enable(unsigned int count)
{
	if (m_enabled != 0)
	{
		return;
	}
	m_enabled = 1;
	m_ghostEffect.Start(0.0f);
	m_intoGhostEffect.Start(0.0f);
	SeInstanceTransformNode* const model = m_pModel.Get();
	if (model != 0)
	{
		model->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
	Inventory* const inventory = static_cast<Inventory*>(m_pRacer->m_services.GetService(ServiceHash_INVENTORY));
	if (inventory != 0)
	{
		inventory->RemoveWeapon(0);
	}
	RacerStats* const stats = m_pRacer->m_pRacerStats;
	if (stats != 0)
	{
		stats->m_ghostLives = 0;
	}
	m_livesShown = static_cast<unsigned char>(3 - (count < 3 ? count : 3));
	UpdateLifeContainer();
}
