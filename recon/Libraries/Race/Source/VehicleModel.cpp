#include "VehicleModel.h"
#include "Libraries/Race/Source/RacingGame/CollisionMaterial.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "SlPhysics/Common/Car/CarTyreMarks.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeGraphNodeVisit.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeCore/Common/SeNodeRelease.h"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SlMaths/Common/SlQuaternionSimd.h"
#include "SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/RacingGame/BallOnChain.h"
#include "Libraries/Race/Source/RacingGame/NovicePilotsAid.h"
#include "Racer.h"
#include "GameConfig.h"
#include "SlMaths/Common/SlVector4.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Race/Source/RacingGame/AnimationProcNode.h"
#include "Animator.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "SlPhysics/Common/Car/SlCarWheel.h"
#include "SlPhysics/Common/Shared/CarArcadeDrift.h"
#include "RacerParams.h"
#include "SlPhysics/Common/Boat/SlBoatBuoyancy.h"
#include "Libraries/Water/Common/WaterTrailTypes.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SeCore/Common/SeTickRate.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "SlPhysics/Common/Car/CarDriveLine.h"
#include "SlPhysics/Common/Car/CarEngine.h"
#include "SlPhysics/Common/Boat/SlBoatOutboardMotor.h"
#include "SlPhysics/Common/Aeroplane/SlAeroplaneDrift.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "Libraries/Race/Source/RacingGame/RacerCollisionListener.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SeCore/Common/SePtrBase.h"
#include "SlRender/Common/SlRenderAllocator.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlModel/Common/SlModel.h"
#include "GameDatabase.h"
#include "SlMaths/Common/SlMathUtils.h"
#include "SlPhysics/Common/Car/SlCarSetupSaveLoad.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlPhysics/Common/Car/SlCarSetup.h"
#include "GameManager.h"
#include "SeSceneGraph/Common/SeLocator.h"
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SeCreateNode.h"
#include "BoatShadow.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SeRender/Common/SeEntity.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoPlatformRegion.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "SlRender/Common/SlSampler.h"
#include "SlRender/Common/SlTexture.h"
#include "SlCore/Common/SlDebug.h"
#include "Driver.h"
#include "Libraries/Race/Source/RacingGame/CarSkidMarks.h"
#include "GenHashTable_AnimationHashes.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/RacingGame/SurfaceType.h"
#include "Libraries/Race/Source/RacingGame/eVehicleTypes.h"
#include "SlMaths/Common/SlMatrix4Helpers.h"
#include "VehicleAudioTweaks.h"
#include <math.h>
#include <new>
#include <windows.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "GenHashTable_TextHashes.h"

class half;
class sAnimStateInfo;

// Lights, tank tracks and the transform. The brake / reverse light: a state (0 off, 1 braking,
// 2 reversing, 3 fading out, 4 flashing), its level (the flash direction m_lightFlash) and the
// light material handed to the render thread with the brake and reverse colours behind it (0x24
// bytes). The tank tracks scroll and hand their material (with the scroll behind it) the same way.

namespace
{
	float kTrackScrollRate = 3.0f;  // 0x00B8D530 (writable)
	const float kLightRate = 8.0f;

	const unsigned int kNoRay = 0xFFFFFFFF;

	// the Dreamcast logo textures a model carries, by colour (the texture names); the locale region picks one
	enum
	{
		kLogo_Orange = 0,
		kLogo_Red = 1,
		kLogo_Blue = 2
	};

	// what UpdateTankTracks hands the render thread: the track material and the scroll behind it
	struct TankTrackTask
	{
		VehicleMaterial m_material;
		unsigned int m_reserved;
		float m_scroll;
		float m_rate;  // not in the original: the scroll's speed (a second), to draw it at the frame's time
		unsigned int m_tick;  // not in the original: the update's tick (SeTickRate::g_simTick)
	};

	// what UpdateBrakeLights hands the render thread: the light material, the brake and reverse colours, and (not in
	// the original) the level's speed (a second)
	struct LightTask
	{
		VehicleMaterial m_material;
		unsigned int m_colours[2];
		float m_rate;
		unsigned int m_tick;
	};

	// not in the original: the render thread draws the vehicle's lights and tank tracks at the frame's time (the level
	// or scroll moved on by its speed x the frame's offset from the update that sent them, at its tick)
	float VehicleModel_FrameOffset(unsigned int tick)
	{
		return SeTickRate::ClampFrameOffset(SeTickRate::FrameOffsetSince(tick));
	}

	// the task data (the original's 36 bytes from the member, then the speed and the tick), plain bytes as the
	// original copies them (never a constructed VehicleMaterial: its destructor would release the material the bytes
	// point at)
	struct VehicleTaskData
	{
		unsigned char m_member[offsetof(LightTask, m_rate)];
		float m_rate;
		unsigned int m_tick;
	};
	static_assert(sizeof(TankTrackTask) == sizeof(VehicleTaskData) && sizeof(LightTask) == sizeof(VehicleTaskData) &&
		offsetof(TankTrackTask, m_rate) == offsetof(VehicleTaskData, m_rate), "task layout");
	void VehicleModel_FillTask(VehicleTaskData& task, const void* member, float rate)
	{
		memcpy(task.m_member, member, sizeof(task.m_member));
		task.m_rate = rate;
		task.m_tick = SeTickRate::g_simTick;
	}
}

// Resetting at a transform: the body is placed (SetWorldTransform, with the rotation rows of the matrix and the position),
// its velocities zeroed
// (waking it), and when asked validated (a car: ValidateResetPosition(flags, 2); a plane: its reset; a boat:
// ValidateResetPosition(flags, -1));
// the balls on chains reset and the model is told. A car's ten wheel records take the turn of their physics wheel (4 = none;
// the wheel's own
// turn, the turn it heads for); the tyre marks break their strips.

int g_VehicleModel_SkidMarkWheels[10] = {
	0, 1, 2, 3, 4, 4, 4, 4,
	4, 4
};  // 0x00B8D490
int g_VehicleModel_WheelPairs[10][2] = { { 0, 4 },{ 1, 4 },{ 2, 4 },{ 3, 4 },{ 0, 1 },{ 2, 3 },{ 2, 0 },{ 3, 1 },{ 2, 0 },{ 3, 1 } }; // 0x00B8D4B8
unsigned int g_SuspensionType3Hash = DESC_Suspension_Type3;  // 0x00B8D524
float g_VehicleModel_TurnRate = 5.0f;  // 0x00B8D528
float g_VehicleModel_YawCounterSteer = 0.17453292f;  // 0x00B8D52C

unsigned int g_WishboneHash = SlStringIdHash<9>::Calc("Wishbone", kFnvOffsetBasis);  // 0x00C4BD40
unsigned int g_SwingarmHash = SlStringIdHash<9>::Calc("Swingarm", kFnvOffsetBasis);  // 0x00C4BD44
unsigned int g_DoubleForkBaseHash = SlStringIdHash<15>::Calc("DoubleForkBase", kFnvOffsetBasis);  // 0x00C4BD48

float CarWheel::GetSkidLeftWidth() const
{
	return m_slideGrip > m_slideSkid ? m_slideGrip : m_slideSkid;
}

float CarWheel::GetSkidRightWidth() const
{
	return m_slideGrip > m_spinSkid ? m_slideGrip : m_spinSkid;
}

// every rotating part (props, rudders, wing flaps, thrusters) stops at angle 0.
void VehicleModel::ResetRotations()
{
	for (int i = 0; i < 4; ++i)
	{
		m_props[i].m_angle = 0.0f;
		m_props[i].m_speed = 0.0f;
		m_rudders[i].m_angle = 0.0f;
		m_rudders[i].m_speed = 0.0f;
		m_wingFlaps[i].m_angle = 0.0f;
		m_wingFlaps[i].m_speed = 0.0f;
		m_thrusters[i].m_angle = 0.0f;
		m_thrusters[i].m_speed = 0.0f;
	}
}

void VehicleModel::OnPostIntegrate(float dt)
{
	for (unsigned int i = 0; i < 2; ++i)
	{
		BallOnChain* const ball = m_pBalls[i];
		if (ball != 0)
		{
			ball->Update(dt);
		}
	}
}

void VehicleModel::resetSkidMarks()
{
	CarTyreMarks* const marks = m_pTyreMarks;
	if (marks != 0)
	{
		marks->Reset();
	}
}

unsigned int VehicleModelSetup_Hash(const void* setup, unsigned int hash)
{
	const char* const bytes = static_cast<const char*>(setup);
	for (unsigned int i = 0; i < 84; ++i)
	{
		hash = (hash * kFnvPrime) ^ bytes[i];
	}
	return hash;
}

void VehicleModel::UpdateShadow()
{
	if (m_type != eVehicleType_Car && m_pShadow != 0 && m_pEntity != 0)
	{
		m_pShadow->Update(m_shadowMatrix);
	}
}

// the pivot locator's offset from the root, in the root's frame
void VehicleModel::GetPivotOffset(SlSimdMath::SlVector4& offset)
{
	using namespace SlSimdMath;
	SlVec(cZero).Store(offset);
	const SeInstanceLocatorNode* const pivot = m_pPivot;
	if (pivot == 0)
	{
		return;
	}
	const SlVec d = SlVec(pivot->m_world.row[3]) - m_pEntity->m_world.row[3];
	d.Store(offset);
	InverseRotate(d, m_pEntity->m_world).Store(offset);
}

// every transform node under the model updates its world transform, depth first through the
// first children and the siblings
void VehicleModel_VisitTransformNodes(SeInstanceTransformNode* node)
{
	node->OnUpdateWorldTransform();
	SeGraphNode* const child = node->m_pFirstChild.Get();
	if (child != 0 && child->DerivesFrom(SeInstanceTransformNode::m_SE_RTTI) != 0)
	{
		VehicleModel_VisitTransformNodes(static_cast<SeInstanceTransformNode*>(node->m_pFirstChild.Get()));
	}
	SeGraphNode* const sibling = node->m_pNextSibling.Get();
	if (sibling != 0 && sibling->DerivesFrom(SeInstanceTransformNode::m_SE_RTTI) != 0)
	{
		VehicleModel_VisitTransformNodes(static_cast<SeInstanceTransformNode*>(node->m_pNextSibling.Get()));
	}
}

void VehicleModel::RemoveFromWorld()
{
	for (unsigned int i = 0; i < 2; ++i)
	{
		BallOnChain* const ball = m_pBalls[i];
		if (ball != 0)
		{
			ball->RemoveFromWorld();
		}
	}
	if (m_pEntity.Get() != 0)
	{
		SlDebugPrintfNoLevel("VehicleModel::RemoveFromWorld() %s\n", m_pEntity.Get()->GetShortName());
		m_pEntity.Get()->RemoveFromGraph(1);
	}
	SlBody* const body = m_pBody;
	if (body != 0)
	{
		body->SetActive(false);
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->RemoveBody(m_pBody);
	}
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Remove(&m_rayGroup);
}

// a car takes the velocity as a change and matches its drive line; a plane (type 2) and a boat
// set it directly; the balls on chains reset
void VehicleModel::SetLinVelocity(const SlSimdMath::SlVector4& velocity)
{
	if (m_type == eVehicleType_Car)
	{
		static_cast<CarPhysics*>(m_pBody)->SetLinearVelocityChange(velocity);
		static_cast<CarPhysics*>(m_pBody)->SetDriveLineToMatchSpeed();
	}
	else if (m_type == eVehicleType_Boat)
	{
		m_pBody->SetLinearVelocity(velocity);
		static_cast<BoatPhysics*>(m_pBody)->SetDriveLineToMatchSpeed();
	}
	else if (m_type == eVehicleType_Plane)
	{
		m_pBody->SetLinearVelocity(velocity);
	}
	else
	{
		m_pBody->SetLinearVelocity(velocity);
	}
	for (unsigned int i = 0; i < 2; ++i)
	{
		BallOnChain* const ball = m_pBalls[i];
		if (ball != 0)
		{
			ball->Reset();
		}
	}
}

void VehicleModel::ResetAtTransform(const SlSimdMath::SlVector4& position, const SlSimdMath::SlMatrix4& rotation, unsigned int flags,
	unsigned int validate)
{
	SlBody* const body = m_pBody;
	if (body != 0)
	{
		SlSimdMath::SlMatrix4 transform = rotation;
		transform.row[3] = position;
		body->SetWorldTransform(transform);
		m_pBody->SetAngularVelocity(g_SlVector4_Zero);
		m_pBody->SetLinearVelocity(g_SlVector4_Zero);
		if (validate != 0)
		{
			const int type = m_type;
			switch (type)
			{
			case eVehicleType_Car:
				static_cast<CarPhysics*>(m_pBody)->ValidateResetPosition(flags, 2);
				break;
			case eVehicleType_Plane:
				m_pBody->Reset();
				break;
			case eVehicleType_Boat:
				static_cast<BoatPhysics*>(m_pBody)->ValidateResetPosition(flags, 0xFFFFFFFF);
				break;
			}
		}
		for (unsigned int i = 0; i < 2; ++i)
		{
			BallOnChain* const ball = m_pBalls[i];
			if (ball != 0)
			{
				ball->Reset();
			}
		}
		SeInstanceTransformNode* const root = m_pEntity;
		if (root != 0)
		{
			root->OnUpdateWorldTransform();
		}
	}
	if (m_type == eVehicleType_Car)
	{
		for (unsigned int i = 0; i < 10; ++i)
		{
			const int wheel = g_VehicleModel_SkidMarkWheels[i];
			m_wheels[i].m_turn = wheel == 4 ? 0.0f : static_cast<CarPhysics*>(m_pBody)->m_pWheels[wheel]->m_angle;
		}
	}
	CarTyreMarks* const marks = m_pTyreMarks;
	if (marks != 0)
	{
		marks->BreakStrip();
	}
}

// the light material's colour times its level (below 0 nothing, up to 1 itself, from 1 the boost)
// into the material's constant buffer slot, at half the record's offset
void VehicleModel::OnUpdateVehicleMaterials(SlRenderContext& context, void* data)
{
	const VehicleMaterial* const record = static_cast<const VehicleMaterial*>(data);
	if (m_pEntity == 0 || record == 0 || record->m_pMaterial.Get() == 0)
	{
		return;
	}
	// not in the original: the level at the frame's time, kept in 0..2 (flashing runs to 2; above 1 draws as 1)
	float level = record->m_level;
	const float rate = static_cast<const LightTask*>(data)->m_rate;
	const float offset = rate != 0.0f ? VehicleModel_FrameOffset(static_cast<const LightTask*>(data)->m_tick) : 0.0f;
	if (offset != 0.0f)
	{
		level += rate * offset;
		level = level < 0.0f ? 0.0f : (level > 2.0f ? 2.0f : level);
		++SeTickRate::g_statVehicleFrames;
	}
	// the colour's components in 0..1 (converted before the clamp)
	const float red = static_cast<float>(record->m_colour.Red()) / 255.0f;
	const float green = static_cast<float>(record->m_colour.Green()) / 255.0f;
	const float blue = static_cast<float>(record->m_colour.Blue()) / 255.0f;
	// the level clamped to 0..1; at full level the boost multiplier applies
	const float clamped = level < 0.0f ? 0.0f : (level > 1.0f ? 1.0f : level);
	const float scale = (clamped < 1.0f ? 1.0f : record->m_boost) * clamped;
	const unsigned int slot = record->m_slot;
	SlConstantBuffer* buffer = slot < 8 ? record->m_pMaterial->m_pConstantBuffers[slot] : 0;
	float* const constants = buffer != 0 ? buffer->Lock(context) : 0;
	// the offset is twice the byte offset of the colour in the buffer
	float* const colour = reinterpret_cast<float*>(reinterpret_cast<unsigned char*>(constants) + (record->m_offset >> 1));
	colour[0] = scale * red;
	colour[1] = scale * green;
	colour[2] = scale * blue;
	buffer = slot < 8 ? record->m_pMaterial->m_pConstantBuffers[slot] : 0;
	if (buffer != 0)
	{
		buffer->Unlock();
	}
}

// the tracks' scroll (wrapped to 0..1) into the material's constant buffer slot, at half the
// material's offset plus 8
void VehicleModel::OnUpdateTankTrackMaterials(SlRenderContext& context, void* data)
{
	const TankTrackTask* const task = static_cast<const TankTrackTask*>(data);
	if (m_pEntity == 0 || task == 0 || task->m_material.m_pMaterial.Get() == 0)
	{
		return;
	}
	// not in the original: the scroll at the frame's time
	float moved = task->m_scroll;
	const float offset = task->m_rate != 0.0f ? VehicleModel_FrameOffset(task->m_tick) : 0.0f;
	if (offset != 0.0f)
	{
		moved += task->m_rate * offset;
		++SeTickRate::g_statVehicleFrames;
	}
	const float scroll = static_cast<float>(fmod(static_cast<double>(moved), 1.0));
	const unsigned int slot = task->m_material.m_slot;
	float* const constants = task->m_material.m_pMaterial->LockConstants(context, slot);
	// the offset is twice the byte offset of the colour; the scroll is its z
	reinterpret_cast<float*>(reinterpret_cast<unsigned char*>(constants) + (task->m_material.m_offset >> 1))[2] = scroll;
	task->m_material.m_pMaterial->UnlockConstants(task->m_material.m_slot);
}

// SlPhysicsAllocator::Construct<T>: the physics allocator's memory (alignment 0x10), constructed
void* SlPhysicsAllocator_ConstructCarPhysics()
{
	void* const memory = SlPhysicsAllocator::ms_pAllocateFunc(sizeof(CarPhysics), 16);
	return new (memory) CarPhysics();
}

void* SlPhysicsAllocator_ConstructBoatPhysics()
{
	void* const memory = SlPhysicsAllocator::ms_pAllocateFunc(sizeof(BoatPhysics), 16);
	return new (memory) BoatPhysics();
}

void* SlPhysicsAllocator_ConstructAeroplane()
{
	void* const memory = SlPhysicsAllocator::ms_pAllocateFunc(sizeof(SlAeroplane), 16);
	return new (memory) SlAeroplane();
}

// where a wheel sits on its ray of the group. The ray's first hit flagged in
// material word 0 (bit 0) that hit something puts it at the hit (no nearer than the minimum fraction
// along the ray) moved along the hit normal; otherwise it is at the ray's end. Either way it is then
// pulled back up the ray by the radius.
static SlSimdMath::SlVector4 GetWheelPosFromRay(SlCollisionRayGroup& group, const unsigned int& index, float radius, float minFraction, float normalOffset)
{
	using namespace SlSimdMath;
	SlVector4 result;
	const InternalRay& ray = group.m_rays[index];
	unsigned int found = 0xFFFFFFFF;
	for (unsigned int k = 0; k < ray.m_numHits; ++k)
	{
		if ((ray.m_pResults[k].m_material[0] & CollisionMaterial_Ground) != 0)
		{
			found = k;
			break;
		}
	}
	if (found != 0xFFFFFFFF && ray.m_pResults[found].m_hit != 0)
	{
		const SlCollisionRayCastResult& hit = ray.m_pResults[found];
		float fraction = hit.m_distance;
		fraction = fraction > minFraction ? fraction : minFraction;
		result = SlVec::Splat(fraction) * SlVec(group.m_rays[index].m_direction) + SlVec(group.m_rays[index].m_start) +
			SlVec::Splat(normalOffset) * SlVec(hit.m_normal);
	}
	else
	{
		result = SlVec(group.m_rays[index].m_direction) + SlVec(group.m_rays[index].m_start);
	}
	result = SlVec(result) - Normalise3(SlVec(ray.m_direction)) * SlVec::Splat(radius);
	return result;
}

void VehicleModel::SynchronisedUpdate()
{
	for (unsigned int i = 0; i < m_parts.size(); ++i)
	{
		m_parts[i]->Update();
	}
}

SlBody* VehicleModel::CreatePhysicsBody(eVehicleTypes type, Racer* racer)
{
	SlBody* body = 0;
	switch (type)
	{
	case eVehicleType_Car:
	{
		body = static_cast<SlBody*>(SlPhysicsAllocator_ConstructCarPhysics());
		RacerCollisionListener* const listener = new (16) RacerCollisionListener(*body, eVehicleType_Car, racer);
		m_pListener = listener;
		body->SetCollisionListener(listener);
		CarTyreMarks* const marks = new (16) CarTyreMarks();
		m_pTyreMarks = marks;
		marks->Create(10);
		break;
	}
	case eVehicleType_Boat:
	{
		body = static_cast<SlBody*>(SlPhysicsAllocator_ConstructBoatPhysics());
		RacerCollisionListener* const listener = new (16) RacerCollisionListener(*body, eVehicleType_Boat, racer);
		m_pListener = listener;
		body->SetCollisionListener(listener);
		for (int i = 0; i < 4; ++i)
		{
			if (g_pGlobalAllocator == 0)
			{
				g_pGlobalAllocator = GetGlobalAllocator();
			}
			WaterSurfaceSample* const sample = static_cast<WaterSurfaceSample*>(g_pGlobalAllocator->Alloc(sizeof(WaterSurfaceSample), 16, 0, 0));
			sample->m_pSimulation = 0;
			static_cast<BoatPhysics*>(body)->m_pBuoyancy->m_corners[i].m_water.m_pSample = sample;
		}
		break;
	}
	case eVehicleType_Plane:
	{
		body = static_cast<SlBody*>(SlPhysicsAllocator_ConstructAeroplane());
		RacerCollisionListener* const listener = new (16) RacerCollisionListener(*body, eVehicleType_Plane, racer);
		m_pListener = listener;
		body->SetCollisionListener(listener);
		break;
	}
	}
	return body;
}

// the physics body into the world (and the balls on chains on), the alternate form noted; the root shown (not for the
// alternate form) and its transforms visited, then the shadow.
void VehicleModel::Enable(unsigned int physics, unsigned int visual)
{
	SlBody* const body = m_pBody;
	if (physics != 0 && body != 0)
	{
		body->SetActive(true);
		for (unsigned int i = 0; i < 2; ++i)
		{
			BallOnChain* const ball = m_pBalls[i];
			if (ball != 0)
			{
				ball->SetEnabled(1);
			}
		}
	}
	const unsigned int alternate = m_pRacer->m_isAlternateVersion;
	m_alternate = alternate;
	if (visual == 0)
	{
		return;
	}
	SeInstanceTransformNode* const root = m_pEntity;
	if (root != 0)
	{
		if (alternate == 0)
		{
			root->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
		}
		VehicleModel_VisitTransformNodes(m_pEntity);
		m_shown = 1;
	}
	VehicleShadow* const shadow = m_pShadow;
	if (shadow != 0)
	{
		shadow->Show();
	}
}

void VehicleModel::Disable(unsigned int physics, unsigned int visual)
{
	SlBody* const body = m_pBody;
	if (physics != 0 && body != 0)
	{
		body->SetActive(false);
		for (unsigned int i = 0; i < 2; ++i)
		{
			BallOnChain* const ball = m_pBalls[i];
			if (ball != 0)
			{
				ball->SetEnabled(0);
			}
		}
	}
	m_alternate = m_pRacer->m_isAlternateVersion;
	if (visual == 0)
	{
		return;
	}
	SeInstanceTransformNode* const root = m_pEntity;
	if (root != 0)
	{
		root->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		m_shown = 0;
	}
	VehicleShadow* const shadow = m_pShadow;
	if (shadow != 0)
	{
		shadow->Hide();
	}
}

// with tyre marks the old marks decay (CarTyreMarks::PreUpdate), then each of the ten wheel records (0x470 bytes
// each) adds a mark point (UpdateWheel). A record marks when the racer has none of the status bits 0x6000000, its
// model is shown, it has a ray in the model's ray group (an index into its rays, -1 for none) and its physics wheel
// (the first index of its pair) exists. The point is the ray's first flagged hit (material word 0 bit 0) that hit
// something, lifted 0.05 along the hit normal (and kept with the record). A grip-mode car marks across the wheel's
// contact side on the wheel's surface, as hard as its wider skid width; a drifting one across its forward axis laid
// on the ground, on the hit's surface, fully in drift states 2..4. A transforming racer (animation state hash
// 0x77E564C0) or a surface that always marks marks fully; surface 0 never.
void VehicleModel::UpdateSkidMarks(float dt)
{
	UpdateSkidMarks(dt, 0);
}

void VehicleModel::UpdateSkidMarks(float dt, int tip)
{
	using namespace SlSimdMath;
	if (m_pTyreMarks == 0)
	{
		return;
	}
	Animator* const animator = m_pRacer->GetVehicleAnimator();
	if (tip == 0)
	{
		m_pTyreMarks->PreUpdate(dt);
	}
	CarPhysics* const car = static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody);
	for (unsigned int i = 0; i < 10; ++i)
	{
		sWheel& record = m_wheels[i];
		float intensity = 0.0f;
		float width = 0.0f;
		unsigned int surface = 0;
		SlVector4 position = SlVec(g_SlVector4_Zero);
		SlVector4 across = SlVec(g_SlVector4_Zero);
		SlVector4 normal = SlVec(g_SlVector4_Zero);
		CarWheel* wheel;
		if ((m_pRacer->m_statusController.m_activeStatusMask & (status_Ghost | status_Eliminated)) == 0 && record.m_pRollNode.Get() != 0 && record.m_ray != -1 &&
			(wheel = car->m_pWheels[g_VehicleModel_WheelPairs[i][0]]) != 0)
		{
			unsigned int found = 0xFFFFFFFF;
			for (unsigned int k = 0; k < m_rayGroup.m_rays[record.m_ray].m_numHits; ++k)
			{
				if ((m_rayGroup.m_rays[record.m_ray].m_pResults[k].m_material[0] & CollisionMaterial_Ground) != 0)
				{
					found = k;
					break;
				}
			}
			if (found != 0xFFFFFFFF && m_rayGroup.m_rays[record.m_ray].m_pResults[found].m_hit != 0)
			{
				const SlCollisionRayCastResult& hit = m_rayGroup.m_rays[record.m_ray].m_pResults[found];
				position = hit.m_point;
				normal = hit.m_normal;
				if (car->m_mode != 0)
				{
					// the forward axis laid on the ground, turned across the normal
					const SlVec n = normal;
					const SlVec forward = car->m_shapeTransform.row[2];
					const SlVec flat = forward - SplatX(Dot3(forward, n)) * n;
					across = Normalise3(Cross3(n, flat));
					surface = hit.m_material[1];
					const int driftState = car->m_pArcadeDrift->m_state;
					if (driftState >= 2 && driftState <= 4)
					{
						intensity = 1.0f;
					}
				}
				else
				{
					across = wheel->m_contactSide;
					surface = wheel->m_surfaceType;
					intensity = wheel->GetSkidRightWidth() > wheel->GetSkidLeftWidth() ? wheel->GetSkidRightWidth()
						: wheel->GetSkidLeftWidth();
				}
				width = wheel->m_pSetup->m_mFWheelWidth;
				if ((animator != 0 && animator->GetTopQueuedStateHash() == HASH_AnimStateSpinOut) ||
					(g_CarTyreMarksPool_Usage & (1u << surface)) != 0)
				{
					intensity = 1.0f;
				}
				if (surface == SurfaceType_Default)
				{
					intensity = 0.0f;
				}
				position = SlVec::Splat(0.05f) * SlVec(normal) + SlVec(position);
			}
		}
		if (tip != 0)
		{
			m_pTyreMarks->UpdateWheelTip(static_cast<int>(i), intensity, surface, width, position, across, normal);
			continue;
		}
		record.m_skidPoint = position;
		m_pTyreMarks->UpdateWheel(static_cast<int>(i), intensity, surface, width, position, across, normal);
	}
}

// every transform node of the tree (depth first) takes its definition's matrix as its local one (and,
// in the editor, as its initial one), marked changed, and loses flag 1
void VehicleModel_ResetTransformsToDefinition(SePtr<SeGraphNode> node)
{
	if (node.Get() == 0)
	{
		return;
	}
	if (node->DerivesFrom(SeInstanceTransformNode::m_SE_RTTI) != 0)
	{
		SeInstanceTransformNode* const transform = static_cast<SeInstanceTransformNode*>(node.Get());
		transform->m_flags &= ~1u;
		const SeDefinitionTransformNode* const definition =
			(transform->m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0 ? static_cast<SeDefinitionTransformNode*>(transform->m_pDefinition.Get()) : 0;
		if (definition != 0)  // not in the original: the test
		{
			transform->SetLocalMatrix(definition->m_matrix);
		}
	}
	for (SePtr<SeGraphNode> child(node->m_pFirstChild); child.Get() != 0; child = child->m_pNextSibling)
	{
		VehicleModel_ResetTransformsToDefinition(child);
	}
}

// the nearest transform node up the parents that has flag 1 (else the furthest transform node met)
SeInstanceTransformNode* VehicleModel_FindFlaggedTransformParent(SePtr<SeGraphNode> node)
{
	SeInstanceTransformNode* found = 0;
	for (SePtr<SeGraphNode> parent(node->GetParent()); parent.Get() != 0; parent = parent->GetParent())
	{
		if (!(parent->DerivesFrom(SeInstanceTransformNode::m_SE_RTTI) != 0))
		{
			continue;
		}
		found = static_cast<SeInstanceTransformNode*>(parent.Get());
		if ((found->m_flags & SeInstanceTransformNode::kAnim_JointAnimated) != 0)
		{
			break;
		}
	}
	return found;
}

// the fork's node moved off its rest position along its local y axis by tan(angle) times the
// fork's length (rest w), plus the offset; the node then updates its transforms
void UpdateForkPosition(sWheelForkBase& fork, float angle, const SlSimdMath::SlVector4& offset)
{
	SeInstanceTransformNode* const node = fork.m_pNode.Get();
	if (node == 0)
	{
		return;
	}
	const float travel = tanf(angle) * fork.m_rest.W();
	const SlSimdMath::SlVec position = SlSimdMath::SlVec(node->m_local.row[1]) * travel
		+ (SlSimdMath::SlVec(fork.m_rest) + SlSimdMath::SlVec(offset));
	node->SignalDirty();
	node->m_bLocalChanged = 1;
	SlSimdMath::SetW(position, SlSimdMath::SlVec(SlSimdMath::cOne)).Store(node->m_local.row[3]);
	node->OnUpdateWorldTransform();
}

// the locator node in the tree (depth first) whose name, after its last '|', '\' or '/', contains
// the text (a node without a name is "NoName")
SeGraphNode* FindLocator(SePtr<SeGraphNode> node, const char* text)
{
	if (node.Get() == 0)
	{
		return 0;
	}
	if (node->DerivesFrom(SeInstanceLocatorNode::m_SE_RTTI) != 0)
	{
		const char* name = node->m_pName;
		const int length = name != 0 ? static_cast<int>(strlen(name)) : 0;
		if (length == 0)
		{
			name = "NoName";
		}
		else
		{
			for (int i = length - 1; i > 0; --i)
			{
				if (name[i] == '|' || name[i] == '\\' || name[i] == '/')
				{
					name += i + 1;
					break;
				}
			}
		}
		if (strstr(name, text) != 0)
		{
			return node.Get();
		}
	}
	for (SePtr<SeGraphNode> child(node->m_pFirstChild); child.Get() != 0; child = child->m_pNextSibling)
	{
		SeGraphNode* const found = FindLocator(child, text);
		if (found != 0)
		{
			return found;
		}
	}
	return 0;
}

// a model not yet under a parent goes under the given one (AddChild; the debug lines
// name both), then the body, the collision object and the balls on chains enter the world and
// the model starts disabled
void VehicleModel::AddToWorld(SeInstanceNode* parent)
{
	SeGraphNode* const root = m_pEntity;
	if (root != 0)
	{
		const SeGraphNode* const parentOfRoot = root->GetParent().Get();
		if (parentOfRoot == 0 && parent != 0)
		{
			const char* const parentName = parent->GetShortName();
			SlDebugPrintfNoLevel("VehicleModel::AddToWorld()%s -> %s\n", root->GetShortName(), parentName);
			SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\VehicleModel.cpp", 1351);
			SlDebugPrintf(SlDebugLevel_Info, "Vehicle is being parented to node %s. If it's not visible, check this node and it's parent's are enabled!",
				parent->GetShortName());
			parent->AddChildTail(SePtr<SeGraphNode>(m_pEntity));
		}
	}
	if (m_pBody != 0)
	{
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->AddDynamicBody(m_pBody);
	}
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Add(&m_rayGroup);
	for (unsigned int i = 0; i < 2; ++i)
	{
		BallOnChain* const ball = m_pBalls[i];
		if (ball != 0)
		{
			ball->AddToWorld();
		}
	}
	Disable(1, 1);
}

// for a car, each wheel record's roll node whose physics wheel (the first index of its pair) exists takes the identity turned
// about x by the wheel's roll as its rotation rows, marked dirty row by row, and is told.
// Not in the original: a blend toward a target at a rate per second, tuned as "x += (target - x) * rate * dt" at 60 Hz.
// The parts now follow every physics step (Racer_PhysicsRunning), so the blend is the 60 Hz tick's share for a step
// dt long (SeTickRate: 1 - (1 - rate / 60)^(dt * 60)).
static float VehicleModel_Blend(float rate, float dt)
{
	return SeTickRate::FractionToTarget(rate / 60.0f, dt * 60.0f);
}

void VehicleModel::UpdateWheelRoll(float)
{
	if (m_type != eVehicleType_Car)
	{
		return;
	}
	CarPhysics* const car = static_cast<CarPhysics*>(m_pBody);
	for (int i = 0; i < 10; ++i)
	{
		const CarWheel* const physicsWheel = car->m_pWheels[g_VehicleModel_WheelPairs[i][0]];
		if (physicsWheel == 0 || m_wheels[i].m_pRollNode.Get() == 0)
		{
			continue;
		}
		SlSimdMath::SlMatrix4 matrix;
		matrix.row[0] = SlSimdMath::SlVec(1.0f, 0.0f, 0.0f, 0.0f);
		matrix.row[1] = SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f);
		matrix.row[2] = SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f);
		matrix.row[3] = SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f);
		SlMatrix4_PreRotateX(&matrix, physicsWheel->m_rollAngle);
		for (int row = 0; row < 3; ++row)
		{
			m_wheels[i].m_pRollNode.Get()->SignalDirty();
			m_wheels[i].m_pRollNode.Get()->m_bLocalChanged = 1;
			m_wheels[i].m_pRollNode->m_local.row[row] = matrix.row[row];
		}
		m_wheels[i].m_pRollNode.Get()->OnUpdateWorldTransform();
	}
}

// for a car each wheel record with a turn node takes from its physics wheels (the pairs of wheel indices, 4 for none)
// the average of their tyre offset (scaled for flat / burst / spiked tyres by the racer parameters) as its tyre
// offset (what GetWheelPosFromRay moves the wheel along the hit normal by); its turn heads for the wheels' turn --
// or, in drift states 2 .. 4, for the counter-steer clamped to the wheels' slip against the body's yaw rate -- at a
// rate and the node is turned about Y by it and rolled about Z by the wheels' camber, then updated.
void VehicleModel::UpdateWheelTurn(float dt)
{
	if (m_type != eVehicleType_Car)
	{
		return;
	}
	const CarPhysics* const physics = static_cast<const CarPhysics*>(m_pBody);
	for (int w = 0; w < 10; ++w)
	{
		sWheel& wheel = m_wheels[w];
		float& turn = wheel.m_turn;
		if (wheel.m_pTurnNode.Get() == 0)
		{
			continue;
		}
		const int first = g_VehicleModel_WheelPairs[w][0];
		const int second = g_VehicleModel_WheelPairs[w][1];
		const CarWheel* const wheels[2] = { first == 4 ? 0 : physics->m_pWheels[first], second == 4 ? 0 : physics->m_pWheels[second] };
		if (wheels[0] == 0)
		{
			continue;
		}
		int count = 0;
		float steer = 0.0f;
		float slipForward = 0.0f;
		float camber = 0.0f;
		float slipSide = 0.0f;
		float turnTarget = 0.0f;
		for (int k = 0; k < 2; ++k)
		{
			const CarWheel* const physicsWheel = wheels[k];
			if (physicsWheel == 0)
			{
				continue;
			}
			const unsigned int flags = physicsWheel->m_surface;
			turnTarget += physicsWheel->m_angle;
			slipForward += physicsWheel->m_maxSteerAngle;
			slipSide += physicsWheel->m_zeroSlipAngle;
			camber += physicsWheel->m_camber;
			float scale = 1.0f;
			if ((flags & CollisionMaterial_BumpyLight) != 0 || GameDatabase::m_pRacerParams->m_bumpySurfaces.m_light.m_force != 0)
			{
				scale = GameDatabase::m_pRacerParams->m_bumpySurfaces.m_light.m_wheelVisualMul;
			}
			if ((flags & CollisionMaterial_BumpyMedium) != 0 || GameDatabase::m_pRacerParams->m_bumpySurfaces.m_medium.m_force != 0)
			{
				scale = GameDatabase::m_pRacerParams->m_bumpySurfaces.m_medium.m_wheelVisualMul;
			}
			if ((flags & CollisionMaterial_BumpyHeavy) != 0 || GameDatabase::m_pRacerParams->m_bumpySurfaces.m_heavy.m_force != 0)
			{
				scale = GameDatabase::m_pRacerParams->m_bumpySurfaces.m_heavy.m_wheelVisualMul;
			}
			++count;
			steer += physicsWheel->m_surfaceHeight * scale;
		}
		if (count != 0)
		{
			const float inv = 1.0f / static_cast<float>(static_cast<unsigned int>(count));
			turnTarget *= inv;
			slipForward *= inv;
			slipSide *= inv;
			camber *= inv;
			steer *= inv;
		}
		wheel.m_tyreOffset = steer;
		const int driftState = physics->m_pArcadeDrift->m_state;
		float target;
		if (driftState < 2 || driftState > 4)
		{
			target = turnTarget;
		}
		else
		{
			target = -slipForward;
			if (target < slipSide)
			{
				target = slipSide;
				if (slipForward < slipSide)
				{
					target = slipForward;
				}
			}
			const float yaw = physics->m_pControls->m_steer;
			if ((target > 0.0f && yaw < 0.0f) || (target < 0.0f && yaw > 0.0f))
			{
				target += g_VehicleModel_YawCounterSteer * yaw;
			}
		}
		const float step = fabsf(target - turn) * VehicleModel_Blend(g_VehicleModel_TurnRate, dt);
		if (target > turn)
		{
			turn += step;
			if (target < turn)
			{
				turn = target;
			}
		}
		else if (target < turn)
		{
			turn -= step;
			if (turn < target)
			{
				turn = target;
			}
		}
		const SlSimdMath::SlMat identity(SlSimdMath::cXAxis, SlSimdMath::cYAxis, SlSimdMath::cZAxis, SlSimdMath::cWAxis);
		SlSimdMath::SlMatrix4 yawMatrix;
		identity.Store(yawMatrix);
		SlMatrix4_PreRotateY(&yawMatrix, turn);
		SlSimdMath::SlMatrix4 rollMatrix;
		identity.Store(rollMatrix);
		SlMatrix_RotateLocalZ(rollMatrix, camber);
		const SlSimdMath::SlMat turned = SlSimdMath::Multiply(SlSimdMath::SlMat(rollMatrix), yawMatrix);
		for (int row = 0; row < 3; ++row)
		{
			SeInstanceTransformNode* const node = wheel.m_pTurnNode.Get();
			node->SignalDirty();
			node->m_bLocalChanged = 1;
			turned.r[row].Store(node->m_local.row[row]);
		}
		wheel.m_pTurnNode.Get()->OnUpdateWorldTransform();
	}
}

// the wheels of a car sit where their suspension rays hit. Each wheel record
// with a ray casts it down its axis from its reference node's frame (as long as the setup's
// suspension travel plus the racer's extra length, front or rear, plus the graphical radius and
// move); the group casts them all at once; then each wheel's position node is placed on its hit:
// an axle (mount 4) between the hits of its two wheels, rolled to the line between them, its forks
// following; a swing arm (mounts 1 and 3 about x, 2 about z) rotated so its arm points at the hit
// (mount 2 turning its turn node back by the swing, one way only per side); any other wheel moved
// to the hit in its rest frame.
void VehicleModel::UpdateWheelPosition(float)
{
	using namespace SlSimdMath;
	if (m_type != eVehicleType_Car)
	{
		return;
	}
	CarPhysics* const car = static_cast<CarPhysics*>(m_pBody);

	// the rays, cast down from each wheel's reference frame
	for (int i = 0; i < 10; ++i)
	{
		sWheel& wheel = m_wheels[i];
		const CarWheelSetup* const setup = &car->m_pSetup->m_wheels[g_VehicleModel_WheelPairs[i][0]];
		if (wheel.m_ray == kNoRay || setup == 0)
		{
			continue;
		}
		const SlVec frameX = Normalise3(SlVec(wheel.m_pReferenceNode->m_world.row[0]));
		const SlVec frameZ = Cross3(frameX, Normalise3(SlVec(wheel.m_pReferenceNode->m_world.row[1])));
		const SlMat frame = SlMat(frameX, Cross3(frameZ, frameX), frameZ, SlVec(wheel.m_pReferenceNode->m_world.row[3]));
		const SlVec axis = Transform(SlVec(wheel.m_rollInReference.row[1]), frame);
		float extraLength = setup->m_suspension.m_mFMaxLength;
		const RacerInfo* const info = m_pRacer->m_pRacerInfo;
		if (info != 0)
		{
			const RacerSetupOverrides* const overrides = info->m_pSetupOverrides;
			extraLength += (i == 2 || i == 3 || i == 5) ? overrides->m_car.m_gfxMaxSuspExtDeltaRear : overrides->m_car.m_gfxMaxSuspExtDeltaFront;
		}
		const SlVec move = SlVec(_mm_set_ss(setup->m_suspension.m_mFExtraGraphicalMoveInY));
		InternalRay& ray = m_rayGroup.m_rays[wheel.m_ray];
		ray.m_start = SplatX(move) * axis + Transform(SlVec(wheel.m_rollInReference.row[3]), frame);
		const SlVec extra = SlVec(_mm_set_ss(extraLength));
		const SlVec length = extra + move + SlVec(_mm_set_ss(setup->m_mFWheelRadiusGraphical));
		ray.m_direction = SplatX(SlVec::Zero() - length) * axis;
		ray.m_needsCast = 1;
		ray.m_collisionMask = 1;
		// a hit counts no nearer to the start than the wheel's radius
		const SlVec radiusLength = (length - extra) - move;
		if (radiusLength.X() > SlVec(_mm_set_ss(0.0f)).X())
		{
			wheel.m_minRayFraction = (radiusLength / length).X();
		}
	}
	m_rayGroup.ExecuteAllRayCasts(6, m_pBody, 0);

	// the wheels placed on their hits
	for (int i = 0; i < 10; ++i)
	{
		sWheel& wheel = m_wheels[i];
		SeInstanceTransformNode* const node = wheel.m_pPositionNode.Get();
		const CarWheelSetup* const setup = &car->m_pSetup->m_wheels[g_VehicleModel_WheelPairs[i][0]];
		if (node == 0 || setup == 0)
		{
			continue;
		}
		const SlMatrix4& world = wheel.m_pReferenceNode->m_world;
		if (wheel.m_mount == WheelMount_DoubleForkBase)
		{
			const int pair[2] = { i != 4 ? 2 : 0, i != 4 ? 3 : 1 };
			if (m_wheels[pair[0]].m_ray == kNoRay || m_wheels[pair[1]].m_ray == kNoRay)
			{
				continue;
			}
			const SlMat frame(world);
			SlVector4 hits[2];
			for (unsigned int k = 0; k < 2; ++k)
			{
				const sWheel& other = m_wheels[pair[k]];
				hits[k] = GetWheelPosFromRay(m_rayGroup, other.m_ray, setup->m_mFWheelRadiusGraphical,
					other.m_minRayFraction, other.m_tyreOffset);
			}
			const SlVec across = SlVec(hits[0]) - SlVec(hits[1]);
			SlVec middle = SetW(SlVec::Splat(0.5f) * across + SlVec(hits[1]), SlVec(1.0f, 1.0f, 1.0f, 1.0f));
			// with a first fork, the axle slides along the fork's axis (through its pivot, x 0) to
			// the height of the middle above the pivot (in the reference frame's y, over pivot w)
			const sWheelForkBase& fork = wheel.m_fork0;
			if (fork.m_pNode.Get() != 0)
			{
				SlVector4 pivot = SetW(SlVec(fork.m_pivot), SlVec(1.0f, 1.0f, 1.0f, 1.0f));
				pivot.X() = 0.0f;
				const SlVec t = (SlVec::Zero() - Dot3(middle - TransformPoint(SlVec(pivot), frame), frame.r[1])) / SplatW(SlVec(fork.m_pivot));
				middle = TransformPoint(SplatX(t) * SlVec(fork.m_axis) + SlVec(pivot), frame);
			}
			const SlVector4 position = SetW(InverseTransformPoint(SetW(InverseTransformPoint(middle, world), middle), wheel.m_positionInReference)
				+ SlVec(wheel.m_restLocal.row[3]), SlVec(1.0f, 1.0f, 1.0f, 1.0f));
			// rolled about z from the reference frame's x to the line between the hits
			const SlVec direction = Normalise3(across);
			SlVec roll = SlVec(_mm_set_ss(acosf(Min(Max(Dot3(direction, frame.r[0]), SlVec(_mm_set_ss(-1.0f))), SlVec(_mm_set_ss(1.0f))).X())));
			if (Dot3(direction, frame.r[1]).X() < SlVec(_mm_set_ss(0.0f)).X())
			{
				roll = SlVec::Zero() - roll;
			}
			const float angle = roll.X();
			const SlVector4 quat = QuaternionAxisAngle(SlVec(0.0f, 0.0f, 1.0f, 0.0f), angle * 0.5f);
			SlVec row0, row1, row2;
			QuaternionRows(quat, row0, row1, row2);
			const SlMat rotation = SlMat(row0, row1, row2, SlVec(0.0f, 0.0f, 0.0f, 1.0f));
			for (int row = 0; row < 3; ++row)
			{
				wheel.m_pPositionNode.Get()->SignalDirty();
				wheel.m_pPositionNode.Get()->m_bLocalChanged = 1;
				rotation.r[row].Store(wheel.m_pPositionNode.Get()->m_local.row[row]);
			}
			wheel.m_pPositionNode.Get()->SignalDirty();
			wheel.m_pPositionNode.Get()->m_bLocalChanged = 1;
			wheel.m_pPositionNode.Get()->m_local.row[3] = position;
			wheel.m_pPositionNode.Get()->OnUpdateWorldTransform();
			UpdateForkPosition(wheel.m_fork0, angle, position);
			UpdateForkPosition(wheel.m_fork1, angle, position);
			continue;
		}
		if (wheel.m_ray == kNoRay)
		{
			continue;
		}
		const SlVector4 hit = GetWheelPosFromRay(m_rayGroup, wheel.m_ray, setup->m_mFWheelRadiusGraphical,
			wheel.m_minRayFraction, wheel.m_tyreOffset);
		// the node's own rotation kept when it also turns or rolls the wheel
		const SlMat base = (node == wheel.m_pTurnNode.Get() || node == wheel.m_pRollNode.Get()) ? SlMat(node->m_local) : SlMat::Identity();
		if (wheel.m_mount == WheelMount_Swingarm || wheel.m_mount == WheelMount_Type3 || wheel.m_mount == WheelMount_Wishbone)
		{
			const bool aboutZ = wheel.m_mount == WheelMount_Wishbone;
			const SlVec axis = aboutZ ? SlVec(0.0f, 0.0f, 1.0f, 1.0f) : SlVec(1.0f, 0.0f, 0.0f, 1.0f);
			// the arm (from the node to the wheel) seen across the axis, at rest and now
			const SlVec across = aboutZ ? SlVec(1.0f, 1.0f, 0.0f, 1.0f) : SlVec(0.0f, 1.0f, 1.0f, 1.0f);
			const SlVec rest = Normalise3(SlVec(wheel.m_rollOffset) * across);
			const SlMat restWorld = Multiply(wheel.m_restLocal, SlMat(world));
			const SlVec current = Normalise3(InverseRotate(SlVec(hit) - restWorld.r[3], restWorld) * across);
			SlVec swing = SlVec(_mm_set_ss(acosf(Min(Max(Dot3(current, rest), SlVec(_mm_set_ss(-1.0f))), SlVec(_mm_set_ss(1.0f))).X())));
			if (Dot3(Cross3(axis, rest), current).X() < SlVec(_mm_set_ss(0.0f)).X())
			{
				swing = swing * SlVec(_mm_set_ss(-1.0f));
			}
			float angle = swing.X();
			const SlVector4 quat = QuaternionAxisAngle(axis, angle * 0.5f);
			SlVec row0, row1, row2;
			QuaternionRows(quat, row0, row1, row2);
			const SlMat local = Multiply(SlMat(row0, row1, row2, SlVec(0.0f, 0.0f, 0.0f, 1.0f)), base);
			for (int row = 0; row < 3; ++row)
			{
				wheel.m_pPositionNode.Get()->SignalDirty();
				wheel.m_pPositionNode.Get()->m_bLocalChanged = 1;
				local.r[row].Store(wheel.m_pPositionNode.Get()->m_local.row[row]);
			}
			wheel.m_pPositionNode.Get()->OnUpdateWorldTransform();
			SeInstanceTransformNode* const turnNode = wheel.m_pTurnNode.Get();
			if (!aboutZ || turnNode == 0 || turnNode == wheel.m_pPositionNode.Get())
			{
				continue;
			}
			// the turn node (a child of the swung node) turned back by the swing
			const SlMatrix4& swung = wheel.m_pPositionNode.Get()->m_local;
			SlMatrix4 unswing;
			InverseAffine(unswing, SlMat(SlVec(swung.row[0]), SlVec(swung.row[1]), SlVec(swung.row[2]), SlVec::Zero()));
			const SlMat turnLocal = Multiply(unswing, SlMat(turnNode->m_local));
			switch (i)
			{
			case 0:
			case 2:
			case 6:
			case 8:
				if (angle < 0.0f)
				{
					angle = 0.0f;
				}
				break;
			case 1:
			case 3:
			case 7:
			case 9:
				if (angle > 0.0f)
				{
					angle = 0.0f;
				}
				break;
			default:
				angle = 0.0f;
				break;
			}
			const SlVector4 quatBack = QuaternionAxisAngle(axis, angle * 0.5f);
			SlVec row0Back, row1Back, row2Back;
			QuaternionRows(quatBack, row0Back, row1Back, row2Back);
			const SlMat turned = Multiply(SlMat(row0Back, row1Back, row2Back, SlVec(0.0f, 0.0f, 0.0f, 1.0f)), turnLocal);
			for (int row = 0; row < 3; ++row)
			{
				turnNode->SignalDirty();
				turnNode->m_bLocalChanged = 1;
				turned.r[row].Store(turnNode->m_local.row[row]);
			}
			turnNode->OnUpdateWorldTransform();
			continue;
		}
		// moved to the hit: the hit in the reference node's orthonormal frame, then in the rest frame
		const SlMatrix4R reference = SlMatrix4R::At(&world);
		const SlMatrix4& referenceWorld = reference.AsMatrix4();
		const SlVec frameX = Normalise3(SlVec(referenceWorld.row[0]));
		const SlVec frameZ = Cross3(frameX, Normalise3(SlVec(referenceWorld.row[1])));
		const SlMat frame = SlMat(frameX, Cross3(frameZ, frameX), frameZ, SlVec(referenceWorld.row[3]));
		const SlVec local = SetW(InverseRotate(SlVec(hit) - frame.r[3], frame), SlVec(1.0f, 1.0f, 1.0f, 1.0f));
		const SlVec position = SetW(InverseTransformPoint(local, wheel.m_rollInTurn), SlVec(1.0f, 1.0f, 1.0f, 1.0f));
		for (int row = 0; row < 3; ++row)
		{
			wheel.m_pPositionNode.Get()->SignalDirty();
			wheel.m_pPositionNode.Get()->m_bLocalChanged = 1;
			base.r[row].Store(wheel.m_pPositionNode.Get()->m_local.row[row]);
		}
		wheel.m_pPositionNode.Get()->SignalDirty();
		wheel.m_pPositionNode.Get()->m_bLocalChanged = 1;
		position.Store(wheel.m_pPositionNode.Get()->m_local.row[3]);
		wheel.m_pPositionNode.Get()->OnUpdateWorldTransform();
	}
}

void VehicleModel::UpdateRudderPositions(float dt)
{
	const RacerInfo* const info = m_pRacer->m_pRacerInfo;
	if (m_type == eVehicleType_Boat)
	{
		const BoatPhysics* const boat = static_cast<const BoatPhysics*>(m_pBody);
		if (boat == 0)
		{
			return;
		}
		const float target = boat->m_pMotor->m_rudderAngle;
		const float limit = info->m_rudderMaxAngle;
		const float accel = info->m_rudderVelocity;
		for (int i = 0; i < 4; ++i)
		{
			sRudders& rudder = m_rudders[i];
			SeInstanceTransformNode* const node = rudder.m_pNode.Get();
			if (node == 0)
			{
				continue;
			}
			float& angle = rudder.m_angle;
			float& speed = rudder.m_speed;
			const float time = fabsf(speed) / accel;
			const float sign = speed > 0.0f ? 1.0f : -1.0f;
			const float remaining = (target - angle) - sign * (time * fabsf(speed) - accel * 0.5f * time * time);
			float next = remaining - dt * speed;
			float push = (!(next < 0.0f) ? 1.0f : -1.0f) * accel;
			if (next * remaining < 0.0f)
			{
				const float half = (remaining - next) * 0.5f;
				if (half * remaining > 0.0f)
				{
					next = remaining;
				}
				push = (half / next) * push;
			}
			speed = push * dt + speed;
			const float most = (target - angle) / dt;
			if (fabsf(most) < fabsf(speed))
			{
				speed = most;
			}
			const float value = dt * speed + angle;
			angle = value < -limit ? -limit : (limit < value ? limit : value);
			SlSimdMath::SlMatrix4 matrix;
			matrix.row[0] = SlSimdMath::SlVec(1.0f, 0.0f, 0.0f, 0.0f);
			matrix.row[1] = SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f);
			matrix.row[2] = SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f);
			matrix.row[3] = SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f);
			SlMatrix4_PreRotateY(&matrix, angle);
			for (int row = 0; row < 3; ++row)
			{
				node->SignalDirty();
				node->m_bLocalChanged = 1;
				node->m_local.row[row] = matrix.row[row];
			}
			node->OnUpdateWorldTransform();
		}
	}
	if (m_type != eVehicleType_Plane)
	{
		return;
	}
	const SlAeroplane* const plane = static_cast<const SlAeroplane*>(m_pBody);
	if (plane == 0)
	{
		return;
	}
	float pitch = -plane->m_controls.m_rudderAxis;
	float roll = plane->m_controls.m_elevatorAxis;
	if (plane->m_drift.m_state != AeroplaneDriftState_None)
	{
		roll = plane->m_controls.m_rudderAxis;
		pitch = plane->m_controls.m_elevatorAxis;
	}
	const float targets[4] = { roll + pitch * -1.0f, roll + pitch, roll + pitch * -1.0f, roll + pitch };
	for (int i = 0; i < 4; ++i)
	{
		sRudders& flap = m_wingFlaps[i];
		SeInstanceTransformNode* const node = flap.m_pNode.Get();
		if (node == 0)
		{
			continue;
		}
		const float limit = info->m_wingFlapMaxAngle[i];
		float& angle = flap.m_angle;
		const float value = (targets[i] - angle) * VehicleModel_Blend(info->m_wingFlapsSpeed, dt) + angle;
		angle = value < -limit ? -limit : (limit < value ? limit : value);
		SlSimdMath::SlMatrix4 matrix;
		matrix.row[0] = SlSimdMath::SlVec(1.0f, 0.0f, 0.0f, 0.0f);
		matrix.row[1] = SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f);
		matrix.row[2] = SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f);
		matrix.row[3] = SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f);
		SlMatrix4_PreRotateX(&matrix, angle);
		for (int row = 0; row < 3; ++row)
		{
			node->SignalDirty();
			node->m_bLocalChanged = 1;
			node->m_local.row[row] = matrix.row[row];
		}
		node->OnUpdateWorldTransform();
	}
	for (int i = 0; i < 4; ++i)
	{
		sRudders& rudder = m_rudders[i];
		SeInstanceTransformNode* const node = rudder.m_pNode.Get();
		if (node == 0)
		{
			continue;
		}
		const float limit = info->m_planeRudderMaxAngle;
		float& angle = rudder.m_angle;
		const float value = VehicleModel_Blend(info->m_planeRudderSpeed, dt) * (pitch - angle) + angle;
		angle = value < -limit ? -limit : (limit < value ? limit : value);
		SlSimdMath::SlMatrix4 matrix;
		matrix.row[0] = SlSimdMath::SlVec(1.0f, 0.0f, 0.0f, 0.0f);
		matrix.row[1] = SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f);
		matrix.row[2] = SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f);
		matrix.row[3] = SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f);
		SlMatrix4_PreRotateY(&matrix, angle);
		for (int row = 0; row < 3; ++row)
		{
			node->SignalDirty();
			node->m_bLocalChanged = 1;
			node->m_local.row[row] = matrix.row[row];
		}
		node->OnUpdateWorldTransform();
	}
}

// the four thrusters ease (at the racer's thruster speed) toward the angle of what the vehicle is doing: braking
// (brake over 0), boosting, accelerating (throttle) or at rest; each turns about x.
void VehicleModel::UpdateThrusterPositions(float dt)
{
	float throttle = 0.0f;
	float brake = 0.0f;
	float boost = 0.0f;
	if (m_type == eVehicleType_Boat)
	{
		if (m_pBody == 0)
		{
			return;
		}
		const BoatControls* const controls = static_cast<BoatPhysics*>(m_pBody)->m_pControls;
		boost = controls->m_boostActive;
		brake = controls->m_brake;
		throttle = controls->m_throttle;
	}
	if (m_type == eVehicleType_Plane)
	{
		const SlAeroplane* const plane = static_cast<SlAeroplane*>(m_pBody);
		if (plane == 0)
		{
			return;
		}
		boost = plane->m_controls.m_boostActive;
		brake = plane->m_controls.m_brake;
		throttle = plane->m_controls.m_throttle;
	}
	if (m_type == eVehicleType_Car)
	{
		if (m_pBody == 0)
		{
			return;
		}
		const CarControls* const controls = static_cast<CarPhysics*>(m_pBody)->m_pControls;
		boost = controls->m_boost;
		brake = controls->m_brakeTarget;
		throttle = controls->m_throttleTarget;
	}
	// the state: -1 braking, 2 boosting, 1 accelerating, 0 at rest
	float state;
	if (!(-brake >= 0.0f))
	{
		state = -1.0f;
	}
	else if (boost != 0.0f)
	{
		state = 2.0f;
	}
	else
	{
		state = throttle != 0.0f ? 1.0f : 0.0f;
	}
	const RacerInfo* const info = m_pRacer->m_pRacerInfo;
	float target;
	if (state < -0.1f)
	{
		target = info->m_thrusterBrakeAngle;
	}
	else if (!(state > 0.1f))
	{
		target = info->m_thrusterRestAngle;
	}
	else if (!(state > 1.0f))
	{
		target = info->m_thrusterAccellAngle;
	}
	else
	{
		target = info->m_thrusterBoostAngle;
	}
	for (int i = 0; i < 4; ++i)
	{
		sRudders& thruster = m_thrusters[i];
		SeInstanceTransformNode* const node = thruster.m_pNode.Get();
		if (node == 0)
		{
			continue;
		}
		SlSimdMath::SlMatrix4 matrix;
		SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 0.0f, 1.0f)).Store(matrix.row[0]);
		SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f)).Store(matrix.row[1]);
		SlSimdMath::SlVec(_mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f)).Store(matrix.row[2]);
		SlSimdMath::SlVec(_mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f)).Store(matrix.row[3]);
		thruster.m_angle = VehicleModel_Blend(info->m_thrusterSpeed, dt) * (target - thruster.m_angle) + thruster.m_angle;
		SlMatrix4_PreRotateX(&matrix, thruster.m_angle);
		for (int row = 0; row < 3; ++row)
		{
			thruster.m_pNode.Get()->SignalDirty();
			thruster.m_pNode.Get()->m_bLocalChanged = 1;
			thruster.m_pNode.Get()->m_local.row[row] = matrix.row[row];
		}
		thruster.m_pNode.Get()->OnUpdateWorldTransform();
	}
}

void VehicleModel::UpdatePropPositions(float dt)
{
	const RacerInfo* const info = m_pRacer->m_pRacerInfo;
	float idle = 0.0f;
	float full = 0.0f;
	float fraction = 0.0f;
	const int kind = m_type;
	SlBody* const physics = m_pBody;
	if (kind == eVehicleType_Boat)
	{
		if (physics == 0)
		{
			return;
		}
		const BoatOutboardMotor* const motor = static_cast<const BoatPhysics*>(physics)->m_pMotor;
		idle = 0.0f;
		full = info->m_boatPropMaxVelocity;
		fraction = motor->m_propSpeed / motor->m_maxEngineSpeed;
	}
	else if (kind == eVehicleType_Plane)
	{
		if (physics == 0)
		{
			return;
		}
		idle = info->m_planePropIdleVelocity;
		full = info->m_planePropMaxVelocity;
		const PlaneControls& controls = static_cast<const SlAeroplane*>(physics)->m_controls;
		const float a = controls.m_throttleAxis;
		const float b = controls.m_throttleAssist;
		fraction = a <= b ? b : a;
	}
	else if (kind == eVehicleType_Car)
	{
		if (physics == 0)
		{
			return;
		}
		idle = info->m_carPropIdleVelocity;
		const CarEngine* const engine = static_cast<const CarPhysics*>(physics)->m_pDriveLine->m_pEngine;
		full = info->m_carPropMaxVelocity;
		fraction = (engine->m_velocity * kRadPerSecToRpm) / (engine->m_maxRotations * kRadPerSecToRpm);
	}
	const float speed = idle + (full - idle) * fraction;
	if (speed == 0.0f)
	{
		return;
	}
	for (int i = 0; i < 4; ++i)
	{
		sWaterProps& prop = m_props[i];
		SeInstanceTransformNode* const node = prop.m_pNode.Get();
		if (node == 0)
		{
			continue;
		}
		const float most = fabsf(full);
		const float spin = speed < -most ? -most : (most < speed ? most : speed);
		float& angle = prop.m_angle;
		angle = spin * dt + angle;
		while (kTwoPi <= angle)
		{
			angle -= kTwoPi;
		}
		while (angle < 0.0f)
		{
			angle += kTwoPi;
		}
		SlSimdMath::SlMatrix4 matrix;
		SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 0.0f, 1.0f)).Store(matrix.row[0]);
		SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f)).Store(matrix.row[1]);
		SlSimdMath::SlVec(_mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f)).Store(matrix.row[2]);
		SlSimdMath::SlVec(_mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f)).Store(matrix.row[3]);
		SlMatrix_RotateLocalZ(matrix, angle);
		for (int row = 0; row < 3; ++row)
		{
			node->SignalDirty();
			node->m_bLocalChanged = 1;
			SlSimdMath::SlVector4& out = node->m_local.row[row];
			for (int c = 0; c < 4; ++c)
			{
				out[c] = matrix.row[row][c];
			}
		}
		node->OnUpdateWorldTransform();
	}
}

// the wheels of a car
void VehicleModel::UpdateWheelPositions(float dt)
{
	if (m_type == eVehicleType_Car)
	{
		UpdateWheelRoll(dt);
		UpdateWheelTurn(dt);
		UpdateWheelPosition(dt);
		UpdateSkidMarks(dt);
	}
}

// the model's matrix and, with a model, the racer's shadow node's
void VehicleModel::SetTransform(const SlSimdMath::SlMatrix4& matrix)
{
	SlSimdMath::CopyMatrix(m_shadowMatrix, matrix);
	if (m_pEntity != 0)
	{
		SePtr<SeInstanceNode> shadow = m_pRacer->GetNode();
		SeInstanceTransformNode* const node = static_cast<SeInstanceTransformNode*>(shadow.Get());
		node->SignalDirty();
		node->m_bLocalChanged = 1;
		SlSimdMath::CopyMatrix(node->m_local, matrix);
	}
}

// a material naming nothing, at level 0 with a boost of 1
VehicleMaterial::VehicleMaterial()
{
	m_name = 0;
	m_slot = 0;
	m_offset = 0;
	m_pMaterial.Reset();
	m_level = 0.0f;
	m_boost = 1.0f;
}

// the name, slot and offset cleared and the material dropped (the member drops it again)
VehicleMaterial::~VehicleMaterial()
{
	m_name = 0;
	m_slot = 0;
	m_offset = 0;
	m_pMaterial.Reset();
}

// SlModel's material by index (referenced; none past the count)
SlResPtr<SlMaterial2> SlModel::GetMaterial(unsigned int index) const
{
	if (index < m_materialCount)
	{
		return m_pMaterials[index];
	}
	return SlResPtr<SlMaterial2>();
}

// a wheel record: its node references empty, its ray results empty (the members construct themselves)
sWheel::sWheel()
{
}

// the node references released (the members destroy themselves)
sWheel::~sWheel()
{
}

// a car's tracks scroll with its first wheel's forward speed three times over
void VehicleModel::UpdateTankTracks(float dt)
{
	const Racer* const racer = m_pRacer;
	if (racer->m_driveMode != eDriveMode_Car)
	{
		return;
	}
	float scroll = 0.0f;
	const CarPhysics* const car = static_cast<const CarPhysics*>(racer->m_models[eVehicleType_Car].m_pBody);
	if (car != 0)
	{
		scroll = -car->m_pWheels[0]->m_forwardSpeed * dt;
	}
	// not in the original: the scroll's speed for the frame's time. The texture repeats every 1, and at speed a tick
	// moves it more than half a repeat, so the 60 Hz original shows the step wrapped to -0.5..0.5 (fast tracks seem to
	// creep or run back); that wrapped step is the speed drawn, so the tracks look as they did. A tick (n of a 60 Hz
	// tick) moves the tracks its share of the 60 Hz tick's wrapped step.
	const float n = SeTickRate::NForDt(dt);
	float rate = 0.0f;
	if (dt > 0.0f)
	{
		const float step = kTrackScrollRate * scroll / n;
		rate = (step - floorf(step + 0.5f)) * n / dt;
	}
	m_trackScroll = rate * dt + m_trackScroll;
	const SeGraphNode* const root = m_pEntity;
	if (root != 0 && (root->m_nodeFlags & SeNodeBaseFlag_EnableRender) != 0 && m_trackMaterial.m_pMaterial.Get() != 0)
	{
		VehicleTaskData task;
		VehicleModel_FillTask(task, &m_trackMaterial, rate);
		SlRenderer::AddRenderTask(this, &VehicleModel::OnUpdateTankTrackMaterials, &task, sizeof(task));
	}
}

void VehicleModel::UpdateBrakeLights(float dt)
{
	// not in the original: the level's speed after this update's step (a second), for the frame's time
	float rate = 0.0f;
	switch (m_lightState)
	{
	case kLight_Off:
		if (m_pRacer->GetIsBraking() != 0)
		{
			m_lightLevel = 0.0f;
			m_lightState = kLight_Brake;
			m_lightMaterial.m_colour = m_brakeColour;
			rate = kLightRate;
		}
		else if (m_pRacer->GetIsReversing() != 0)
		{
			m_lightLevel = 0.0f;
			m_lightState = kLight_Reverse;
			m_lightMaterial.m_colour = m_reverseColour;
			rate = kLightRate;
		}
		break;
	case kLight_Brake:
		m_lightLevel = dt * kLightRate + m_lightLevel;
		if (m_lightLevel > 1.0f)
		{
			m_lightLevel = 1.0f;
		}
		rate = m_lightLevel < 1.0f ? kLightRate : 0.0f;
		if (m_pRacer->GetIsBraking() == 0)
		{
			m_lightState = kLight_FadeOut;
			rate = -kLightRate;
		}
		break;
	case kLight_Reverse:
		m_lightLevel = dt * kLightRate + m_lightLevel;
		if (m_lightLevel > 1.0f)
		{
			m_lightLevel = 1.0f;
		}
		rate = m_lightLevel < 1.0f ? kLightRate : 0.0f;
		if (m_pRacer->GetIsReversing() == 0)
		{
			m_lightState = kLight_FadeOut;
			rate = -kLightRate;
		}
		break;
	case kLight_FadeOut:
		m_lightLevel = m_lightLevel - dt * kLightRate;
		rate = -kLightRate;
		if (m_lightLevel < 0.0f)
		{
			m_lightLevel = 0.0f;
			m_lightState = kLight_Off;
			m_lightMaterial.m_colour = m_brakeColour;
			rate = 0.0f;
		}
		break;
	case kLight_Flash:
		// a step of 0.01 a 60 Hz tick (not in the original: its share of it for a shorter step)
		m_lightLevel = m_lightFlash * 0.01f * SeTickRate::NForDt(dt) + m_lightLevel;
		if (m_lightLevel > 2.0f)
		{
			m_lightFlash = -1.0f;
			m_lightLevel = 2.0f;
		}
		else if (m_lightLevel < 0.0f)
		{
			m_lightFlash = 1.0f;
			m_lightLevel = 0.0f;
		}
		// a step a 60 Hz tick
		rate = dt > 0.0f ? m_lightFlash * 0.01f * SeTickRate::NForDt(dt) / dt : 0.0f;
		break;
	}
	m_lightMaterial.m_level = m_lightLevel;
	const SeGraphNode* const root = m_pEntity;
	if (root != 0 && (root->m_nodeFlags & SeNodeBaseFlag_EnableRender) != 0)
	{
		VehicleTaskData task;
		VehicleModel_FillTask(task, &m_lightMaterial, rate);
		SlRenderer::AddRenderTask(this, &VehicleModel::OnUpdateVehicleMaterials, &task, sizeof(task));
	}
}

// The constructor: no nodes, body or parts; ten wheel records with no mount and no ray, their skid
// points at the origin; the parts at rest; the ray group's collision flags 6 and type 0x2000; the
// shadow matrix the identity; the reverse light white; the brake light off.
VehicleModel::VehicleModel()
	: m_pShadow(0),
	m_rayGroup(10),
	m_brakeColour(0u),
	m_reverseColour(0xFFFFFFu),
	m_unknown3020(0.0f),
	m_trackScroll(0.0f)
{
	m_pEntity = 0;
	m_pBodyNode = 0;
	m_pTransformNode = 0;
	m_pBodyLocator = 0;
	m_pPivot = 0;
	m_pFile = 0;
	m_pBody = 0;
	m_pTyreMarks = 0;
	m_pAnimator = 0;
	m_pListener = 0;
	m_pBalls[0] = 0;
	m_pBalls[1] = 0;
	m_type = 0xFF;
	m_hasFrontForks = 0;
	for (int i = 0; i < 10; ++i)
	{
		m_wheels[i].m_turn = 0.0f;
		m_wheels[i].m_tyreOffset = 0.0f;
		m_wheels[i].m_minRayFraction = 0.0f;
		m_wheels[i].m_mount = WheelMount_None;
		m_wheels[i].m_ray = kNoRay;
		m_wheels[i].m_skidPoint = g_SlVector4_Origin;
	}
	ResetRotations();
	m_rayGroup.SetCollisionFlags(CollisionTypes_World | CollisionTypes_Unknown4);
	m_rayGroup.SetCollisionType(CollisionTypes_VehicleRay);
	SlSimdMath::SlVec(1.0f, 0.0f, 0.0f, 0.0f).Store(m_shadowMatrix.row[0]);
	SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(m_shadowMatrix.row[1]);
	SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f).Store(m_shadowMatrix.row[2]);
	SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f).Store(m_shadowMatrix.row[3]);
	m_lightLevel = 0.0f;
	m_lightState = kLight_Off;
	m_lightFlash = 1.0f;
	m_alternate = 0;
}

// a debug trace that is an empty function on PC (shared with SeNodeBase::SetOwnerFile)
void SlDebugTrace(int, const char*, ...)
{
}

void VehicleModel::Update(float dt)
{
	UpdateBrakeLights(dt);
	UpdateTankTracks(dt);
	const SlBody* const body = m_pBody;
	Racer* const racer = m_pRacer;
	if (body != 0 && (static_cast<unsigned char>(body->m_stateFlags) & SlCollisionObjectBase::kState_Active) != 0 && m_type == eVehicleType_Plane && racer != 0)
	{
		racer->m_pGhostLine->RenderDebug();
	}
}

// the loaded model's nodes found. Its entities are coloured white (and, unless the game
// keeps dynamic LODs, lose them); the body node is found by name; a transform node is created under
// the root. A car finds each wheel's suspension, strut and wheel nodes by the racer's names (their
// local transforms reset to their definitions), its mount from the suspension type (a double fork
// base also finds the forks ForkFL / ForkFR) and records the wheel's rest frames, its forks and its
// ray in the ray group. Every vehicle but type 3 finds its props, rudders, wing flaps and thrusters
// (Prop1 .. Thrust4); the stunt pivot (else the vehicle body) locator and the body locator last.
void VehicleModel::SetupModel(eVehicleTypes type, RacerInfo* info, const char* bodyName)
{
	using namespace SlSimdMath;
	if (m_pEntity.Get() == 0)
	{
		return;
	}
	SePtr<SeGraphNode> entity(m_pEntity);
	const SlColourfRGBA white(1.0f, 1.0f, 1.0f, 1.0f);
	SeInstanceEntityNode::SetColourMul(entity, white, 1, 1);
	if (GameManager::ms_pSE_RTTI_SINGLETON->m_dynamicLods == 0)
	{
		Se_TPointerArray<SeGraphNode> entities;
		SeGraphNodeFindVisitor visitor = { &entities };
		m_pEntity->VisitDecendantsThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI, visitor, 0);
		for (unsigned int i = 0; i < entities.GetSize(); ++i)
		{
			static_cast<SeInstanceEntityNode*>(entities[i])->DebugDisableDynamicLods();
		}
	}
	if (bodyName != 0)
	{
		m_pBodyNode = SePtr<SeGraphNode>(m_pEntity->FindNodeByName(bodyName).Get());
	}
	m_pTransformNode = SeCreateNode<SeInstanceTransformNode>();
	m_pEntity->AddChildTail(SePtr<SeGraphNode>(m_pTransformNode));

	if (type == eVehicleType_Car)
	{
		// the forks of a double fork base at the front
		m_hasFrontForks = 0;
		for (int i = 0; i < 10; ++i)
		{
			if (info->m_suspensionTypes[i] == g_DoubleForkBaseHash && (i == 0 || i == 1 || i == 4))
			{
				m_hasFrontForks = 1;
			}
		}
		for (int i = 0; i < 10; ++i)
		{
			sWheel& wheel = m_wheels[i];
			wheel.m_pPositionNode = m_pEntity->FindChildWithTag(info->m_pSuspensions[i]);
			wheel.m_pTurnNode = m_pEntity->FindChildWithTag(info->m_pStruts[i]);
			wheel.m_pRollNode = m_pEntity->FindChildWithTag(info->m_pWheels[i]);
			VehicleModel_ResetTransformsToDefinition(SePtr<SeGraphNode>(wheel.m_pPositionNode));
			VehicleModel_ResetTransformsToDefinition(SePtr<SeGraphNode>(wheel.m_pTurnNode));
			VehicleModel_ResetTransformsToDefinition(SePtr<SeGraphNode>(wheel.m_pRollNode));
			const unsigned int suspension = info->m_suspensionTypes[i];
			if (suspension == g_SuspensionType3Hash)
			{
				wheel.m_mount = WheelMount_Type3;
			}
			else if (suspension == g_SwingarmHash)
			{
				wheel.m_mount = WheelMount_Swingarm;
			}
			else if (suspension == g_WishboneHash)
			{
				wheel.m_mount = WheelMount_Wishbone;
			}
			else if (suspension == g_DoubleForkBaseHash)
			{
				wheel.m_mount = WheelMount_DoubleForkBase;
				wheel.m_fork0.m_pNode = m_pEntity->FindChildWithTag("ForkFL");
				wheel.m_fork1.m_pNode = m_pEntity->FindChildWithTag("ForkFR");
				VehicleModel_ResetTransformsToDefinition(SePtr<SeGraphNode>(wheel.m_fork0.m_pNode));
				VehicleModel_ResetTransformsToDefinition(SePtr<SeGraphNode>(wheel.m_fork1.m_pNode));
			}
			else
			{
				wheel.m_mount = WheelMount_None;
			}
		}
		for (int i = 0; i < 10; ++i)
		{
			sWheel& wheel = m_wheels[i];
			SeInstanceTransformNode* const suspension = wheel.m_pPositionNode.Get();
			if (suspension == 0)
			{
				continue;
			}
			wheel.m_pReferenceNode = VehicleModel_FindFlaggedTransformParent(SePtr<SeGraphNode>(suspension));
			wheel.m_restLocal = suspension->m_local;
			if (wheel.m_pRollNode.Get() != 0)
			{
				(SlVec(wheel.m_pRollNode->m_world.row[3]) - SlVec(suspension->m_world.row[3])).Store(wheel.m_rollOffset);
			}
			Multiply(Inverse(SlMat(wheel.m_pReferenceNode->m_world)), suspension->m_world).Store(wheel.m_positionInReference);
			// each fork's rest offset from the suspension node, its axis (the fork's up, without x)
			// and its pivot (one unit up the fork, in the reference frame; w the negated cosine of
			// the fork's tilt from the up)
			sWheelForkBase* const forks[2] = { &wheel.m_fork0, &wheel.m_fork1 };
			for (unsigned int k = 0; k < 2; ++k)
			{
				sWheelForkBase& fork = *forks[k];
				const SeInstanceTransformNode* const node = fork.m_pNode.Get();
				if (node == 0)
				{
					continue;
				}
				(SlVec(node->m_local.row[3]) - SlVec(suspension->m_local.row[3])).Store(fork.m_rest);
				fork.m_rest.W() = node->m_world.row[3].X() - suspension->m_world.row[3].X();
				(SlVec(node->m_world.row[3]) + SlVec(node->m_world.row[1])).Store(fork.m_pivot);
				InverseTransformPoint(fork.m_pivot, wheel.m_pReferenceNode->m_world).Store(fork.m_pivot);
				fork.m_axis = node->m_world.row[1];
				fork.m_axis.X() = 0.0f;
				Normalise3(SlVec(fork.m_axis)).Store(fork.m_axis);
				SlVector4 up = node->m_world.row[1];
				up.X() = 0.0f;
				fork.m_pivot.W() = SL_CLAMP(-Dot3(Normalise3(SlVec(up)), SlVec(0.0f, 1.0f, 0.0f, 0.0f)).X(), -1.0f, 1.0f);
			}
			SeInstanceTransformNode* const roll = wheel.m_pRollNode.Get();
			if (roll == 0)
			{
				continue;
			}
			if (wheel.m_pReferenceNode.Get() == 0)
			{
				wheel.m_pReferenceNode = VehicleModel_FindFlaggedTransformParent(SePtr<SeGraphNode>(roll));
			}
			Multiply(Inverse(SlMat(wheel.m_pReferenceNode->m_world)), roll->m_world).Store(wheel.m_rollInReference);
			// the wheel's ray, its results in the record
			wheel.m_ray = m_rayGroup.m_rays.Add();
			m_rayGroup.m_rays[wheel.m_ray].SetResultPointers(wheel.m_rayResults, 5);
			const SeInstanceTransformNode* const turn = wheel.m_pTurnNode.Get();
			if (turn != 0)
			{
				Multiply(Inverse(SlMat(turn->m_world)), roll->m_world).Store(wheel.m_rollInTurn);
			}
			else
			{
				SlMat::Identity().Store(wheel.m_rollInTurn);
			}
		}
	}
	if (type != eVehicleType_Transform)
	{
		for (int i = 0; i < 4; ++i)
		{
			SlStringT<char> tag;
			tag.Sprintf("Prop%i", i + 1);
			m_props[i].m_pNode = m_pEntity->FindChildWithTag(tag.AsChar());
		}
		for (int i = 0; i < 4; ++i)
		{
			SlStringT<char> tag;
			tag.Sprintf("Rudder%i", i + 1);
			m_rudders[i].m_pNode = m_pEntity->FindChildWithTag(tag.AsChar());
		}
		for (int i = 0; i < 4; ++i)
		{
			SlStringT<char> tag;
			tag.Sprintf("Flap%i", i + 1);
			m_wingFlaps[i].m_pNode = m_pEntity->FindChildWithTag(tag.AsChar());
		}
		for (int i = 0; i < 4; ++i)
		{
			SlStringT<char> tag;
			tag.Sprintf("Thrust%i", i + 1);
			m_thrusters[i].m_pNode = m_pEntity->FindChildWithTag(tag.AsChar());
		}
	}
	m_pPivot = static_cast<SeInstanceLocatorNode*>(FindLocator(SePtr<SeGraphNode>(m_pEntity), "stuntpivot"));
	if (m_pPivot.Get() == 0)
	{
		m_pPivot = static_cast<SeInstanceLocatorNode*>(FindLocator(SePtr<SeGraphNode>(m_pEntity), "vehiclebody"));
	}
	m_pBodyLocator = m_pEntity->FindNodeByName("se_locator_vehiclebody");
}

// The procedural animation nodes (m_parts).
void VehicleModel::CleanupProcNodes()
{
	for (unsigned int i = 0; i < m_parts.size(); ++i)
	{
		delete m_parts[i];
	}
	m_parts.clear();
}

void VehicleModel::OnSetRegionLogo(SlRenderContext& context, void*)
{
	if (m_pEntity.Get() == 0)
	{
		return;
	}
	Se_TPointerArray<SeGraphNode> entities;
	SeGraphNodeFindVisitor visitor = { &entities };
	m_pEntity->VisitDecendantsThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI, visitor, 0);
	SlResPtr<SlTexture> logos[3];
	SlResPtr<SlTexture> logo;
	int passes = 0;
	for (;;)
	{
		bool found = false;
		for (unsigned int i = 0; i < entities.GetSize(); ++i)
		{
			const SlResPtr<SlModel> model = static_cast<SeInstanceEntityNode*>(entities[i])->m_pSceneEntity->GetModel();
			if (model.Get() == 0)
			{
				continue;
			}
			const unsigned int count = model->m_materialCount;
			for (unsigned int j = 0; j < count; ++j)
			{
				const SlResPtr<SlMaterial2> material = model->GetMaterial(context, j);
				if (material.Get() == 0)
				{
					continue;
				}
				for (unsigned int k = 0; k < 8; ++k)
				{
					const SlSampler* const sampler = material->m_samplers[k];
					if (sampler == 0 || sampler->m_texture.Get() == 0)
					{
						continue;
					}
					SlTexture* const texture = sampler->m_texture.Get();
					const unsigned int hash = texture->m_nameHash;
					int colour;
					if (hash == VehicleModelSetup_Hash("assets/default/characters/segabot/sourceimages/dreamcastlogo_orange_diff.tga.texture", kFnvOffsetBasis))
					{
						colour = kLogo_Orange;
					}
					else if (hash == SlStringIdHash<82>::Calc("assets/default/characters/segabot/sourceimages/dreamcastlogo_red_diff.tga.texture", kFnvOffsetBasis))
					{
						colour = kLogo_Red;
					}
					else if (hash == SlStringIdHash<83>::Calc("assets/default/characters/segabot/sourceimages/dreamcastlogo_blue_diff.tga.texture", kFnvOffsetBasis))
					{
						colour = kLogo_Blue;
					}
					else
					{
						continue;
					}
					if (logo.Get() == 0)
					{
						logos[colour] = SlResPtr<SlTexture>(texture);
						found = true;
					}
					else
					{
						material->SetTexture(context, k, &logo);
					}
				}
				SlDebugTrace(5, "Material %08x = %s", material->m_nameHash, material->m_pName);
			}
		}
		if (!found)
		{
			break;
		}
		switch (SumoPlatform::GetInstance()->m_localeRegion)
		{
		case SumoPlatformRegion_NorthAmerica:
			logo = logos[kLogo_Red];
			break;
		case SumoPlatformRegion_Asia:
		case SumoPlatformRegion_China:
		case SumoPlatformRegion_Korea:
		case SumoPlatformRegion_Taiwan:
			logo = logos[kLogo_Orange];
			break;
		case SumoPlatformRegion_Japan:
			logo = logos[kLogo_Orange];
			break;
		case SumoPlatformRegion_Unknown7:
			logo = logos[kLogo_Orange];
			break;
		case SumoPlatformRegion_Europe:
			logo = logos[kLogo_Blue];
			break;
		case SumoPlatformRegion_Oceania:
		case SumoPlatformRegion_Unknown10:
		case SumoPlatformRegion_RestOfWorld:
			logo = logos[kLogo_Blue];
			break;
		case SumoPlatformRegion_Unknown:
		case SumoPlatformRegion_Unknown12:
		default:
			logo = logos[kLogo_Red];
			return;
		}
		if (logo.Get() == 0 || ++passes > 1)
		{
			break;
		}
	}
}

// the first material named `name` among the entities under the root (the record itself is not read)
SlResPtr<SlMaterial2> VehicleMaterial::FindMaterial(SeInstanceTransformNode* root, const char* name)
{
	if (root == 0)
	{
		return SlResPtr<SlMaterial2>();
	}
	Se_TPointerArray<SeGraphNode> entities;
	SeGraphNodeFindVisitor visitor = { &entities };
	root->VisitDecendantsThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI, visitor, 0);
	for (unsigned int i = 0; i < entities.GetSize(); ++i)
	{
		const SlResPtr<SlModel> model = static_cast<SeInstanceEntityNode*>(entities[i])->m_pSceneEntity->GetModel();
		if (model.Get() == 0)
		{
			continue;
		}
		const unsigned int count = model->m_materialCount;
		for (unsigned int j = 0; j < count; ++j)
		{
			SlResPtr<SlMaterial2> material = model->GetMaterial(j);
			if (material.Get() != 0 && strcmp(material->m_pName, name) == 0)
			{
				return material;
			}
		}
	}
	return SlResPtr<SlMaterial2>();
}

void VehicleModel::Destroy()
{
	RemoveFromWorld();
	CleanupProcNodes();
	if (m_pAnimator != 0)
	{
		delete m_pAnimator;
		m_pAnimator = 0;
	}
	for (int i = 0; i < 10; ++i)
	{
		m_wheels[i].m_pTurnNode = 0;
		m_wheels[i].m_pRollNode = 0;
	}
	m_lightMaterial.m_pMaterial.Reset();
	m_pEntity = 0;
	m_pBodyNode = 0;
	m_pTransformNode = 0;
	for (int i = 0; i < 2; ++i)
	{
		if (m_pBalls[i] != 0)
		{
			delete m_pBalls[i];
			m_pBalls[i] = 0;
		}
	}
	if (m_pBody != 0)
	{
		if (m_type == eVehicleType_Boat)
		{
			for (int i = 0; i < 4; ++i)
			{
				WaterSurfaceProperties& water = static_cast<BoatPhysics*>(m_pBody)->m_pBuoyancy->m_corners[i].m_water;
				WaterSurfaceSample* const sample = water.m_pSample;
				if (sample != 0)
				{
					if (g_pGlobalAllocator == 0)
					{
						g_pGlobalAllocator = GetGlobalAllocator();
					}
					g_pGlobalAllocator->Free(sample, 0);
					water.m_pSample = 0;
				}
			}
		}
		SlBody* const body = m_pBody;
		if (body != 0)
		{
			body->~SlBody();
			SlPhysicsAllocator::ms_pFreeFunc(body);
		}
		m_pBody = 0;
		if (m_pListener != 0)
		{
			delete m_pListener;
		}
	}
	if (m_pTyreMarks != 0)
	{
		delete m_pTyreMarks;
		m_pTyreMarks = 0;
	}
	m_type = 0xFF;
	m_pFile = 0;
	if (m_pShadow != 0)
	{
		m_pShadow->Destroy();
		m_pShadow = 0;
	}
}

void VehicleModel::AddProcNode(const char* name, AnimationProcNode::eAxis axis, AnimationProcNode::eInput input, void* data)
{
	SeGraphNode* const root = m_pEntity;
	if (root == 0)
	{
		return;
	}
	const SePtr<SeGraphNode> animator(root->FindFirstDecendantInternalThatDeriveFrom(SeInstanceAnimatorNode::m_SE_RTTI).Get());
	if (animator.Get() == 0)
	{
		return;
	}
	AnimationProcNode* const node = new AnimationProcNode();
	if (node == 0)
	{
		return;
	}
	SePtr<SeInstanceTransformNode> transform;
	const SePtr<SeGraphNode> found(m_pEntity->FindNodeByName(name).Get());
	if (found.Get() != 0 && found->DerivesFrom(SeInstanceTransformNode::m_SE_RTTI) != 0)
	{
		transform = SePtr<SeInstanceTransformNode>(static_cast<SeInstanceTransformNode*>(found.Get()));
	}
	node->Init(transform, SePtr<SeInstanceAnimatorNode>(static_cast<SeInstanceAnimatorNode*>(animator.Get())), name, axis, input, data);
	m_parts.push_back(node);
}

// the light record's "gColourAdd" (the task data points at the record)
void VehicleModel::OnCreateVehicleMaterial(SlRenderContext& context, void* data)
{
	VehicleMaterial* const record = *static_cast<VehicleMaterial**>(data);
	const SlResPtr<SlMaterial2> material = record->FindMaterial(m_pEntity, record->m_name);
	if (material.Get() != 0)
	{
		unsigned int slot = 0;
		const SlShaderConstantDesc* const member = material->FindBufferMember(context, SlStringIdHash<11>::Calc("gColourAdd", kFnvOffsetBasis), &slot);
		if (member != 0 && member->m_class == 1 && member->m_columns == 4 &&
			(member->m_type == 0 || member->m_type == 1))
		{
			record->m_slot = slot;
			record->m_offset = static_cast<unsigned int>(member->m_offset) * 2;
			record->m_pMaterial = material;
			if (member->m_type == 1)
			{
				record->m_offset |= 1;
			}
		}
	}
}

// the tank track record's "gTextureAnimationMtxV", when it names a material
void VehicleModel::OnCreateTankTrackMaterial(SlRenderContext& context, void* data)
{
	VehicleMaterial* const record = *static_cast<VehicleMaterial**>(data);
	if (record->m_name != 0)
	{
		const SlResPtr<SlMaterial2> material = record->FindMaterial(m_pEntity, record->m_name);
		if (material.Get() != 0)
		{
			unsigned int slot = 0;
			const SlShaderConstantDesc* const member = material->FindBufferMember(context, SlStringIdHash<22>::Calc("gTextureAnimationMtxV", kFnvOffsetBasis), &slot);
			if (member != 0 && member->m_class == 1 && member->m_columns == 4 &&
				(member->m_type == 0 || member->m_type == 1))
			{
				record->m_slot = slot;
				record->m_offset = static_cast<unsigned int>(member->m_offset) * 2;
				record->m_pMaterial = material;
				if (member->m_type == 1)
				{
					record->m_offset |= 1;
				}
			}
		}
	}
}

VehicleModel::~VehicleModel()
{
	Destroy();
}

// the model file's entity ("<name>_car.mb", "_boat.mb", "_plane.mb" or "_transform.mb") is
// instanced -- or, for a racer flagged 4, the racer node's "se_animator_bdjoe_car.skeleton" taken
// And set up with the racer's attach-player locator; an animator is made for it when there is an
// animation state. The physics body made for the type is finished for it (cars take the entity's
// name), marked by type (car 0x10, plane 0x40, boat 0x20) and gets balls on chains for the racer's
// "chain0N_link01" nodes. Boats get a shadow; the Segabot gets its region logo; a brake light material
// gets its colour (the info's 0..1 RGB) and a tank track material is looked up. The model starts hidden.
void VehicleModel::Create(Racer* racer, eVehicleTypes type, SeFile* file, sAnimStateInfo* animState,
	RacerAnimParams* animParams, RacerInfo* info)
{
	m_pRacer = racer;
	m_type = type;
	m_pFile = file;
	m_pBody = 0;
	m_pTyreMarks = 0;
	char modelName[256];
	const char* attach;
	switch (type)
	{
	case eVehicleType_Plane:
		sprintf(modelName, "%s_plane.mb", info->m_pName);
		attach = info->m_pAttachPlayerToPlane;
		break;
	case eVehicleType_Boat:
		sprintf(modelName, "%s_boat.mb", info->m_pName);
		attach = info->m_pAttachPlayerToBoat;
		m_pShadow = new (16) BoatShadow(info->m_pName);
		break;
	case eVehicleType_Transform:
		sprintf(modelName, "%s_transform.mb", info->m_pName);
		attach = info->m_pAttachPlayerToTransformer;
		break;
	default:
		sprintf(modelName, "%s_car.mb", info->m_pName);
		attach = info->m_pAttachPlayerToCar;
		break;
	}
	m_pBody = CreatePhysicsBody(type, racer);
	if (m_pFile.Get() != 0)
	{
		if (m_pRacer->m_useCarSkeleton != 0)
		{
			SePtr<SeGraphNode> node = m_pRacer->GetNode();
			m_pEntity = node->FindNodeByName("se_animator_bdjoe_car.skeleton");
		}
		else
		{
			const unsigned int count = static_cast<unsigned int>(InterlockedExchangeAdd(&m_pFile->m_definitions.m_count, 0));
			for (unsigned int i = 0; i < count; ++i)
			{
				SeDefinitionNode* const definition = static_cast<SeDefinitionNode*>(m_pFile->m_definitions.m_ppItems[i]);
				if (definition != 0 &&
					(definition->DerivesFrom(SeDefinitionEntityNode::m_SE_RTTI) != 0 ||
						definition->DerivesFrom(SeDefinitionAnimatorNode::m_SE_RTTI) != 0) &&
					definition->GetParent().Get() == 0)
				{
					const char* name = definition->GetName();
					if (strstr(name, modelName) != 0)
					{
						m_pEntity = definition->Instance(0, 0, 1);
						break;
					}
				}
			}
		}
		if (m_pEntity.Get() != 0)
		{
			SetupModel(type, info, attach);
		}
		if (animState != 0 && m_pEntity.Get() != 0)
		{
			Animator* const animator = new Animator();
			m_pAnimator = animator;
			animator->Create(m_pEntity.Get(), animState, animParams, eAnimatorPriorityLevel_Low, type == eVehicleType_Transform);
		}
	}
	SlBody* const body = m_pBody;
	if (body != 0)
	{
		SePtr<SeInstanceTransformNode> link;
		switch (m_type)
		{
		case eVehicleType_Car:
		{
			static_cast<CarPhysics*>(body)->OnCreate();
			const char* name;
			if (m_pEntity.Get() == 0)
			{
				name = "noname";
			}
			else
			{
				name = m_pEntity->GetName();
			}
			body->SetName(name);
			body->m_userFlags = kBodyUser_Car;
			SeInstanceTransformNode* const entity = m_pRacer->m_models[eVehicleType_Car].m_pEntity.Get();
			if (entity != 0)
			{
				BallOnChain** ball = m_pBalls;
				for (int chain = 1; chain <= 2; ++chain, ++ball)
				{
					char linkName[16];
					sprintf_s(linkName, sizeof(linkName), "chain0%d_link0%d", chain, 1);
					link = entity->FindNodeByName(linkName);
					if (link.Get() != 0 && *ball == 0)
					{
						#pragma warning(suppress: 4316)  // the global new (4-byte aligned), as the original allocates it
						*ball = new BallOnChain(this, m_pRacer, entity, chain);
					}
				}
			}
			break;
		}
		case eVehicleType_Plane:
		{
			static_cast<SlAeroplane*>(body)->OnCreate();
			body->m_userFlags = kBodyUser_Plane;
			SeInstanceTransformNode* const entity = m_pRacer->m_models[eVehicleType_Plane].m_pEntity.Get();
			if (entity != 0)
			{
				BallOnChain** ball = m_pBalls;
				for (int chain = 1; chain <= 2; ++chain, ++ball)
				{
					char linkName[16];
					sprintf_s(linkName, sizeof(linkName), "chain0%d_link0%d", chain, 1);
					link = entity->FindNodeByName(linkName);
					if (link.Get() != 0 && *ball == 0)
					{
						#pragma warning(suppress: 4316)  // the global new (4-byte aligned), as the original allocates it
						*ball = new BallOnChain(this, m_pRacer, entity, chain);
					}
				}
			}
			break;
		}
		case eVehicleType_Boat:
		{
			static_cast<BoatPhysics*>(body)->OnCreate();
			body->m_userFlags = kBodyUser_Boat;
			SeInstanceTransformNode* const entity = m_pRacer->m_models[eVehicleType_Boat].m_pEntity.Get();
			if (entity != 0)
			{
				BallOnChain** ball = m_pBalls;
				for (int chain = 1; chain <= 2; ++chain, ++ball)
				{
					char linkName[16];
					sprintf_s(linkName, sizeof(linkName), "chain0%d_link0%d", chain, 1);
					link = entity->FindNodeByName(linkName);
					if (link.Get() != 0 && *ball == 0)
					{
						#pragma warning(suppress: 4316)  // the global new (4-byte aligned), as the original allocates it
						*ball = new BallOnChain(this, m_pRacer, entity, chain);
					}
				}
			}
			break;
		}
		}
	}
	if (_stricmp(info->m_pName, "segabot") == 0)
	{
		SlRenderer::AddRenderTask(this, &VehicleModel::OnSetRegionLogo, 0, 0);
	}
	const char* const lights = info->m_pBrakeLightMaterial;
	if (strcmp(lights, "(none)") != 0)
	{
		const int red = static_cast<int>(info->m_brakeColourRed * 255.0f);
		const int green = static_cast<int>(info->m_brakeColourGreen * 255.0f);
		const int blue = static_cast<int>(info->m_brakeColourBlue * 255.0f);
		int redByte = red;
		if (redByte < 0)
		{
			redByte = 0;
		}
		else if (redByte > 0xFF)
		{
			redByte = 0xFF;
		}
		int greenByte = green;
		if (greenByte < 0)
		{
			greenByte = 0;
		}
		else if (greenByte > 0xFF)
		{
			greenByte = 0xFF;
		}
		int blueByte = blue;
		if (blueByte < 0)
		{
			blueByte = 0;
		}
		else if (blueByte > 0xFF)
		{
			blueByte = 0xFF;
		}
		const unsigned int colour = (redByte << 8 | greenByte) << 8 | blueByte;
		m_lightMaterial.m_name = lights;
		m_lightMaterial.m_boost = info->m_brakeColourMultiplier;
		m_brakeColour = SlColour<2, 1, 0, 3>(colour);
		m_lightMaterial.m_colour = SlColour<2, 1, 0, 3>(colour);
		m_reverseColour = SlColour<2, 1, 0, 3>(0xFFFFFFu);
		VehicleMaterial* record = &m_lightMaterial;
		SlRenderer::AddRenderTask(this, &VehicleModel::OnCreateVehicleMaterial, &record, sizeof(record));
	}
	const char* const tracks = info->m_pTankTrackMaterial;
	if (tracks != 0 && strcmp(tracks, "(none)") != 0)
	{
		VehicleMaterial* record = &m_trackMaterial;
		record->m_name = tracks;
		SlRenderer::AddRenderTask(this, &VehicleModel::OnCreateTankTrackMaterial, &record, sizeof(record));
	}
	Disable(1, 1);
}
