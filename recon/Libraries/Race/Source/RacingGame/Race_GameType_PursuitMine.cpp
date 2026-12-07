
#include "RacePosition.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_PursuitVehicle.h"
#include "Race_GameTypeTrackBase.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <math.h>
#include "Libraries/Race/Source/Racer.h"
#include "RaceHandler.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SePtrBase.h"
#include "WeaponLaunchProperties.h"

#include "Libraries/Race/Source/NetMessage_LaunchWeapon.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/GameEffectAnimation.h"

#include "Libraries/Race/Source/RaceNetMessageFactory.h"
#include "Libraries/SumoNet/SumoNet/NetMessageManager.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "Track.h"

#include "SeAudio_Wwise/Common/SeAudio_Wwise_Event_Node.h"
#include "SeRender/Common/SeEntity.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "WeaponObject.h"
#include "SlowdownSeverity.h"
#include "Libraries/Race/Source/World.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_Pursuit.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The hits a tank mine takes are a file static.
// The static's name is descriptive.
// TriggerMineWave (on the host): the tank (its vehicle, position) drops a mine on the track at the mine distance beyond it
// (tunable): spread by mine number along the track's up axis by the track half width times 0.9 times (0.5 - 0.2 n),
// lifted to the cross section point; it is fired from three cross section lengths beside the tank.

static unsigned int mineHits;                                             // 0x00C54630

extern int sDamage_Mine;                                            // 0x00B896C8
float g_Pursuit_MineFuse = 5.0f;                                            // 0x00BA939C (5)
unsigned int g_PursuitMine_Animation0 = FnvHashString("assets/default/gamemodes/scenes/arenabomb_entity.mb:se_entity_root_arenabomb|se_animator_arenabomb|se_anim_stream_arenabomb|weapon_on.anim");                                       // 0x00C54678
unsigned int g_PursuitMine_Animation1 = FnvHashString("assets/default/gamemodes/scenes/arenabomb_entity.mb:se_entity_root_arenabomb|se_animator_arenabomb|se_anim_stream_arenabomb|weapon_idle.anim");                                       // 0x00C5467C
unsigned int g_PursuitMine_Animation2 = FnvHashString("assets/default/gamemodes/scenes/arenabomb_entity.mb:se_entity_root_arenabomb|se_animator_arenabomb|se_anim_stream_arenabomb|weapon_off.anim");                                       // 0x00C54680
float g_Pursuit_MineDistance = -1.0f;                                        // 0x00BA94F4

namespace
{
	// a mine is a GameTypeRace_Trigger (m_mines): its play state's bit 0 is "live", its pool
	// delay the state, m_timeLeft the fuse, m_target the hits it takes, m_strength the fall step
	// and the drop matrix's translation the landing point
	const unsigned int kNumMines = 0x10;
	const unsigned int kMineFlag_Live = 1;
}

void Race_GameTypePursuit::SetMineHits(unsigned int hits)
{
	mineHits = hits;
}

void Race_GameTypePursuit::TriggerMineEX(SlSimdMath::SlVector4& from, SlSimdMath::SlVector4& to)
{
	using namespace SlSimdMath;
	WeaponLaunchProperties launch;
	const SlVec start(from);
	const SlVec along = SlVec(to) - start;
	const float distance = Sqrt(Dot3(along, along)).X();
	launch.m_type = static_cast<WeaponType>(g_Pursuit_MineWeaponType);
	launch.m_pRacer = 0;
	start.Store(launch.m_position);
	Normalise3(along).Store(launch.m_direction);
	launch.m_flags = static_cast<unsigned int>(distance * 256.0f);  // for a mine: the distance, 8.8 fixed point
	RaceNetMessageFactory* const factory = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory;
	SumoNet::NetMessageManager* const sender = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageManager;
	if (factory == 0 || sender == 0)
	{
		return;
	}
	NetMessage_LaunchWeapon* const message = static_cast<NetMessage_LaunchWeapon*>(factory->CreateMessage(RaceNetMessageFactory::kMessage_LaunchWeapon));
	if (message != 0)
	{
		message->SetParameters(&launch);
		sender->SendMessage(message, 0);
	}
}

void Race_GameTypePursuit::TriggerMineWave(float, unsigned int index)
{
	if (Network_IsNetworkGame() && !Network_AmIHost())
	{
		return;
	}
	NavRacingLineLocation location;
	SlSimdMath::SlVector4 point;
	const bool found = m_vehicle.GetTrackBeyondVehicle(g_Pursuit_MineDistance, location, point);
	SlSimdMath::SlVector4 from;
	from = m_vehicle.m_position;
	SlSimdMath::SlVector4 beside;
	location.GetTrackUp(&beside);
	beside = SlSimdMath::SlVector4(SlSimdMath::SlVec(beside) * 3.0f);
	if (!found)
	{
		return;
	}
	SlSimdMath::SlVector4 up;
	__declspec(align(16)) float direction[4];
	SlSimdMath::SlVector4 across;
	location.GetTrackSide(&up);
	location.GetTrackDir(reinterpret_cast<SlSimdMath::SlVector4*>(direction));
	location.GetTrackUp(&across);
	const float side = location.GetTrackWidth();
	const float offset = static_cast<float>(side * 0.9f) * (0.5f - index * 0.2f);
	(SlSimdMath::SlVec::Splat(offset) * SlSimdMath::SlVec(up) + SlSimdMath::SlVec(point)).Store(point);
	point.W() = 1.0f;
	SlSimdMath::SlVector4 target;
	(SlSimdMath::SlVec(across) + SlSimdMath::SlVec(point)).Store(target);
	(SlSimdMath::SlVec(beside) + SlSimdMath::SlVec(from)).Store(from);
	TriggerMineEX(target, from);
}

// GetOrientationAtTrackPos: a frame on the leader's racing line segment nearest the position: the reversed segment
// direction, the side (the reversed cross product of the segment's second node vector with it) and the up axis between
// them, intersected with the track there.
// The tank's mines: 16 of them, 0x560 bytes each: an animated trigger object (a GameEffectAnimation with its audio node,
// its model and the phantom), the drop matrix, the landing point and the fall step, the flags (bit 0 live), the fuse and
// the hits it takes. The racers' hit points (4 bytes each) and their mine immunity (0x1C bytes each) are kept as well; the
// game over is kept as well. TriggerMineEX launches a mine across the network as a weapon (type 0x30).
void Race_GameTypePursuit::GetOrientationAtTrackPos(SlSimdMath::SlVector4* position, SlSimdMath::SlMatrix4* out)
{
	using namespace SlSimdMath;
	const int leaderIndex = RaceHandler::m_pRacePositions[0].m_racer;
	const Racer* const leader = (RaceHandler::m_ppCar == 0 || leaderIndex < 0 || leaderIndex >= RaceHandler::m_iNumCarsInRace) ? 0 : RaceHandler::m_ppCar[leaderIndex];
	Siff::NavData::NavRacingLine* const line = leader->m_lineTracker.m_location.m_pLine;
	const Siff::NavData::NavRacingLineSeg* const segment = line->GetSegment(static_cast<unsigned int>(line->GetNearestSeg(*position)));
	SlVector4 down = Xor(SlVec(segment->m_pLink->m_direction), SignMask());
	const Siff::NavData::NavWaypointLink* const link = segment->m_pLink;
	SlVector4 side = Xor(Cross3(SlVec(link->m_pFrom->m_side), SlVec(link->m_direction)), SignMask());
	SlVector4 up = Normalise3(Cross3(SlVec(down), SlVec(side)));
	CopyMatrix(*out, GetTrackIntersect(*position, side, up, down).AsMatrix4());
}

// a racer drove into a live mine: unless the racer is still immune it loses hit points (none
// left: the knock-out effect) and is slowed, or a shielded racer's shield takes it; the mine
// explodes either way
void Race_GameTypePursuit::MineCollisionRacer(int racerIndex, int index)
{
	if (m_vehicle.m_deathState != 0)
	{
		return;
	}
	if ((m_mines[index].m_playState & kMineFlag_Live) != 0)
	{
		Racer* const racer = RaceHandler::GetCar(racerIndex);
		if (!(m_racerRecords[racerIndex].m_timer > 0.0f))
		{
			if ((racer->m_statusController.m_activeStatusMask & ::status_Shield) == 0)
			{
				m_racerHealth[racerIndex] -= sDamage_Mine;
				if (m_racerHealth[racerIndex] < 0)
				{
					m_racerHealth[racerIndex] = 0;
				}
				m_racerRecords[racerIndex].m_timer = 2.0f;
				SlowdownSeverity severity;
				if (m_racerHealth[racerIndex] == 0)
				{
					severity.m_value = SlowdownSeverity::kSeverity_Heavy;
					WeaponObject::ApplyFullWeaponEffect(racer, ::status_SpinOut, severity);
				}
				else
				{
					severity.m_value = SlowdownSeverity::kSeverity_Medium;
					WeaponObject::ApplyFullWeaponEffect(racer, ::status_HomingMissile, severity);
				}
				SlowdownSeverity slowdown;
				slowdown.m_value = GetWeaponSlowdownLevel(RoundInfo::pursuitAttack_Mine);
				ApplyRacerSlowdown(static_cast<unsigned int>(racerIndex), slowdown);
				racer->m_pursuitHit = 1;
			}
			else
			{
				RaceHandler::m_pWorld->m_pWeaponManager->ShieldHitNonWeapon(racer, m_mines[index].m_matrix.row[3]);
			}
		}
		InstanceParticles("SeDefinitionParticleSystem_PURSUIT_IMPACT_01", m_mines[index].m_matrix, &g_Pursuit_MineColour.X());
		SeNodeBase* const node = m_mines[index].m_node.Get();
		m_mines[index].m_playState &= ~kMineFlag_Live;
		if (node != 0)
		{
			node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
		SeAudio_Wwise_Event_InstanceNode* const audio = m_mines[index].m_pAudio.Get();
		if (audio != 0)
		{
			audio->PostEvent("Stop_wMine_active", 1);
			m_mines[index].m_pAudio->PostEvent("Play_GenericExplode", 1);
		}
		TriggerLocalHitEffect(racer);
	}
	// (the live bit is set again at the end, whether or not it went off)
	m_mines[index].m_playState |= kMineFlag_Live;
}

void Race_GameTypePursuit::UpdateMines(float dt)
{
	using namespace SlSimdMath;
	for (unsigned int i = 0; i < kNumMines; ++i)
	{
		GameTypeRace_Trigger& mine = m_mines[i];
		if ((mine.m_playState & kMineFlag_Live) == 0)
		{
			continue;
		}
		SeNodeBase* const node = mine.m_node.Get();
		if (node != 0)
		{
			// the trigger follows the model, falling onto its landing point
			node->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
			CheckAttackHitByWeapon(mine.m_phantom.Get());
			SlVector4 landing;
			landing = mine.m_matrix.row[3];
			SlMatrix4& world = static_cast<SeInstanceTransformNode*>(mine.m_node.Get())->m_local;
			SlVector4 position;
			position = world.row[3];
			const bool landed = IsBehindOrWithin(landing, position, mine.m_strength, 0.5f);
			SlMatrix4 m;
			m.row[0] = world.row[0];
			m.row[1] = world.row[1];
			m.row[2] = world.row[2];
			if (landed)
			{
				m.row[3] = landing;
			}
			else
			{
				(SlVec(mine.m_strength) + SlVec(world.row[3])).Store(m.row[3]);
			}
			m.row[3].W() = 1.0f;
			mine.SetObjectMatrix(m);
		}
		GameEffectAnimation* const animation = &mine.m_animation;
		animation->Update(dt);
		float& fuse = mine.m_timeLeft;
		if (m_vehicle.m_deathState == 0)
		{
			if (fuse > 0.0f)
			{
				fuse -= dt;
				continue;
			}
		}
		else
		{
			fuse = 0.0f;
		}
		mine.m_playState &= ~kMineFlag_Live;
		InstanceParticles("SeDefinitionParticleSystem_PURSUIT_IMPACT_01", mine.m_matrix, &g_Pursuit_MineColour.X());
		static const __m128 kAway = { 0.0f, 1000.0f, 0.0f, 0.0f };
		SlVec(kAway).Store(mine.m_matrix.row[3]);
		mine.SetObjectMatrix(mine.m_matrix);
		if (mine.m_node.Get() != 0)
		{
			SeAudio_Wwise_Event_InstanceNode* const audio = mine.m_pAudio.Get();
			if (audio != 0)
			{
				audio->PostEvent("Stop_wMine_active", 1);
				mine.m_pAudio->PostEvent("Play_GenericExplode", 1);
			}
			mine.m_node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
	}
}

// a mine dropped: the first free one is set on the track at the point (lifted by the track's
// up), shown, given a fuse of 5 +- 2 seconds and the tank's hit count, and starts falling from
// where it was fired (a tenth of the way each step), with its spawn effect and sounds
void Race_GameTypePursuit::TriggerMine(unsigned int, SlSimdMath::SlMatrix4& matrix, SlSimdMath::SlVector4& from)
{
	using namespace SlSimdMath;
	for (unsigned int i = 0; i < kNumMines; ++i)
	{
		GameTypeRace_Trigger& mine = m_mines[i];
		if ((mine.m_playState & kMineFlag_Live) != 0)
		{
			continue;
		}
		if (mine.m_node.Get() == 0)
		{
			return;
		}
		SlVector4& place = matrix.row[3];
		SlVector4 position = place;
		SlMatrix4 frame;
		GetOrientationAtTrackPos(&position, &frame);
		CopyMatrix(matrix, frame);
		(SlVec(matrix.row[1]) + SlVec(matrix.row[3])).Store(matrix.row[3]);
		const float fuse = m_random.genrand_f32(-2.0f, 2.0f);
		mine.m_node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
		mine.m_node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
		mine.m_timeLeft = g_Pursuit_MineFuse + fuse;
		SlMatrix4& drop = mine.m_matrix;
		CopyMatrix(drop, matrix);
		drop.row[3].W() = 1.0f;
		SlMatrix4 start;
		start.row[0] = drop.row[0];
		start.row[1] = drop.row[1];
		start.row[2] = drop.row[2];
		start.row[3] = from;
		mine.SetObjectMatrix(start);
		mine.m_playState |= kMineFlag_Live;
		((SlVec(place) - SlVec(from)) * 0.1f).Store(mine.m_strength);
		mine.m_target = mineHits;
		GameEffectAnimation* const animation = &mine.m_animation;
		animation->StopAnimation();
		animation->PlayAnimation(0, false);
		animation->PlayAnimation(1, true);
		InstanceParticles("SeDefinitionParticleSystem_PURSUIT_WEAPON_SPAWN_01", mine.m_matrix, &g_Pursuit_MineColour.X());
		SeAudio_Wwise_Event_InstanceNode* const audio = mine.m_pAudio.Get();
		if (audio != 0)
		{
			audio->PostEvent("Play_wMines", 1);
			mine.m_pAudio->PostEvent("Play_wMine_active", 1);
		}
		return;
	}
}

// the mines made: each instances the arena bomb model under the track, with its three
// animations, a "Derez_Mine" trigger phantom, an identity drop matrix and hidden; a sound
// event node is made under the model once
void Race_GameTypePursuit::InitMines()
{
	for (unsigned int i = 0; i < kNumMines; ++i)
	{
		GameTypeRace_Trigger& mine = m_mines[i];
		GameEffectAnimation* const animation = &mine.m_animation;
		static const unsigned int hash = FnvHashString("assets/default/gamemodes/scenes/arenabomb_entity.mb:se_entity_root_arenabomb.model");
		animation->Instance(hash, static_cast<SeGraphNode*>(RaceHandler::m_pTrack->m_pRoot.Get()));
		mine.m_node = mine.m_animation.m_pRoot.Get();
		animation->AddAnimation(g_PursuitMine_Animation0, 0);
		animation->AddAnimation(g_PursuitMine_Animation1, 0);
		animation->AddAnimation(g_PursuitMine_Animation2, 0);
		mine.m_animation.m_options = GameEffectAnimation::kOption_KeepAlive;
		SeNodeBase* const model = mine.m_node.Get();
		if (model == 0)
		{
			continue;
		}
		SePtr<SeGraphNode> held(static_cast<SeGraphNode*>(model));
		SeInstanceEntityNode::SetColourMul(held, *reinterpret_cast<const SlColourfRGBA*>(&g_Pursuit_MineColour), 1, 1);
		AddPhantomForType(m_mines, i, "Derez_Mine");
		SlSimdMath::SlMatrix4& drop = mine.m_matrix;
		SlSimdMath::StoreIdentity(drop);
		SeInstanceTransformNode* const node = static_cast<SeInstanceTransformNode*>(mine.m_node.Get());
		node->SignalDirty();
		node->m_bLocalChanged = 1;
		SlSimdMath::SlMatrix4& local = node->m_local;
		SlSimdMath::StoreIdentity(local);
		mine.m_node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		mine.m_poolDelay = 0;
		mine.m_unknown373 = 1;
		if (mine.m_pAudio.Get() == 0)
		{
			SeAudio_Wwise_Event_DefinitionNode* const definition = SeCreateNode<SeAudio_Wwise_Event_DefinitionNode>();
			definition->m_environmental = 1;
			definition->m_simultaneousPlay = 1;
			{
				const SePtr<SeInstanceNode> made(definition->Instance(0, mine.m_node.Get(), 1));
				const SePtr<SeAudio_Wwise_Event_InstanceNode> instance(made);
				mine.m_pAudio = instance;
			}
			mine.m_pAudio->OnUpdate();
		}
	}
}

void Race_GameTypePursuit::MineCollisionWeapon(int racerIndex, int mine)
{
	if (static_cast<unsigned int>(mine) >= 0x10 || mine < 0)
	{
		return;
	}
	int& hits = m_mines[mine].m_target;  // for a mine: the hits it takes
	if (hits > 0)
	{
		--hits;
	}
	if (hits > 0)
	{
		return;
	}
	if (RaceHandler::m_ppCar != 0 && racerIndex >= 0 && racerIndex < RaceHandler::m_iNumCarsInRace)
	{
		Racer* const racer = RaceHandler::m_ppCar[racerIndex];
		if (racer != 0)
		{
			racer->HandleScoringMessage(HASH_Score_PursuitBreakthrough, 0, 1);
		}
	}
	const SePtr<SeNodeBase > node(m_mines[mine].m_node.Get());
	if (node.Get() != 0 && m_mines[mine].m_visible != 0)
	{
		m_mines[mine].m_timeLeft = 0.001f;
	}
}

// whether a point is behind a plane (its origin and normal) or near its origin
bool Race_GameTypePursuit::IsBehindOrWithin(const SlSimdMath::SlVector4& point, const SlSimdMath::SlVector4& origin, const SlSimdMath::SlVector4& normal,
	float radius)
{
	using namespace SlSimdMath;
	const SlVec offset = SlVec(point) - SlVec(origin);
	const bool within = Sqrt(Dot3(offset, offset)).X() <= radius;   // a NaN distance is not within
	return Dot3(SlVec(normal), offset).X() < 0.0f ? true : within;
}
