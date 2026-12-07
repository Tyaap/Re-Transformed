#include "GameEffectParticleSystem.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "GameEffectsManager.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/CarRaceStats.h"

#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Track.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/TrackManager.h"
#include "Traffic.h"

#include "Libraries/Race/Source/World.h"
#include "RacePosition.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "TrackHashes.h"
#include "SeUtils/Common/SeSpline.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/GameManager.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Event_Node.h"
#include "GameAudioManager.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "Libraries/Navigation/Game/Source/NavObjectInfo.h"
#include "SeRender/Common/SeEntity.h"
#include "SeCore/Common/SeManagerBase.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"

#include "Libraries/Race/Source/SuMTRand.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "Libraries/Race/Source/RacingGame/CameoObject.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_RingRace.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlAeroplane.h"
#include "Libraries/Race/Source/RacingGame/GenHashTable_GameEffectHashes.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SeInstanceParticleSystemNode;

namespace
{
	const int kFadeTime = 100;

	const unsigned int kTrafficCollisionGroup = 0x1686FE19;

	// the models' scale in the Classic B set, and their turns about y
	const float kClassicScale = 0.5f;
	const float kClassicBusTurn = -1.5707964f;
	const float kOutRunTurn = 3.1415927f;
}

void Traffic::PlayEngineAudio(unsigned int play)
{
	SeAudio_Wwise_Event_InstanceNode* const engine = m_pEngine;
	if (engine == 0)
	{
		return;
	}
	if (play == 0)
	{
		engine->FadeEvent(kFadeTime);
	}
	else if (m_enginePlaying == 0)
	{
		const char* event = 0;
		switch (m_kind)
		{
		case kKind_Plain:
		case kKind_Weaver:
			event = "Play_Engines";
			break;
		case kKind_Blocker:
			event = "Play_WeaverSiren";
			break;
		case kKind_JSRBus:
			event = "Play_3D_JSR_traffic_bus";
			break;
		case kKind_JSRSuv:
			event = "Play_3D_JSR_traffic_suv";
			break;
		case kKind_JSRCar:
			event = "Play_3D_JSR_traffic_car";
			break;
		case kKind_Bus:
			event = "Play_3D_traffic_bus";
			break;
		case kKind_Car:
			event = "Play_3D_traffic_car";
			break;
		case kKind_Suv:
			event = "Play_3D_traffic_suv";
			break;
		case kKind_Taxi:
			event = "Play_3D_traffic_taxi";
			break;
		default:
			break;
		}
		if (event != 0)
		{
			engine->PostEvent(event, 1);
		}
	}
	m_enginePlaying = play;
}

float Traffic::GetTrackDistEX(float distance)
{
	const float lap = Siff::NavData::Navigation::s_pNavigation->m_trackLength;
	float fromStart = distance - RaceHandler::m_pTrack->GetStartlineTrackDist(0, 0);
	if (lap > 0.0f)
	{
		while (fromStart < 0.0f)
		{
			fromStart = fromStart + lap;
		}
	}
	return fromStart;
}

// Blowing up: the node is marked exploded (0x20) and the timer starts (1 s, 1.5 s with the big
// explosion effect 0x7F68A24C instead of the coloured one); the link to the paired vehicle is
// broken; with the small explosion (0xD53E17AB) the particles are tinted by the kind (yellow for
// 1, cyan for 2, green otherwise).
void Traffic::Explode(unsigned int withEffect)
{
	TriggerPhantomInstanceNode* const node = m_node.Get();
	m_explodeTimer = 1.0f;
	node->ModifyNodeBaseFlags(SeNodeBaseFlag_DisableThisUpdate, 0);
	if (m_pSpline != 0)
	{
		m_explodeTimer = 1.5f;
		GameEffect* const effect = RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(static_cast<GenHashTable_GameEffectHashes>(GameEffectHash_Traffic_collision_effect_PS));
		if (effect != 0)
		{
			effect->Reparent(m_node.Get());
			effect->Restart();
		}
		withEffect = 0;
	}
	if (m_pLinked != 0)
	{
		m_pLinked->m_pLinked = 0;
	}
	m_pLinked = 0;
	if (withEffect == 0)
	{
		return;
	}
	GameEffectParticleSystem* const particles = static_cast<GameEffectParticleSystem*>(RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(static_cast<GenHashTable_GameEffectHashes>(GameEffectHash_OVERTAKE_IMPACT_01)));
	if (particles == 0)
	{
		return;
	}
	particles->Reparent(m_node.Get());
	particles->Restart();
	const int kind = m_kind;
	SeInstanceParticleSystemNode* const system = particles->GetSystem()->Get();
	switch (kind)
	{
	case kKind_Weaver:
		particles->SetColourModifier(system, 1.0f, 1.0f, 0.0f, 1.0f, -1);
		break;
	case kKind_Blocker:
		particles->SetColourModifier(system, 0.0f, 1.0f, 1.0f, 1.0f, -1);
		break;
	default:
		particles->SetColourModifier(system, 0.0f, 1.0f, 0.0f, 1.0f, -1);
		break;
	}
}

// A traffic car starts empty: no nodes, no spline, standing at the origin, its nav object set up
// for the racing line.

Traffic::Traffic()
{
	m_sway = 0.0f;
	m_rate = 0.0f;
	m_active = 0;
	m_hornDelay = 0.0f;
	m_pLinked = 0;
	m_pEngine = 0;
	m_enginePlaying = 0;
	m_pSpline = 0;
	m_lap = 0;
	m_passedMask = 0;
	m_flaggedMask = 0;
	m_wave = 0;
	m_link = 0;
	m_extra = 0;
	m_justSpawned = 0;
	SlSimdMath::SlMat::Identity().Store(m_frame);
	m_explodeTimer = 0.0f;
	m_tracker.m_navObjectInfo.Setup(::eNavObjectType_Racer, 3.0f, 10.0f, 200.0f, 0x441, 50.0f);
}

// The nodes leave the graph and are let go, the ray leaves its collision world.
Traffic::~Traffic()
{
	if (m_node != 0)
	{
		m_node->RemoveFromGraph(1);
	}
	m_node = static_cast<TriggerPhantomInstanceNode*>(0);
	if (m_model != 0)
	{
		m_model->RemoveFromGraph(1);
	}
	m_model = static_cast<SeInstanceNode*>(0);
	if (m_ray.m_pWorld != 0)
	{
		m_ray.m_pWorld->Remove(&m_ray);
	}
	m_pEngine = 0;
}

void Traffic::SpawnSpline(int model, float height, float speed, float along, SeInstanceSplineNode* spline, int outRun)
{
	using namespace SlSimdMath;
	m_speed = speed;
	m_height = height;
	m_scale = along;
	m_kind = model;
	m_scaleShown = along;
	m_pSpline = spline;
	const SlVector4 position = spline->GetSplinePos(along, 0);
	const SlMat identity = SlMat::Identity();
	identity.Store(m_frame);
	m_frame.row[3] = position;
	TriggerPhantomInstanceNode* const node = m_node.Get();
	SlSimdMath::CopyMatrix(node->m_local, m_frame);
	node->m_bLocalChanged = 1;
	node->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		SlSimdMath::CopyMatrix(m_node.Get()->m_initialMatrix, m_node.Get()->m_local);
	}
	m_node.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);

	const char* classicNames[6] = {
		"assets/default/levels/classic_b/scenes/bus_entity.mb:se_entity_root_bus.model",
		"assets/default/levels/classic_b/scenes/delvan_entity.mb:se_entity_root_delvan.model",
		"assets/default/levels/classic_b/scenes/jeep_entity.mb:se_entity_root_jeep.model",
		"assets/default/levels/classic_b/scenes/bus_entity.mb:se_entity_root_bus_lod2.model",
		"assets/default/levels/classic_b/scenes/delvan_entity.mb:se_entity_root_delvan_lod2.model",
		"assets/default/levels/classic_b/scenes/jeep_entity.mb:se_entity_root_jeep_lod2.model",
	};
	const char* outRunNames[7] = {
		"assets/default/cameos/outruntraffic/scenes/bus.mb:se_entity_bus.model",
		"assets/default/cameos/outruntraffic/scenes/sedanblue.mb:se_entity_sedanblue.model",
		"assets/default/cameos/outruntraffic/scenes/sedansilver.mb:se_entity_sedansilver_lod0.model",
		"assets/default/cameos/outruntraffic/scenes/sedanwhite.mb:se_entity_sedanwhite.model",
		"assets/default/cameos/outruntraffic/scenes/suvblack.mb:se_entity_suvblack.model",
		"assets/default/cameos/outruntraffic/scenes/suvred.mb:se_entity_suvred.model",
		"assets/default/cameos/outruntraffic/scenes/taxi.mb:se_entity_taxi.model",
	};
	const char* outRunLodNames[7] = {
		"assets/default/cameos/outruntraffic/scenes/bus.mb:se_entity_bus_lod1.model",
		"assets/default/cameos/outruntraffic/scenes/sedanblue.mb:se_entity_sedanblue_lod1.model",
		"assets/default/cameos/outruntraffic/scenes/sedansilver.mb:se_entity_sedansilver_lod1.model",
		"assets/default/cameos/outruntraffic/scenes/sedanwhite.mb:se_entity_sedanwhite_lod1.model",
		"assets/default/cameos/outruntraffic/scenes/suvblack.mb:se_entity_suvblack_lod1.model",
		"assets/default/cameos/outruntraffic/scenes/suvred.mb:se_entity_suvred_lod1.model",
		"assets/default/cameos/outruntraffic/scenes/taxi.mb:se_entity_taxi_lod1.model",
	};
	// the kinds: the Classic B set's three, then the OutRun set's seven
	const int kinds[10] = { kKind_JSRBus, kKind_JSRSuv, kKind_JSRCar, kKind_Bus, kKind_Car, kKind_Car, kKind_Car, kKind_Suv, kKind_Suv, kKind_Taxi };

	SeDefinitionNode* definition;
	if (outRun == 0)
	{
		m_kind = kinds[model];
		definition = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(classicNames[model]).Get();
		if (definition == 0)
		{
			definition = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(classicNames[model + 3]).Get();
		}
	}
	else
	{
		m_kind = kinds[model + 3];
		definition = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(outRunNames[model]).Get();
		if (definition == 0)
		{
			definition = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(outRunLodNames[model]).Get();
		}
	}
	if (definition != 0)
	{
		m_model = SePtr<SeInstanceNode >(static_cast<SeInstanceNode*>(definition->Instance(0, m_node.Get(), 1).Get()));
		if (m_model.Get() != 0)
		{
			SlMatrix4 transform;
			identity.Store(transform);
			if (outRun == 0)
			{
				SlVec(kClassicScale, 0.0f, 0.0f, 0.0f).Store(transform.row[0]);
				SlVec(0.0f, kClassicScale, 0.0f, 0.0f).Store(transform.row[1]);
				SlVec(0.0f, 0.0f, kClassicScale, 0.0f).Store(transform.row[2]);
				if (model == 0)
				{
					SlMatrix_RotateLocalY(kClassicBusTurn, transform);
				}
			}
			else
			{
				SlMatrix_RotateLocalY(kOutRunTurn, transform);
			}
			SlSimdMath::CopyMatrix(static_cast<SeInstanceTransformNode*>(m_model.Get())->m_local, transform);
			static_cast<SeInstanceTransformNode*>(m_model.Get())->m_bLocalChanged = 1;
			static_cast<SeInstanceTransformNode*>(m_model.Get())->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				SlSimdMath::CopyMatrix(static_cast<SeInstanceTransformNode*>(m_model.Get())->m_initialMatrix, static_cast<SeInstanceTransformNode*>(m_model.Get())->m_local);
			}
			StartAnim(SePtr<SeInstanceEntityNode >(static_cast<SeInstanceEntityNode*>(m_model.Get())));
		}
	}
	m_active = 1;
	m_enginePlaying = 0;
}

// 0x0073C740 (thiscall): switching a vehicle on or off (off breaks its link and stops the engine);
// the node is shown accordingly
void Traffic::SetActive(unsigned int active)
{
	Traffic* const traffic = this;
	traffic->m_active = active;
	if (active == 0)
	{
		if (traffic->m_pLinked != 0)
		{
			traffic->m_pLinked->m_pLinked = 0;
		}
		traffic->m_pLinked = 0;
		traffic->PlayEngineAudio(0);
	}
	TriggerPhantomInstanceNode* const node = traffic->m_node.Get();
	if (active == 0)
	{
		node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
	else
	{
		node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
}

// UpdatePhantom: while exploding the car spins about its up axis (a full turn over the timer) and
// the timer runs down 1.5 a second, the model node blinking six times a second (flag 2);
// when it runs out the car leaves the road and is shown unexploded. Otherwise a racer touching the
// phantom blows it up: a racer hitting it (event 0xDDB7903D with the kind), or one running into it
// (event 0x041469DD; it counts as passed and no longer flags the linked pair, which unlinks once no
// racer is flagged). The phantom then takes the car's frame and the engine sound follows.
void Traffic::UpdatePhantom(float dt)
{
	using namespace SlSimdMath;
	if (m_node != 0)
	{
		if (m_explodeTimer > 0.0f)
		{
			SlMatrix4 spin;
			SlMat::Identity().Store(spin);
			const float turned = 1.0f - m_explodeTimer;
			SlMatrix_RotateLocalY(static_cast<float>(turned * static_cast<double>(kTwoPi)), spin);
			MultiplyStored(spin, m_frame).Store(m_frame);
			const float timer = m_explodeTimer - dt * 1.5f;
			m_explodeTimer = timer;
			if (timer <= 0.0f)
			{
				TriggerPhantomInstanceNode* const node = m_node.Get();
				node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_DisableThisUpdate);
				SetActive(0);
			}
			else
			{
				SeInstanceNode* const model = m_model.Get();
				if (model != 0)
				{
					if ((static_cast<unsigned int>(timer * 6.0f) & 1) != 0)
					{
						model->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
					}
					else
					{
						model->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
					}
				}
			}
		}
		else if (m_node->m_racerHitMask != 0)
		{
			const int hitter = m_node->GetFirstRacerIndexInHitMask();
			if (hitter != -1)
			{
				RaceHandler::RaceEventInterface(hitter, static_cast<int>(0xDDB7903D), m_kind, 0);
				Explode(1);
			}
			else
			{
				const int racer = TriggerPhantomInstanceNode_GetFirstRacerIndexInMask(m_node.Get());
				RaceHandler::RaceEventInterface(racer, 0x041469DD, 0, 0);
				const unsigned int bit = 1u << racer;
				m_passedMask |= bit;
				Explode(1);
				if (m_pLinked != 0)
				{
					m_flaggedMask &= ~bit;
					if (m_flaggedMask == 0)
					{
						m_pLinked->m_pLinked = 0;
						m_pLinked = 0;
					}
				}
			}
		}
		TriggerPhantomInstanceNode* const node = m_node.Get();
		SlSimdMath::CopyMatrix(node->m_local, m_frame);
		node->m_bLocalChanged = 1;
		node->SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(m_node.Get()->m_initialMatrix, m_node.Get()->m_local);
		}
	}
	m_pEngine->UpdatePosition(1);
}

void Traffic::Init(unsigned int definitionHash, unsigned int visible)
{
	const SePtr<SeDefinitionNode> definition(TriggerPhantomManager::ms_pSE_RTTI_SINGLETON->FindDefinition(definitionHash).Get());
	SePtr<TriggerPhantomInstanceNode>& node = m_node;
	if (definition.Get() != 0)
	{
		node = SePtr<TriggerPhantomInstanceNode>(static_cast<TriggerPhantomInstanceNode*>(definition->Instance(0, 0, 0).Get()));
		if (node.Get() != 0)
		{
			const SePtr<SeGraphNode> child(node.Get());
			static_cast<SeGraphNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get())->AddChildTail(child);
			TriggerPhantomInstanceNode* const self = node.Get();
			if (visible == 0)
			{
				self->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
			}
			self->m_editFlags = self->m_nodeFlags;
			self->m_flags |= 8;
			self->m_messageHashes[0] = kTrafficCollisionGroup;
		}
	}
	SlCollisionWorld* const world = &SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world;
	world->Add(&m_ray);
	SeAudio_Wwise_Event_InstanceNode*& sound = m_pEngine;
	if (sound == 0)
	{
		SeAudio_Wwise_Event_DefinitionNode* const event = SeCreateNode<SeAudio_Wwise_Event_DefinitionNode>();
		event->m_environmental = 1;
		event->m_simultaneousPlay = 1;
		sound = static_cast<SeAudio_Wwise_Event_InstanceNode*>(
			static_cast<SeDefinitionNode*>(event)->Instance(0, node.Get(), 1).Get());
		static_cast<SeNodeBase*>(sound)->OnUpdate();
		if (RaceHandler::m_pWorld != 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddSoundToDoppler(SePtr<SeInstanceTransformNode>(sound));
		}
	}
}

void Traffic::UpdateSpline(float dt, unsigned int snapToGround)
{
	TriggerPhantomInstanceNode* const node = m_node.Get();
	if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
	{
		if (m_justSpawned != 0)
		{
			node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_DisableThisUpdate);
		}
		m_justSpawned = 0;
	}
	else
	{
		if (m_active == 0)
		{
			node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
		else
		{
			node->ModifyNodeBaseFlags(SeNodeBaseFlag_DisableThisUpdate, 0);
		}
		m_justSpawned = 1;
	}
	const float length = m_pSpline->GetSplineFrame(m_scaleShown, m_frame, 0);
	const float height = m_height;
	const SlSimdMath::SlVec position = height * SlSimdMath::SlVec(m_frame.row[0]) + SlSimdMath::SlVec(m_frame.row[3]);
	SlSimdMath::SlVec result = position;
	if (snapToGround != 0 && m_active != 0)
	{
		const SlSimdMath::SlVec up = SlSimdMath::SlVec(m_frame.row[1]);
		SlSimdMath::SlVector4 from;
		SlSimdMath::SlVector4 along;
		(up + position).Store(from);
		(3.0f * -up).Store(along);
		if (m_ray.RayCast(from, along, CollisionTypes_World, 0, 0, 0.0f, 0xFFFFFFFF) != 0)
		{
			result = SlSimdMath::SlVec(m_ray.m_pResults->m_point);
		}
	}
	result.Store(m_frame.row[3]);
	if (m_active != 0)
	{
		UpdatePhantom(dt);
	}
	m_scaleShown = (1.0f / length) * m_speed * dt * 0.05f + m_scaleShown;
	if (m_scaleShown > 1.0f)
	{
		if (m_active == 0)
		{
			TriggerPhantomInstanceNode* const traffic = m_node.Get();
			m_active = 1;
			traffic->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
			m_node->m_racerHitMask = 0;
			m_explodeTimer = 0.0f;
			TriggerPhantomInstanceNode* const out = m_node.Get();
			SlSimdMath::SlMat(m_frame).Store(out->m_local);
			out->m_bLocalChanged = 1;
			out->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				SlSimdMath::SlMat(out->m_local).Store(out->m_initialMatrix);
			}
		}
		m_scaleShown -= 1.0f;
	}
}

void Traffic::ResetVisibility()
{
	Traffic* const traffic = this;
	traffic->m_scaleShown = traffic->m_scale;
	float threshold = 0.064f;
	if (RaceHandler::m_pWorld != 0 && RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_nameHash == HASH_outrun)
	{
		threshold = 0.12f;
	}
	if (threshold < traffic->m_scale)
	{
		traffic->SetActive(1);
		traffic->PlayEngineAudio(0);
		return;
	}
	traffic->m_explodeTimer = 0.0f;
	traffic->SetActive(0);
}

// A vehicle that drives the racing lines (the overtake game mode's traffic): its old model goes,
// the civilian car, taxi or police car is made in its place (a quarter unit up), and it starts at
// the lead racer (or at the vehicle it follows) on a random safe racing line of kind 0x10, away
// from kinds 0xA8 (then only 0x80, then any line), the given distance down the line in its middle.
// Its lap is the leader's, one more when it starts behind the leader; the taxi sways from the
// given phase; it is active, shown, quiet and waits 5 to 15 seconds.
void Traffic::Spawn(int model, float height, float speed, float ahead, Traffic* follow, float rate, int wave)
{
	using namespace SlSimdMath;
	Racer* const leader = RaceHandler::GetCar(RaceHandler::m_pRacePositions[0].m_racer);
	if (RaceHandler::m_pTrack == 0 || leader == 0)
	{
		return;
	}
	if (m_model != 0)
	{
		m_model->RemoveFromGraph(1);
		m_model = static_cast<SeInstanceNode*>(0);
	}
	const char* names[3] = {
		"assets/default/gamemodes/scenes/overtake_civilian_entity.mb:se_entity_car_civilian.model",
		"assets/default/gamemodes/scenes/overtake_taxi_entity.mb:se_entity_car_taxi.model",
		"assets/default/gamemodes/scenes/overtake_police_entity.mb:se_entity_car_police.model",
	};
	SeDefinitionNode* const definition = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(names[model]).Get();
	if (definition != 0)
	{
		m_model = SePtr<SeInstanceNode >(static_cast<SeInstanceNode*>(definition->Instance(0, m_node.Get(), 1).Get()));
		if (m_model.Get() != 0)
		{
			SlMatrix4 transform;
			SlMat::Identity().Store(transform);
			SlVec(0.0f, 0.25f, 0.0f, 1.0f).Store(transform.row[3]);
			SlSimdMath::CopyMatrix(static_cast<SeInstanceTransformNode*>(m_model.Get())->m_local, transform);
			static_cast<SeInstanceTransformNode*>(m_model.Get())->m_bLocalChanged = 1;
			static_cast<SeInstanceTransformNode*>(m_model.Get())->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				SlSimdMath::CopyMatrix(static_cast<SeInstanceTransformNode*>(m_model.Get())->m_initialMatrix, static_cast<SeInstanceTransformNode*>(m_model.Get())->m_local);
			}
		}
	}
	m_height = height;
	m_speed = speed;
	m_kind = model;
	m_rate = rate;
	m_wave = wave;
	m_pSpline = 0;
	m_tracker.m_lineMask = Siff::NavData::NavRacingLine::eLineFlag_Car;
	SlMat::Identity().Store(m_frame);
	SlVector4 start;
	if (follow == 0)
	{
		start = leader->GetPhysPosition();
	}
	else
	{
		start = follow->m_frame.row[3];
	}
	m_pLinked = 0;
	m_link = 0;
	FindRacingLineParams params;
	params.m_position = start;
	params.m_lineExcludeMask = Siff::NavData::NavRacingLine::eLineFlag_Plane | Siff::NavData::NavRacingLine::eLineFlag_Boat | Siff::NavData::NavRacingLine::eLineFlag_Disabled;
	params.m_lineExcludeMaskPicked = Siff::NavData::NavRacingLine::eLineFlag_Plane | Siff::NavData::NavRacingLine::eLineFlag_Boat | Siff::NavData::NavRacingLine::eLineFlag_Disabled;
	m_flaggedMask = (1 << RaceHandler::m_iNumActiveRacers) - 1;
	params.m_lineMask = Siff::NavData::NavRacingLine::eLineFlag_Car;
	params.m_lineMaskPicked = Siff::NavData::NavRacingLine::eLineFlag_Car;
	if (m_tracker.PickRandomSafeRacingLine(params) == 0)
	{
		params.m_lineExcludeMask = Siff::NavData::NavRacingLine::eLineFlag_Disabled;
		params.m_lineExcludeMaskPicked = Siff::NavData::NavRacingLine::eLineFlag_Disabled;
		if (m_tracker.PickRandomSafeRacingLine(params) == 0)
		{
			params.m_lineMask = 0xFFFFFFFF;
			params.m_lineMaskPicked = 0xFFFFFFFF;
			m_tracker.PickRandomSafeRacingLine(params);
		}
	}
	m_tracker.UpdatePosition(start, 0);
	NavRacingLineLocation location;
	float distance;
	start = m_tracker.GetPointDownRacingLine(ahead, &location, &distance, 0, 0);
	SetW(SlVec(location.GetPointOnCrossSection(0.5f, 0)), SlVec(1.0f, 1.0f, 1.0f, 1.0f)).Store(start);
	m_tracker.UpdatePosition(start, 0);
	m_frame.row[3] = start;
	m_lap = leader->m_pRacerStats->m_beforeStartLine != 0 ? leader->m_pRacerStats->m_currentLap - 1 : leader->m_pRacerStats->m_currentLap;
	const double leaderDistance = GetTrackDistEX(leader->m_lineTracker.GetTrackDist());
	if (GetTrackDistEX(m_tracker.GetTrackDist()) < leaderDistance)
	{
		++m_lap;
	}
	m_sway = 0.0f;
	if (model == 1)
	{
		m_sway = static_cast<float>(height * static_cast<double>(kPi) + static_cast<double>(kHalfPi));
	}
	m_explodeTimer = 0.0f;
	m_passedMask = 0;
	m_justSpawned = 1;
	const float random = RandGame.genrand_f32(5.0f, 15.0f);
	m_active = 1;
	m_hornDelay = random;
	m_node.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	m_enginePlaying = 0;
}

void Traffic::Destroy()
{
}

void Traffic::Update(float dt)
{
	if (m_tracker.m_location.m_pLine == 0)
	{
		SetActive(0);
		return;
	}
	NavRacingLineTracker* const tracker = &m_tracker;
	const float before = GetTrackDistEX(tracker->GetTrackDist());
	const SlSimdMath::SlVec oldPosition(m_frame.row[3]);
	const SlSimdMath::SlVector4& here = m_tracker.m_location.m_position;
	SlSimdMath::SlVector4 at;
	at = here;
	const SlSimdMath::SlVec oldDirection(m_frame.row[2]);
	const SlSimdMath::SlVec oldUp(m_frame.row[1]);
	NavRacingLineLocation location;
	float distance[4];
	tracker->GetPointDownRacingLine(10.5f, &location, distance, 0, 0);
	SlSimdMath::SlVector4 up;
	{
		const float step = m_speed * dt;
		const SlSimdMath::SlVec dir = SlSimdMath::Normalise3(SlSimdMath::SetW(SlSimdMath::SlVec(location.GetPointOnCrossSection(0.5f, 0)), SlSimdMath::SlVec(SlSimdMath::cOne)) - SlSimdMath::SlVec(at));
		(SlSimdMath::SlVec::Splat(step) * dir + SlSimdMath::SlVec(at)).Store(at);
		tracker->UpdatePosition(at, 0);
	}
	SlSimdMath::SlVector4 position;
	SlSimdMath::SetW(SlSimdMath::SlVec(m_tracker.m_location.GetPointOnCrossSection(m_height, &up)), SlSimdMath::SlVec(g_SlVector4_One)).Store(position);
	const SlSimdMath::SlVec reach = SlSimdMath::SlVec::Splat(3.0f) * SlSimdMath::SlVec(up);
	SlSimdMath::SlVector4 from;
	SlSimdMath::SlVector4 along;
	(reach + SlSimdMath::SlVec(position)).Store(from);
	(SlSimdMath::SlVec::Splat(2.0f) * (SlSimdMath::SlVec::Zero() - reach)).Store(along);
	if (m_ray.RayCast(from, along, CollisionTypes_World, 0, 0, 0.0f, 0xFFFFFFFF) != 0)
	{
		position = m_ray.m_pResults->m_point;
	}
	SlSimdMath::SlVector4 direction;
	tracker->m_location.GetTrackDir(&direction);
	if (m_justSpawned == 0)
	{
		if (m_explodeTimer <= 0.0f)
		{
			SlSimdMath::Lerp(oldDirection, SlSimdMath::SlVec(direction), 0.1f).Store(direction);
			SlSimdMath::Lerp(oldUp, SlSimdMath::SlVec(up), 0.1f).Store(up);
		}
		SlSimdMath::Lerp(oldPosition, SlSimdMath::SlVec(position), 0.1f).Store(position);
	}
	m_justSpawned = 0;
	AlignToDir(direction, up, g_SlVector4_YAxis, m_frame);
	m_frame.row[3] = position;
	UpdatePhantom(dt);
	if (0.0f < m_explodeTimer)
	{
		return;
	}
	const float rate = m_rate;
	switch (m_kind)
	{
	case kKind_Weaver:
		m_sway = rate * dt + m_sway;
		m_height = ((sinf(m_sway) + 1.0f) * 0.5f) * 0.8f + 0.1f;
		break;
	case kKind_Blocker:
	{
		const Racer* const leader = RaceHandler::m_ppCar == 0 || RaceHandler::m_iNumCarsInRace < 1 ? 0 : RaceHandler::m_ppCar[0];
		const float gap = leader->m_lineTracker.m_location.m_across - m_height;
		const float most = rate * dt;
		if (0.0f < gap)
		{
			m_sway = most * 0.1f + m_sway;
			if (most < m_sway)
			{
				m_sway = most;
			}
			if (gap < m_sway)
			{
				m_sway = gap;
			}
		}
		if (gap < 0.0f)
		{
			m_sway = m_sway - most * 0.1f;
			if (m_sway < -most)
			{
				m_sway = -most;
			}
			if (m_sway < gap)
			{
				m_sway = gap;
			}
		}
		m_height = m_sway + m_height;
		m_height = m_height < 0.1f ? 0.1f : (0.9f < m_height ? 0.9f : m_height);
		break;
	}
	}
	const float lapLength = Siff::NavData::Navigation::s_pNavigation->m_trackLength;
	const float now = GetTrackDistEX(tracker->GetTrackDist());
	if (now < lapLength * 0.25f && lapLength * 0.5f < before - now)
	{
		++m_lap;
	}
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if ((racer->m_statusController.m_activeStatusMask & 0x4000000) != 0)
		{
			continue;
		}
		const int lap = racer->m_pRacerStats->m_beforeStartLine != 0 ? racer->m_pRacerStats->m_currentLap - 1 : racer->m_pRacerStats->m_currentLap;
		if (m_lap <= lap)
		{
			bool passed = true;
			if (lap <= m_lap)
			{
				passed = now < GetTrackDistEX(racer->m_lineTracker.GetTrackDist());
			}
			if (passed && (m_passedMask & (1 << i)) == 0)
			{
				m_passedMask |= (1 << i);
				RaceHandler::RaceEventInterface(racer->m_index, 0x1686FE19, m_kind, 0);
				m_pEngine->PostEvent("Play_Overtake", 1);
			}
		}
		const Traffic* const partner = m_pLinked;
		if (m_link == 1 && partner != 0 && (m_flaggedMask & (1 << i)) != 0)
		{
			SlSimdMath::SlVector4 a;
			a = m_frame.row[3];
			SlSimdMath::SlVector4 b;
			b = partner->m_frame.row[3];
			SlSimdMath::SlVector4 point;
			point = racer->GetPhysPosition();
			SlSimdMath::SlVector4 gap;
			(SlSimdMath::SlVec(TemporaryMathHelpers::GetClosestPointOnLineSegment(point, a, b)) - SlSimdMath::SlVec(point)).Store(gap);
			const SlSimdMath::SlMatrix4& frame = racer->GetEntity(::eVehicleType_Current)->m_world;
			// the gap in the vehicle's frame, its height counted at a twentieth
			SlSimdMath::TransformNormal(SlSimdMath::SlVec(gap), SlSimdMath::Inverse(SlSimdMath::SlMat(frame))).Store(gap);
			gap.Y() *= 0.05f;
			if (SlSimdMath::LengthSq3(SlSimdMath::SlVec(gap)).X() < 2.25f)
			{
				if (m_link == 1)
				{
					RaceHandler::RaceEventInterface(racer->m_index, 0x19839674, 0, 0);
					m_flaggedMask &= ~(1 << i);
					m_pLinked->Explode(1);
					Explode(1);
				}
				else
				{
					m_link = 0;
					if (m_pLinked != 0)
					{
						m_pLinked->m_pLinked = 0;
					}
					m_pLinked = 0;
				}
			}
		}
	}
	int last = RaceHandler::m_iNumActiveRacers - 1;
	if (last < 0)
	{
		return;
	}
	Racer* racer;
	do
	{
		racer = RaceHandler::GetCar(RaceHandler::m_pRacePositions[last].m_racer);
	} while ((racer->m_statusController.m_activeStatusMask & 0x4000000) != 0 && --last >= 0);
	if (m_link <= 0 && m_pLinked != 0)
	{
		return;
	}
	const int lap = racer->m_pRacerStats->m_beforeStartLine != 0 ? racer->m_pRacerStats->m_currentLap - 1 : racer->m_pRacerStats->m_currentLap;
	if (m_lap < lap)
	{
		SetActive(0);
		return;
	}
	if (lap == m_lap && 30.0f < GetTrackDistEX(racer->m_lineTracker.GetTrackDist()) - now)
	{
		SetActive(0);
	}
}
