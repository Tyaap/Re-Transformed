
#include "SlParticle/Common/SlParticleSystem.h"
#include "CollisionTypes.h"
#include "SlParticle/Common/SlParticleContainer.h"
#include "SlPhysics/Common/SlXML.h"
#include "WeaponObject_MachineGun.h"
#include "SlMaths/Common/SlQuickRand32.h"
#include "Libraries/Race/Source/WeaponObject_MachineGunParams.h"
#include "Libraries/Race/Source/Racer.h"
#include "GameAudioManager.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "Libraries/Race/Source/World.h"
#include "RaceHandler.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "WeaponLaunchProperties.h"
#include "SeParticle/Common/SeParticleManager.h"
#include "SeParticle/Common/SeParticleSystem_Attributes.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "RacerCollisionListener.h"
#include "Libraries/Race/Source/NetCollisionManager.h"
#include "WeaponObject.h"
#include "SlPhysics/Common/SlCollisionObjectClasses.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlParticle/Common/SlParticleEmitter.h"
#include "SlMaths/Common/SlMathUtils.h"
#include "SeParticle/Common/SeParticleEmitter.h"
#include "SlParticle/Common/SlParticleStyle.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SeCore/Common/SeTickRate.h"
#include "SlParticle/Common/SlParticle.h"
#include "eVehicleTypes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <math.h>

// fire rate, speed, distance, plane angular velocity scale, gun offset (x, y, z), random offset
WeaponObject_MachineGun::Params g_WeaponObject_MachineGun_params = {
	0.1f, 1000.0f, 2000.0f, 0.08f, 0.9f, 0.15f, -0.8f, 0.1f };  // 0x00B6B874
extern const char* g_WeaponObject_MachineGun_NetNames[47] = {
	"kWPN_ROCKET", "kWPN_ROCKET_ALT", "kWPN_ARENA_ROCKET", "kWPN_1ST_PLACE_ATTACK_PROJECTILE",
	"kWPN_TORPEDO", "kWPN_TORPEDO_ALT", "kWPN_ARENA_TORPEDO", "kWPN_AIR_MACHINEGUN",
	"kWPN_AIR_HOMINGBOLT", "kWPN_NON_HOMING_ROCKET", "kWPN_NON_HOMING_ROCKET_ALT", "kWPN_ARENA_NON_HOMING_ROCKET",
	"kWPN_WATER_ICE_CANNON", "kWPN_WATER_ICE_CANNON_ALT", "kWPN_AIR_ICE_CANNON", "kWPN_ENEMY_LASER",
	"kWPN_ROCKET_ALLSTAR", "kWPN_FLIPPY", "kWPN_FLIPPY_ALT", "kWPN_AIR_ICE_CANNON_ALT",
	"KWPN_MAX_ROCKET_VARIENTS", "kWPN_ALLSTAR", "kWPN_BOOST", "kWPN_SHIELD",
	"kWPN_MINE", "kWPN_MINE_ALLSTAR", "kWPN_FIREWORK", "kWPN_WATER_WAVEPUSH",
	"kWPN_STARPOWERBOOST", "kWPN_SHOWBOAT", "kWPN_BLAST", "kWPN_BLAST_ALLSTAR",
	"kWPN_WARP", "kWPN_CHARGELASER", "KWPN_1ST_PLACE_ATTACK", "kWPN_NON_HOMING_STICKY",
	"KWPN_RC_HOMING_MISSILE", "kWPN_TIME", "kWPN_SUPER_GLOVE", "kWPN_PURSUIT",
	"kWPN_MAX_TYPES", "kWPN_EXPLOSION_BOMB", "kWPN_EXPLOSION_ROCKET", "kWPN_EXPLOSION_NON_HOMING_ROCKET",
	"kWPN_EXPLOSION_PUFFERFISH", "kWPN_EXPLOSION_ALL_STAR_ROCKET", "kWPN_EXPLOSION_ALL_STAR_MINE"
};  // 0x00B6B658  ("kWPN_ROCKET", ... by type)
const char* g_WeaponObject_MachineGun_tracerSystem = "MachineGun_muzzle_tracer_PS";  // 0x00B6B714
const char* g_WeaponObject_MachineGun_flashSystem = "MachineGun_muzzle_flash_PS";  // 0x00B6B7D4
const char* g_WeaponObject_MachineGun_explosionSystem = "MachineGun_explosion_PS";  // 0x00B6B850
const char* g_WeaponObject_MachineGun_shrapnelSystem = "MachineGun_shrapnel_PS";  // 0x00B6B854

void WeaponObject_MachineGun::Params::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "Air_MachineGun", flags, 1);
	SlXML::AccessF32(group, "m_fFireDistance", &m_fFireDistance, flags, 100.0f, 10000.0f, 100.0f);
	SlXML::AccessF32(group, "m_fFireSpeed", &m_fFireSpeed, flags, 500.0f, 10000.0f, 10.0f);
	SlXML::AccessF32(group, "m_fFireRate", &m_fFireRate, flags, 0.01f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fPlaneAngVelMul", &m_fPlaneAngVelMul, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fXGunOffset", &m_fXGunOffset, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "m_fYGunOffset", &m_fYGunOffset, flags, -5.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "m_fZGunOffset", &m_fZGunOffset, flags, -5.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "m_fRandomOffset", &m_fRandomOffset, flags, -1.0f, 1.0f, 0.01f);
}

namespace
{
	// the particles of a container in the buffer not being written this frame
	inline int LiveParticles(const SlParticleContainer* container)
	{
		return container->m_buffers[g_SlParticle_BufferIndex.Get() ^ 1].m_count;
	}
}

void WeaponObject_MachineGun::TestCollision(const SlSimdMath::SlVector4& from, const SlSimdMath::SlVector4& to, unsigned int* hit)
{
	SlCollisionRay& ray = m_pWeapon->m_ray;
	const unsigned int interesting = RacerCollisionListener::GetVehicleInterestedCollisionMaterials(m_pWeapon->m_pOwnerRacer);
	SlSimdMath::SlVector4 direction;
	(SlSimdMath::SlVec(to) - SlSimdMath::SlVec(from)).Store(direction);
	if (ray.RayCast(from, direction, CollisionTypes_World | CollisionTypes_Racer | CollisionTypes_Boat | CollisionTypes_Plane,
		static_cast<SlCollisionObject*>(m_pWeapon->m_pOwnerRacer->GetPhysicsBody()), 0, 0.0f, 0xFFFFFFFF) == 0)
	{
		return;
	}
	const unsigned int count = ray.m_numHits;
	for (unsigned int i = 0; i < count; ++i)
	{
		const SlCollisionRayCastResult& result = ray.m_pResults[i];
		SlCollisionObject* const object = result.m_pObject;
		if ((object->m_userFlags & kBodyUser_Vehicle) != 0)
		{
			Racer* const racer = RaceHandler::GetCarWithPhysicsBody(object->GetAsPhysicsBody());
			if (racer != 0)
			{
				if (racer->IsLocallyControlled() &&
					m_pWeapon->AllowCollisionWithRacer(racer) != 0)
				{
					RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager.SendNetMessage_PhantomRacerCollision(
						NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON, &m_pWeapon->m_collision, racer,
						g_WeaponObject_MachineGun_NetNames[m_pWeapon->m_type]);
				}
				*hit = 1;
			}
		}
		else if ((interesting & RacerCollisionListener::RemoveIgnoredFlags(result.m_material[0])) != 0)
		{
			*hit = 1;
		}
	}
}

inline MachineGunPSystem::MachineGunPSystem()
{
	m_racers[0] = 0;
	m_racers[1] = 0;
	m_racers[2] = 0;
	m_racers[3] = 0;
	m_turn = 0;
}

// A node goes under a new parent (the given one, when there is one and it is not its parent already).
void MachineGun_MoveToParent(SePtr<SeGraphNode> node, SeGraphNode* parent)
{
	if (node.Get() != 0 && node->GetParent().Get() != parent && parent != 0)
	{
		node->RemoveFromGraph(0);
		parent->AddChildTail(SePtr<SeGraphNode>(node));
	}
}

// The racer most straight ahead of the gun: its direction from the origin (in the shooter's frame,
// not normalised), the racer and how straight ahead (the z of the normalised direction).
static void MachineGun_FindTarget(SlSimdMath::SlVector4* direction, Racer** target, Racer* self,
	const SlSimdMath::SlVector4* origin, float* best)
{
	using namespace SlSimdMath;
	*best = -1.0f;
	*target = 0;
	SlVec(g_SlVector4_ZAxis).Store(*direction);
	const unsigned int count = RaceHandler::m_iNumActiveRacers;
	for (unsigned int i = 0; i < count; ++i)
	{
		Racer* const racer = RaceHandler::m_ppCar != 0 && static_cast<int>(i) >= 0 && static_cast<int>(i) < RaceHandler::m_iNumCarsInRace ? RaceHandler::m_ppCar[i] : 0;
		if (racer == 0 || racer == self)
		{
			continue;
		}
		const SlVec local = InverseTransformPoint(racer->GetPhysicsBody()->m_shapeTransform.row[3],
			static_cast<SeInstanceTransformNode*>(self->GetNode().Get())->m_local);
		const SlVec toRacer = local - SlVec(*origin);
		const float straight = Dot3(Normalise3(toRacer), SlVec(g_SlVector4_ZAxis)).X();
		if (straight > *best)
		{
			*best = straight;
			toRacer.Store(*direction);
			*target = racer;
		}
	}
}

// Every tracer particle of the buffer not being written this frame, as the step it took.
void WeaponObject_MachineGun::LoopThroughTracers(void (WeaponObject_MachineGun::* callback)(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, unsigned int*), float dt)
{
	using namespace SlSimdMath;
	if (m_pTracer.Get() == 0)
	{
		return;
	}
	const SlInstanceParticleSystem* const system = m_pTracer->m_pSystem;
	for (unsigned int i = 0; i < system->m_containers.m_uCount; ++i)
	{
		const SlParticleContainer* const container = static_cast<const SlParticleContainer*>(system->m_containers.m_ppData[i]);
		const SlParticleContainerBuffer& buffer = container->m_buffers[g_SlParticle_BufferIndex.Get() ^ 1];
		if (buffer.m_streams[0] == 0)
		{
			continue;
		}
		const SlVector4* position = buffer.m_streams[1];
		const SlVector4* velocity = buffer.m_streams[2];
		for (unsigned int n = buffer.m_count; n != 0; --n)
		{
			unsigned int unused;
			SlVector4 previous;
			(SlVec(*position) - SlVec::Splat(dt) * SlVec(*velocity)).Store(previous);
			(this->*callback)(previous, *position, &unused);
			++position;
			++velocity;
		}
	}
}

// The tracers against the world, with room for five hits per ray.
void WeaponObject_MachineGun::TestCollisions(float dt)
{
	SlCollisionRayCastResult results[5];
	m_pWeapon->m_ray.SetResultPointers(results, 5);
	LoopThroughTracers(&WeaponObject_MachineGun::TestCollision, dt);
	m_pWeapon->m_ray.SetResultPointers(0, 0);
}

// The gun mount in racer space (the tuning's offset; the racer is not read).
void WeaponObject_MachineGun::GetWeaponLauncherPosition(Racer* racer, SlSimdMath::SlVector4& position)
{
	const Params& params = g_WeaponObject_MachineGun_params;
	position = SlSimdMath::SlVec(params.m_fXGunOffset, params.m_fYGunOffset, params.m_fZGunOffset, 0.0f);
}

// Where a racer's gun aims: from the mount (on the centre line) along the racer's z, by a distance
// that closes on how straight ahead the best target is.
void WeaponObject_MachineGun::GetWeaponTargetPosition(Racer* racer, SlSimdMath::SlVector4& position, float& distance, float dt,
	Racer*& target)
{
	static float k_MIN_DIST = 10.0f;  // 0x00B6B898
	static float k_MAX_DIST = 500.0f;  // 0x00B6B89C
	static float k_DIST_PER_SEC = 500.0f;  // 0x00B6B894
	using namespace SlSimdMath;
	target = 0;
	SlVector4 mount;
	GetWeaponLauncherPosition(racer, mount);
	mount.X() = 0.0f;
	TransformPoint(SlVec(mount), SlMat(static_cast<SeInstanceTransformNode*>(racer->GetNode().Get())->m_local)).Store(position);

	float best = -1.0f;
	SlVector4 direction;
	SlVec(g_SlVector4_ZAxis).Store(direction);
	MachineGun_FindTarget(&direction, &target, racer, &mount, &best);

	if (k_MIN_DIST == k_MAX_DIST)
	{
		distance = k_MIN_DIST;
	}
	else
	{
		float goal = k_MAX_DIST;
		if (best > 0.92f)
		{
			goal = Dot3(SlVec(direction), SlVec(g_SlVector4_ZAxis)).X();
			if (goal < k_MIN_DIST)
			{
				goal = k_MIN_DIST;
			}
			else if (k_MAX_DIST < goal)
			{
				goal = k_MAX_DIST;
			}
		}
		if (dt == 0.0f)
		{
			distance = goal;
		}
		else
		{
			SlMoveTowards(&distance, goal, dt * k_DIST_PER_SEC);
		}
	}
	const SlVec along = SlVec::Splat(distance) * SlVec(static_cast<SeInstanceTransformNode*>(racer->GetNode().Get())->m_local.row[2]);
	(along + SlVec(position)).Store(position);
}

// One shot: the flash and a tracer from the gun on this side (the sides take turns), the tracer
// turned by the plane's rotation and carrying the racer's own velocity.
void WeaponObject_MachineGun::SpawnBullet(float dt)
{
	using namespace SlSimdMath;
	if (m_pWeapon == 0)
	{
		return;
	}
	const WeaponObject_MachineGun::Params& params = g_WeaponObject_MachineGun_params;
	SlVector4 mount;
	GetWeaponLauncherPosition(m_pWeapon->m_pOwnerRacer, mount);
	if ((m_side & 1) == 0)
	{
		mount.X() = mount.X() * -1.0f;
	}
	const float spread = params.m_fRandomOffset;
	const float half = spread * 0.5f;
	SlVector4 position;
	(SlVec(mount) - SlVec(-half, -half, -half, 0.0f)).Store(position);
	SlVector4 random;
	SlVec(spread, spread, spread, 0.0f).Store(random);

	if (m_pFlash.Get() != 0)
	{
		m_pFlash->OnReset();
		const SlInstanceParticleSystem* const system = m_pFlash->m_pSystem;
		for (unsigned int i = 0; i < system->m_emitters.m_uCount; ++i)
		{
			SlInstanceParticleEmitter* const emitter = static_cast<SlInstanceParticleEmitter*>(system->m_emitters.m_ppData[i]);
			emitter->m_pDefinition->m_spawnParams.m_positionAngle = position;
			emitter->m_pDefinition->m_spawnParams.m_positionAngleRandom = random;
		}
		m_pFlash->OnTrigger();
	}
	if (m_pTracer.Get() != 0)
	{
		const SlInstanceParticleSystem* const system = m_pTracer->m_pSystem;
		for (unsigned int i = 0; i < system->m_emitters.m_uCount; ++i)
		{
			SlInstanceParticleEmitter* const emitter = static_cast<SlInstanceParticleEmitter*>(system->m_emitters.m_ppData[i]);
			SlVector4 velocity = SlVec(0.0f, 0.0f, params.m_fFireSpeed, 0.0f);
			if (m_pWeapon->m_pOwnerRacer != 0)
			{
				const SlBody* const body = m_pWeapon->m_pOwnerRacer->GetPhysicsBody();
				SlVector4 spin;
				InverseRotate(SlVec(body->m_velocity.m_angular), body->m_worldTransform).Store(spin);
				const float yaw = spin.Y() * params.m_fPlaneAngVelMul;
				const float pitch = -spin.X() * params.m_fPlaneAngVelMul;
				const SlVec carried = InverseRotate(SlVec(body->m_velocity.m_linear), body->m_worldTransform);
				const float cosPitch = cosf(pitch);
				velocity.X() = sinf(yaw) * cosPitch * params.m_fFireSpeed;
				velocity.Y() = sinf(pitch) * params.m_fFireSpeed;
				velocity.Z() = cosf(yaw) * cosPitch * params.m_fFireSpeed;
				(carried + SlVec(velocity)).Store(velocity);
			}
			velocity.W() = 0.0f;
			emitter->m_pDefinition->m_spawnParams.m_velocitySpin = velocity;
			emitter->m_pDefinition->m_spawnParams.m_positionAngle = position;
			emitter->m_pDefinition->m_spawnParams.m_positionAngleRandom = random;
			emitter->SpawnFixedNumParticles(1, dt);
		}
	}
	const unsigned int sound = SlAudio_Wwise::GetIDFromString("Play_Laser_Fire");
	RaceHandler::m_pWorld->m_pAudioManager->PlaySoundOnRacer(sound, m_pWeapon->m_pOwnerRacer, 0, 1);
	++m_side;
	if (static_cast<unsigned int>(m_side) >= 2)
	{
		m_side = 0;
	}
}

// A new instance of the definition for each system.
void MachineGunPSystem::Create(SePtr<SeDefinitionNode> definition)
{
	for (unsigned int i = 0; i < 4; ++i)
	{
		m_systems[i] = SePtr<SeInstanceParticleSystemNode>(static_cast<SeInstanceParticleSystemNode*>(
			definition.Get() != 0 ? definition->Instance(0, 0, 1).Get() : 0));
		m_racers[i] = 0;
	}
	m_turn = 0;
}

void MachineGunPSystem::Trigger(Racer* racer)
{
	if (m_systems[m_turn].Get() == 0)
	{
		return;
	}
	const SlInstanceParticleSystem* const system = m_systems[m_turn]->m_pSystem;
	int alive = 0;
	for (unsigned int i = 0; i < system->m_containers.m_uCount; ++i)
	{
		alive += LiveParticles(static_cast<const SlParticleContainer*>(system->m_containers.m_ppData[i]));
	}
	if (alive != 0)
	{
		return;
	}
	if (m_systems[m_turn].Get() != 0 && racer != 0)
	{
		m_systems[m_turn]->OnReset();
		m_systems[m_turn]->OnTrigger();
		m_racers[m_turn] = racer;
		static SlQuickRand32 m_random;
		const float z = m_random.genrand_f32() * 0.1f - 0.05f;
		const float y = m_random.genrand_f32() * 0.6f - 0.3f;
		const float x = m_random.genrand_f32() * 1.2f - 0.6f;
		SlSimdMath::SlVec(_mm_set_ps(0.0f, z, y, x)).Store(m_offsets[m_turn]);
		const float shade = m_random.genrand_f32() * 0.3f + 0.5f;
		const __m128 scale = _mm_set_ps(shade, shade, shade, shade);
		for (unsigned int i = 0; i < m_systems[m_turn]->m_pSystem->m_emitters.m_uCount; ++i)
		{
			SlInstanceParticleEmitter* const emitter = static_cast<SlInstanceParticleEmitter*>(m_systems[m_turn]->m_pSystem->m_emitters.m_ppData[i]);
			SlSimdMath::SlVec(scale).Store(emitter->m_scaleMul);
		}
	}
	++m_turn;
	if (m_turn >= 4)
	{
		m_turn = 0;
	}
}

// The systems that fired stay on their racers, at the gun's mount plus their random offset.
void MachineGunPSystem::Update(float)
{
	using namespace SlSimdMath;
	for (unsigned int i = 0; i < 4; ++i)
	{
		if (m_systems[i].Get() != 0 && m_racers[i] != 0)
		{
			static const __m128 s_mount = _mm_set_ps(0.0f, -1.8f, 0.6f, 0.0f);
			const SlVec offset = SlVec(s_mount) + SlVec(m_offsets[i]);
			const SlMat frame(static_cast<SeInstanceTransformNode*>(m_racers[i]->GetNode().Get())->m_local);
			const SlVec position = TransformPoint(offset, frame);
			SeInstanceParticleSystemNode* const system = m_systems[i].Get();
			SlMatN(frame.r[0], frame.r[1], frame.r[2], position).Store(system->m_local);
			system->m_bLocalChanged = 1;
			system->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				CopyMatrix(m_systems[i].Get()->m_initialMatrix, m_systems[i].Get()->m_local);
			}
		}
	}
}

// A shot asked for last time goes off; while tracers fly the weapon stays alive and tests them.
void WeaponObject_MachineGun::OnWorldUpdate(float dt)
{
	if (m_needsFirstUpdate != 0)
	{
		SpawnBullet(dt);
		m_needsFirstUpdate = 0;
	}
	// Not in the original: at every tick (the world's part) each tracer is swept back from its latest place over
	// the time its particles moved since the last sweep (they are stepped at the display frames: none, one or more
	// steps a tick), so the sweeps follow one another along the tracers' paths at any tick and frame rate; with
	// the world's part held (SART_HOLDMASK), the original's sweep back by the update's dt
	float sweep = dt;
	if (SeTickRate::PartFast(SeTickRate::kPart_World))
	{
		const double stepped = SeParticleSystem_SteppedTime(m_pTracer.Get());
		if (stepped >= 0.0)
		{
			const double span = m_sweptTime >= 0.0 ? stepped - m_sweptTime : static_cast<double>(dt);
			const double most = 4.0 / static_cast<double>(SeTickRate::kBaseRate);
			sweep = static_cast<float>(span < 0.0 ? 0.0 : (span > most ? most : span));
			m_sweptTime = stepped;
		}
	}
	m_liveTracers = 0;
	if (m_pTracer.Get() != 0)
	{
		const SlInstanceParticleSystem* const system = m_pTracer->m_pSystem;
		for (unsigned int i = 0; i < system->m_containers.m_uCount; ++i)
		{
			m_liveTracers += LiveParticles(static_cast<const SlParticleContainer*>(system->m_containers.m_ppData[i]));
		}
	}
	if (m_liveTracers != 0)
	{
		m_pWeapon->m_age = 1.0f;
		if (sweep > 0.0f)
		{
			++SeTickRate::g_statGunSweeps;  // not in the original: self test
			SeTickRate::g_statGunSweptUs += static_cast<unsigned int>(sweep * 1000000.0f + 0.5f);
			TestCollisions(sweep);
		}
	}
}

void WeaponObject_MachineGun::Params::OnChangeParams()
{
	SeGraphNode* const system = SeParticleManager::ms_pSE_RTTI_SINGLETON->FindDefinition(g_WeaponObject_MachineGun_tracerSystem).Get();
	if (system == 0)
	{
		return;
	}
	const int count = static_cast<int>(ceil(g_WeaponObject_MachineGun_params.m_fFireDistance / g_WeaponObject_MachineGun_params.m_fFireSpeed / g_WeaponObject_MachineGun_params.m_fFireRate)) * 4;
	SePtr<SeGraphNode> child(system->m_pFirstChild);
	while (child.Get() != 0)
	{
		if (child->DerivesFrom(SeDefinitionParticleEmitterNode::m_SE_RTTI) != 0)
		{
			SeDefinitionParticleEmitterNode* const node = static_cast<SeDefinitionParticleEmitterNode*>(child.Get());
			SlDefinitionParticleEmitter* const emitter = node->m_pEmitter;
			emitter->m_pStyle->m_count = static_cast<unsigned int>(count) - 1 <= 0xFFFFE ? count : 256;
			emitter->m_timingParams.m_fSpawnRate = 0.0f;
			emitter->m_spawnParams.m_velocitySpin.X() = 0.0f;
			emitter->m_spawnParams.m_velocitySpin.Y() = 0.0f;
			emitter->m_spawnParams.m_velocitySpin.Z() = m_fFireSpeed;
			emitter->m_spawnParams.m_velocitySpin.W() = 0.0f;
			node->ReflectAttributeChanges();
		}
		child = child->m_pNextSibling;
	}
}

// the gun's impact systems follow their racers
void WeaponObject_MachineGun::Update(float elapsed)
{
	m_impacts.Update(elapsed);
}

void WeaponObject_MachineGun::OnHitObject(Racer* racer)
{
	if ((racer->m_statusController.m_activeStatusMask & status_Shield) == 0)
	{
		m_impacts.Trigger(racer);
		const unsigned int sound = SlAudio_Wwise::GetIDFromString("Play_Laser_Impact");
		RaceHandler::m_pWorld->m_pAudioManager->PlaySoundOnRacer(sound, racer, 0, 1);
		racer->PostRumbleEvent(kPlay_Rumble_Level_2, 0);
		racer->m_hitByWeapon = 1;
		racer->m_hitTimer0 = 0.0f;
		racer->m_hitTimer1 = 0.0f;
		return;
	}
	racer->PostRumbleEvent(kPlay_Rumble_Level_1, 0);
}

void WeaponObject_MachineGun::CreateEffects(Racer* racer)
{
	if (m_pTracer.Get() == 0)
	{
		g_WeaponObject_MachineGun_params.OnChangeParams();
		SeDefinitionParticleSystemNode* const tracer = static_cast<SeDefinitionParticleSystemNode*>(SeParticleManager::ms_pSE_RTTI_SINGLETON->FindDefinition(g_WeaponObject_MachineGun_tracerSystem).Get());
		SeDefinitionParticleSystemNode* const flash = static_cast<SeDefinitionParticleSystemNode*>(SeParticleManager::ms_pSE_RTTI_SINGLETON->FindDefinition(g_WeaponObject_MachineGun_flashSystem).Get());
		SeDefinitionParticleSystemNode* const spare = static_cast<SeDefinitionParticleSystemNode*>(SeParticleManager::ms_pSE_RTTI_SINGLETON->FindDefinition(g_WeaponObject_MachineGun_shrapnelSystem).Get());
		SeDefinitionParticleSystemNode* const impact = static_cast<SeDefinitionParticleSystemNode*>(SeParticleManager::ms_pSE_RTTI_SINGLETON->FindDefinition(g_WeaponObject_MachineGun_explosionSystem).Get());
		m_pTracer = SePtr<SeInstanceParticleSystemNode>(static_cast<SeInstanceParticleSystemNode*>(
			tracer != 0 ? tracer->Instance(0, 0, 1).Get() : 0));
		m_pFlash = SePtr<SeInstanceParticleSystemNode>(static_cast<SeInstanceParticleSystemNode*>(
			flash != 0 ? flash->Instance(0, 0, 1).Get() : 0));
		m_impacts.Create(SePtr<SeDefinitionNode>(impact));
		if (tracer != 0)
		{
			tracer->m_flags |= SeDefinitionParticleSystemNode::kSystemFlag_WorldSpace;
		}
		if (spare != 0)
		{
			spare->m_flags &= 0xFFFFFFFE;
		}
		if (impact != 0)
		{
			impact->m_flags &= 0xFFFFFFFE;
		}
		for (unsigned int i = 0; i < m_pTracer->m_pSystem->m_emitters.m_uCount; ++i)
		{
			static_cast<SlInstanceParticleEmitter*>(m_pTracer->m_pSystem->m_emitters.m_ppData[i])->m_fSpawnRateModifier = 0.0f;
		}
		m_pTracer->OnTrigger();
	}
	SeInstanceNode* const effects = RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode;
	MachineGun_MoveToParent(m_pTracer, racer->GetNode().Get());
	MachineGun_MoveToParent(m_pFlash, racer->GetNode().Get());
	for (unsigned int i = 0; i < 4; ++i)
	{
		MachineGun_MoveToParent(m_impacts.m_systems[i], effects);
	}
}

// The systems leave the graph; the tracer and flash for good.
void WeaponObject_MachineGun::DestroyEffects()
{
	if (m_pTracer.Get() != 0)
	{
		m_pTracer->RemoveFromGraph(1);
	}
	m_pTracer = static_cast<SeInstanceParticleSystemNode*>(0);
	if (m_pFlash.Get() != 0)
	{
		m_pFlash->RemoveFromGraph(1);
	}
	m_pFlash = static_cast<SeInstanceParticleSystemNode*>(0);
	for (unsigned int i = 0; i < 4; ++i)
	{
		MachineGun_MoveToParent(m_impacts.m_systems[i], 0);
	}
}

MachineGunPSystem::~MachineGunPSystem()
{
	for (unsigned int i = 0; i < 4; ++i)
	{
		MachineGun_MoveToParent(m_systems[i], 0);
	}
}

WeaponObject_MachineGun::WeaponObject_MachineGun()
{
	m_pWeapon = 0;
	m_side = 0;
	m_liveTracers = 0;
	m_needsFirstUpdate = 0;
	m_sweptTime = -1.0;
}

WeaponObject_MachineGun::~WeaponObject_MachineGun()
{
}

void WeaponObject_MachineGun::Init(WeaponLaunchProperties* properties)
{
	CreateEffects(properties->m_pRacer);
	m_needsFirstUpdate = 1;
	m_sweptTime = -1.0;
	++SeTickRate::g_statGunShots;  // not in the original: self test
}

void WeaponObject_MachineGun::Destroy()
{
	DestroyEffects();
}
