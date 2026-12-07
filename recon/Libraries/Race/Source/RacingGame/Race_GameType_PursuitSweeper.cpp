#include "Libraries/Race/Source/RacingGame/Race_GameTypeTrackBase.h"
#include "Libraries/Race/Source/NetMessage_LaunchWeapon.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_PursuitVehicle.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/RaceNetMessageFactory.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"

#include "Libraries/Race/Source/Racer.h"

#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "WeaponLaunchProperties.h"

#include "Libraries/Race/Source/WeaponManager.h"
#include "WeaponObject.h"
#include "Libraries/Race/Source/World.h"
#include "RacePosition.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlowdownSeverity.h"
#include "Libraries/SumoNet/SumoNet/NetMessageManager.h"
#include <float.h>
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Event_Node.h"
#include "SeRender/Common/SeEntity.h"
#include "Track.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Race/Source/GameEffectAnimation.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_Pursuit.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

extern int sDamage_Impulse;                            // 0x00B896D0 Damage_Impulse

unsigned int g_WeaponOnAnimHash_4 = FnvHashString("assets/default/gamemodes/scenes/impulsesmall_entity.mb:se_entity_root_impulse_small|se_animator_impulse_small|se_anim_stream_impulse_small|weapon_on.anim");                                   // 0x00C5461C
unsigned int g_WeaponIdleAnimHash_4 = FnvHashString("assets/default/gamemodes/scenes/impulsesmall_entity.mb:se_entity_root_impulse_small|se_animator_impulse_small|se_anim_stream_impulse_small|weapon_idle.anim");                                 // 0x00C54620
unsigned int g_WeaponOffAnimHash_3 = FnvHashString("assets/default/gamemodes/scenes/impulsesmall_entity.mb:se_entity_root_impulse_small|se_animator_impulse_small|se_anim_stream_impulse_small|weapon_off.anim");                                  // 0x00C54624

namespace
{
	float kImpulseLookAhead = -1.0f;                                 // 0x00BA92D4  (writable data in the original)
	float kImpulseRemoteLookAhead = -1.0f;                           // 0x00BA92D8  (writable data in the original)
}

static int ImpulseHits;                                                     // 0x00C545D4

static float ImpulseSpeed = 50.0f;                                      // 0x00BA917C

void __stdcall Race_GameTypePursuit::SetSpeedImpulse(float speed)
{
	ImpulseSpeed = speed;
}

// static setters of the pursuit game type (ret 4: __stdcall)
void __stdcall Race_GameTypePursuit::SetHitsImpulse(unsigned int hits)
{
	ImpulseHits = static_cast<int>(hits);
}

// The impulse to fire next: of those not already fired, the one with the least time left (-1 when
// all have been fired).
int Race_GameTypePursuit::FindImpulseToFire()
{
	float least = FLT_MAX;
	int found = -1;
	for (int i = 0; i < 16; ++i)
	{
		const GameTypeRace_Trigger& impulse = m_impulses[i];
		if ((impulse.m_playState & 1) == 0 && impulse.m_timeLeft < least)
		{
			least = impulse.m_timeLeft;
			found = i;
		}
	}
	return found;
}

// Sends an impulse to the other machines: the position and the strength in 256ths.
void Race_GameTypePursuit::TriggerImpulseEX(SlSimdMath::SlVector4& position, float strength)
{
	WeaponLaunchProperties props;
	props.m_type = static_cast<WeaponType>(g_Race_GameTypePursuit_ImpulseWeaponType);
	props.m_pRacer = 0;
	props.m_position = position;
	RaceNetMessageFactory* const factory = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory;
	SumoNet::NetMessageManager* const sender = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageManager;
	if (factory == 0 || sender == 0)
	{
		return;
	}
	NetMessage_LaunchWeapon* const message = static_cast<NetMessage_LaunchWeapon*>(factory->CreateMessage(RaceNetMessageFactory::kMessage_LaunchWeapon));
	if (message == 0)
	{
		return;
	}
	props.m_flags = static_cast<unsigned int>(strength * 256.0f);
	message->SetParameters(&props);
	sender->SendMessage(message, 0);
}

void Race_GameTypePursuit::TriggerImpulseWave(float, unsigned int lane)
{
	using namespace SlSimdMath;
	if (Network_IsNetworkGame() && !Network_AmIHost())
	{
		return;
	}
	const float derez = GetderezDistance(RaceHandler::m_pRacePositions[0].m_racer);
	if (!(derez > 0.0f))
	{
		return;
	}
	SlVector4 position;
	position = m_vehicle.m_position;
	if (m_vehicle.m_dRCMode != 0)
	{
		NavRacingLineTracker* const tracker = &m_vehicle;
		if (tracker == 0)
		{
			return;
		}
		NavRacingLineLocation location;
		float remainder;
		tracker->GetPointDownRacingLine(kImpulseRemoteLookAhead, &location, &remainder, 0, 0);
		SlVector4 up;
		location.GetTrackSide(&up);
		float ratio = static_cast<float>(lane) * 0.2f - 0.5f;
		if (ratio < -0.5f)
		{
			ratio = -0.5f;
		}
		else if (ratio > 0.5f)
		{
			ratio = 0.5f;
		}
		const float width = location.GetTrackWidth();
		float across = width * ratio;
		if (across < -width)
		{
			across = -width;
		}
		else if (width < across)
		{
			across = width;
		}
		TriggerImpulseEX(position, -((across + across) / width));
	}
	else
	{
		NavRacingLineLocation location;
		float remainder;
		m_vehicle.GetPointDownRacingLine(kImpulseLookAhead, &location, &remainder, 0, 0);
		float ratio = static_cast<float>(lane) * 0.2f - 0.5f;
		if (ratio < -0.5f)
		{
			ratio = -0.5f;
		}
		else if (ratio > 0.5f)
		{
			ratio = 0.5f;
		}
		const float width = location.GetTrackWidth();
		float across = width * ratio;
		if (across < -width)
		{
			across = -width;
		}
		else if (width < across)
		{
			across = width;
		}
		location.m_across = 0.5f;
		SlVector4 surface;
		surface = location.LocalToWorldSurface()->m_position;
		SlVector4 up;
		location.GetTrackSide(&up);
		SlVector4 side;
		location.GetTrackUp(&side);
		const float drop = -across;
		(SlVec::Splat(drop) * SlVec(up) + SlVec(surface) + SlVec(side)).Store(surface);
		TriggerImpulseEX(surface, -((across + across) / width));
	}
}

// UpdateImpulses: each live impulse is shown and checked for weapon hits, then moves (at most the
// attack's speed for this frame) towards its point ahead on the racing line (back when the speed is
// negative): half way across, lifted by 0.45 of the track width times its strength. Moving, it
// faces its direction of travel, scaled to 0.7, and its tracker follows. It is updated, and its time
// runs down; when out of time (or at once once the vehicle is dying) it ends: the impact shown, it
// is put out of the way (1000 up), hidden, its explosion sounds and its trail stops.
void Race_GameTypePursuit::UpdateImpulses(float dt)
{
	using namespace SlSimdMath;
	const float speed = fabsf(ImpulseSpeed);
	for (int i = 0; i < 16; ++i)
	{
		GameTypeRace_Trigger& impulse = m_impulses[i];
		if ((impulse.m_playState & 1) == 0)
		{
			continue;
		}
		SeInstanceTransformNode* const node = static_cast<SeInstanceTransformNode*>(impulse.m_node.Get());
		if (node != 0)
		{
			node->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
			CheckAttackHitByWeapon(impulse.m_phantom.Get());
			float strength = impulse.m_strength.X();
			NavRacingLineLocation location;
			float ahead = -10.0f;
			if (ImpulseSpeed < 0.0f)
			{
				ahead = 10.0f;
			}
			float remainder;
			impulse.m_tracker.GetPointDownRacingLine(ahead, &location, &remainder, 0, 0);
			location.m_across = 0.5f;
			SlVector4 target;
			target = location.LocalToWorldSurface()->m_position;
			SlVector4 up;
			location.GetTrackSide(&up);
			SlVector4 side;
			location.GetTrackUp(&side);
			const float width = static_cast<float>(location.GetTrackWidth() * 0.45f);
			strength = width * strength;
			const float step = speed * dt;
			(SlVec::Splat(strength) * SlVec(up) + SlVec(target) + SlVec(side)).Store(target);
			SlMatrix4 current;
			SlMat(node->m_local).Store(current);
			const SlVec offset = SlVec(target) - SlVec(current.row[3]);
			const float distance = Sqrt(Dot3(offset, offset)).X();
			float move = distance;
			if (distance > step)
			{
				move = step;
			}
			if (move > 0.001f)
			{
				const SlVec direction = Normalise3(offset);
				const SlVec forward = ClearW(direction);
				SlVector4 position;
				(SlVec::Splat(move) * direction + SlVec(current.row[3])).Store(position);
				position.W() = 1.0f;
				const SlVec right = Cross3(SlVec(side), forward);
				const SlVec top = Normalise3(Cross3(forward, right));
				const float scale = 0.7f;
				static const __m128 kRow3 = { 0.0f, 0.0f, 0.0f, 1.0f };
				const SlMat scaling(SlVec(scale, 0.0f, 0.0f, 0.0f), SlVec(0.0f, scale, 0.0f, 0.0f), SlVec(0.0f, 0.0f, scale, 0.0f), SlVec(kRow3));
				SlMatrix4 transform;
				Multiply(scaling, SlMat(Normalise3(right), top, forward, SlVec(position))).Store(transform);
				impulse.SetObjectMatrix(transform);
				impulse.m_tracker.UpdatePosition(position, 0);
			}
		}
		impulse.m_animation.Update(dt);
		if (m_vehicle.m_deathState == 0)
		{
			if (0.0f < impulse.m_timeLeft)
			{
				impulse.m_timeLeft -= dt;
				continue;
			}
		}
		else
		{
			impulse.m_timeLeft = 0.0f;
		}
		impulse.m_playState &= ~1;
		SeInstanceTransformNode* const shown = static_cast<SeInstanceTransformNode*>(impulse.m_node.Get());
		SlSimdMath::SlMatrix4 transform;
		SlMat(shown->m_local).Store(transform);
		InstanceParticles(const_cast<char*>("SeDefinitionParticleSystem_PURSUIT_IMPACT_01"), transform, &g_Pursuit_ImpulseColour.X());
		static const __m128 kAway = { 0.0f, 1000.0f, 0.0f, 0.0f };
		SlVec(kAway).Store(impulse.m_matrix.row[3]);
		impulse.SetObjectMatrix(impulse.m_matrix);
		if (shown != 0)
		{
			shown->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
		if (impulse.m_pAudio != 0)
		{
			impulse.m_pAudio->PostEvent("Play_GenericExplode", 1);
		}
		impulse.m_particles.Stop();
	}
}

void Race_GameTypePursuit::TriggerImpulse(SlSimdMath::SlVector4& position, float strength)
{
	using namespace SlSimdMath;
	const int index = FindImpulseToFire();
	if (index < 0)
	{
		return;
	}
	if (m_impulses[index].m_node.Get() == 0)
	{
		return;
	}
	m_random.genrand_f32(-2.0f, 2.0f);
	m_impulses[index].m_node.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	m_impulses[index].m_node.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	m_impulses[index].m_timeLeft = 5.0f;
	SlSimdMath::SlMatrix4& matrix = m_impulses[index].m_matrix;
	StoreIdentity(matrix);
	m_impulses[index].m_matrix.row[3] = position;
	m_impulses[index].m_matrix.row[3].W() = 1.0f;
	position.W() = 1.0f;
	SlSimdMath::SlMatrix4 transform;
	transform.row[0] = matrix.row[0];
	transform.row[1] = matrix.row[1];
	transform.row[2] = matrix.row[2];
	transform.row[3] = position;
	m_impulses[index].SetObjectMatrix(transform);
	m_impulses[index].m_playState |= 1;
	m_impulses[index].m_strength.X() = strength;
	m_impulses[index].m_tracker.SetFixedRacingLine(m_vehicle.m_location.m_pLine, 0xFFFFFFFF, 0);
	m_impulses[index].m_tracker.UpdatePosition(position, 0);
	m_impulses[index].m_target = ImpulseHits;
	m_impulses[index].m_animation.StopAnimation();
	m_impulses[index].m_animation.PlayAnimation(0, 0);
	m_impulses[index].m_animation.PlayAnimation(1, 1);
	InstanceParticles(const_cast<char*>("SeDefinitionParticleSystem_PURSUIT_WEAPON_SPAWN_01"), m_impulses[index].m_matrix, &g_Pursuit_ImpulseColour.X());
	m_impulses[index].m_particles.Start(0.0f);
	if (m_impulses[index].m_pAudio != 0)
	{
		m_impulses[index].m_pAudio->PostEvent("Play_wRocket", 1);
		m_impulses[index].m_pAudio->PostEvent("Play_wRocket_Active", 1);
	}
}

// An impulse hit a racer: the impact shown and the impulse gone. A racer not immune just now loses
// health and is slowed (a shield takes the hit instead). The impulse is stopped either way.
void Race_GameTypePursuit::ImpulseCollisionRacer(int racer, int index)
{
	if (m_vehicle.m_deathState != 0)
	{
		return;
	}
	if ((m_impulses[index].m_playState & 1) != 0)
	{
		Racer* const car = (RaceHandler::m_ppCar != 0 && racer >= 0 && racer < RaceHandler::m_iNumCarsInRace) ? RaceHandler::m_ppCar[racer] : 0;
		SeInstanceTransformNode* const node = static_cast<SeInstanceTransformNode*>(m_impulses[index].m_node.Get());
		SlSimdMath::SlMatrix4 transform;
		SlSimdMath::SlMat(node->m_local).Store(transform);
		InstanceParticles(const_cast<char*>("SeDefinitionParticleSystem_PURSUIT_IMPACT_01"), transform, &g_Pursuit_ImpulseColour.X());
		const bool immune = m_racerRecords[racer].m_timer > 0.0f;
		m_impulses[index].m_playState &= ~1;
		if (node != 0)
		{
			node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
		if (!immune)
		{
			if ((car->m_statusController.m_activeStatusMask & 8) == 0)
			{
				m_racerRecords[racer].m_timer = 2.0f;
				m_racerHealth[racer] -= sDamage_Impulse;
				if (m_racerHealth[racer] < 0)
				{
					m_racerHealth[racer] = 0;
				}
				SlowdownSeverity severity;
				severity.m_value = m_racerHealth[racer] == 0 ? 2 : 1;
				WeaponObject::ApplyFullWeaponEffect(car, ::status_SpinOut, severity);
				SlowdownSeverity slowdown;
				slowdown.m_value = static_cast<unsigned int>(GetWeaponSlowdownLevel(RoundInfo::pursuitAttack_Impulse));
				ApplyRacerSlowdown(static_cast<unsigned int>(racer), slowdown);
				TriggerLocalHitEffect(car);
			}
			else
			{
				RaceHandler::m_pWorld->m_pWeaponManager->ShieldHitNonWeapon(car, transform.row[3]);
			}
		}
	}
	m_impulses[index].m_particles.Stop();
	if (m_impulses[index].m_pAudio != 0)
	{
		m_impulses[index].m_pAudio->PostEvent("Stop_wRocket", 1);
		m_impulses[index].m_pAudio->PostEvent("Stop_wRocket_Active", 1);
		m_impulses[index].m_pAudio->PostEvent("Play_GenericExplode", 1);
	}
	m_impulses[index].m_playState |= 1;
}

void Race_GameTypePursuit::InitImpulse()
{
	for (unsigned int i = 0; i < 16; ++i)
	{
		GameTypeRace_Trigger& impulse = m_impulses[i];
		static const unsigned int hash = SlStringIdHash<90>::Calc("assets/default/gamemodes/scenes/impulsesmall_entity.mb:se_entity_root_impulse_small.model", kFnvOffsetBasis);
		impulse.m_animation.Instance(hash, static_cast<SeGraphNode*>(RaceHandler::m_pTrack->m_pRoot.Get()));
		impulse.m_node = impulse.m_animation.m_pRoot.Get();
		impulse.m_animation.AddAnimation(g_WeaponOnAnimHash_4, 0);
		impulse.m_animation.AddAnimation(g_WeaponIdleAnimHash_4, 0);
		impulse.m_animation.AddAnimation(g_WeaponOffAnimHash_3, 0);
		impulse.m_animation.m_options = GameEffectAnimation::kOption_KeepAlive;
		if (impulse.m_node.Get() == 0)
		{
			continue;
		}
		SePtr<SeGraphNode> held(impulse.m_node.Get());
		SeInstanceEntityNode::SetColourMul(held, *reinterpret_cast<const SlColourfRGBA*>(&g_Pursuit_ImpulseColour), 1, 1);
		AddPhantomForType(m_impulses, i, "Derez_Impulse");
		SlSimdMath::SlMat::Identity().Store(impulse.m_matrix);
		SeInstanceTransformNode* const node = static_cast<SeInstanceTransformNode*>(impulse.m_node.Get());
		node->SignalDirty();
		SlSimdMath::SlMat::Identity().Store(node->m_local);
		node->m_bLocalChanged = 1;
		node->SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(node->m_initialMatrix, node->m_local);
		}
		impulse.m_node.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		impulse.m_poolDelay = 0;
		impulse.m_unknown373 = 1;
		impulse.m_tracker.m_lookAhead = 20;
		impulse.m_tracker.m_targetWaypoint = static_cast<unsigned int>(-10);
		impulse.m_tracker.m_navObjectInfo.Setup(::eNavObjectType_Racer, 1.5f, -5.0f, 300.0f, 0x441, 0.0f);
		impulse.m_particles.OnInstance(0, "SeDefinitionParticleSystem_PURSUIT_IMPULSE_TRAIL", 0, 1);
		impulse.m_particles.Reparent(impulse.m_node.Get());
		impulse.m_particles.Stop();
		if (impulse.m_pAudio.Get() == 0)
		{
			SeAudio_Wwise_Event_DefinitionNode* const definition = SeCreateNode<SeAudio_Wwise_Event_DefinitionNode>();
			definition->m_environmental = 1;
			definition->m_simultaneousPlay = 1;
			SePtr<SeInstanceNode> instance(definition->Instance(0, impulse.m_node.Get(), 1));
			impulse.m_pAudio = static_cast<SeAudio_Wwise_Event_InstanceNode*>(instance.Get());
			impulse.m_pAudio->OnUpdate();
		}
	}
}

// A weapon hit an impulse: a live impulse runs out at once (a thousandth of a second left) and
// its rocket sounds stop with an explosion.
void Race_GameTypePursuit::ImpulseCollisionWeapon(int, int impulse)
{
	if (static_cast<unsigned int>(impulse) >= 0x10 || impulse < 0)
	{
		return;
	}
	const SePtr<SeInstanceNode > node(m_impulses[impulse].m_node);
	if (node.Get() != 0 && m_impulses[impulse].m_visible != 0)
	{
		m_impulses[impulse].m_timeLeft = 0.001f;
	}
	SeAudio_Wwise_Event_InstanceNode* const audio = m_impulses[impulse].m_pAudio;
	if (audio != 0)
	{
		audio->PostEvent("Stop_wRocket", 1);
		m_impulses[impulse].m_pAudio->PostEvent("Stop_wRocket_Active", 1);
		m_impulses[impulse].m_pAudio->PostEvent("Play_GenericExplode", 1);
	}
}
