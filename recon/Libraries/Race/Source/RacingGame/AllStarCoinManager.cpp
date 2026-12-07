#include "AllStarCoinManager.h"

#include "Libraries/Race/Source/Racer.h"
#include "SlPhysics/Common/SlXML.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include <new>
#include "SeCore/Common/SePtr.h"

#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "WeaponHelpers.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "Libraries/WeaponPodManager/Common/Source/WeaponPodNode.h"

#include "Libraries/WeaponPodManager/Common/Source/WeaponPodManager.h"
#include "Libraries/Race/Source/World.h"
#include "RaceHandler.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class GameEffectParticleSystem;
class SlXMLAttribute;

// the setup the "AllStarCoins" group edits (its constructor's defaults)
AllStarCoinSetup AllStarCoinManager::m_setup;                             // 0x00B69A20

using SlSimdMath::SlVec;
using SlSimdMath::SlMatN;

void AllStarCoinSetup::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	if (flags == 0)
	{
		SlXML::AccessGap(parent, "Debug", 0);
		SlXML::AccessBool(parent, "DebugRender", &m_debugRender, 0);
	}
	SlXML::AccessGap(parent, "StaticCoins", flags);
	SlXML::AccessF32(parent, "StaticCoinRespawnTime", &m_staticCoinRespawnTime, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessGap(parent, "Misc", flags);
	SlXML::AccessF32(parent, "CoinDropDistance", &m_coinDropDistance, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(parent, "CoinBounceHeight", &m_coinBounceHeight, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(parent, "CoinTimeToLand", &m_coinTimeToLand, flags, 1.0f, 2.0f, 0.01f);
	SlXML::AccessF32(parent, "CoinLifetime", &m_coinLifetime, flags, 0.0f, 60.0f, 0.1f);
	SlXML::AccessF32(parent, "CoinRecollectDisableTime", &m_coinRecollectDisableTime, flags, 1.0f, 60.0f, 0.1f);
	SlXML::AccessF32(parent, "CoinVelocityFadeTime", &m_coinVelocityFadeTime, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessGap(parent, "ModelSize", flags);
	SlXML::AccessF32(parent, "CoinModelScale", &m_coinModelScale, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(parent, "CoinModelOffset", &m_coinModelOffset, flags, -2.0f, 2.0f, 0.01f);
	SlXML::AccessGap(parent, "CollisionBoxDimensions", flags);
	SlXML::AccessVector(parent, "CoinCollisionBox", &m_coinCollisionBox, flags, 0.0f, 5.0f, 0.01f);
}

// where a racer's dropped coins land: the coin drop distance behind it, down the racing line when
// the track has navigation data and along the body's forward axis otherwise
SlSimdMath::SlVector4 AllStarCoinManager::CalcCoinEndPosition(Racer& racer)
{
	SlSimdMath::SlVector4 position;
	position = racer.GetPhysPosition();
	if (Siff::NavData::Navigation::s_pNavigation != 0)
	{
		const NavRacingLineLocation* const location = &racer.m_lineTracker.m_location;
		if (location != 0)
		{
			float offset = location->GetRacingLineOffset(0);
			NavRacingLineLocation down;
			location->GetPointDownRacingLine(-m_setup.m_coinDropDistance, &down, &offset);
			float across = down.m_across;
			across = across < 0.0f ? 0.0f : (across > 1.0f ? 1.0f : across);
			SlSimdMath::SlVector4 surfaceNormal;
			SlSimdMath::SetW(SlSimdMath::SlVec(down.GetPositionOnRacinglineSurface(across, &surfaceNormal)), SlSimdMath::SlVec(SlSimdMath::cOne)).Store(position);
		}
	}
	else if (racer.GetPhysicsBody() != 0)
	{
		const float distance = m_setup.m_coinDropDistance;
		const SlBody* const body = racer.GetPhysicsBody();
		(SlVec(racer.GetPhysPosition()) - SlVec::Splat(distance) * SlVec(body->m_shapeTransform.row[2])).Store(position);
	}
	return position;
}

// the pod's pickup test: a coin cannot go back to the racer who dropped it until the recollect
// time has passed
int AllStarCoin_CanCollect(WeaponPodInstanceNode* node, Racer* racer)
{
	const AllStarCoinManager& manager = RaceHandler::m_pWorld->m_pWeaponManager->m_allStarCoins;
	if (manager.m_enabled != 0 && manager.m_active != 0)
	{
		for (unsigned int i = 0; i < 16; ++i)
		{
			if (manager.m_coins[i].m_live != 0 && manager.m_coins[i].m_node.Get() == node)
			{
				if (manager.m_coins[i].m_pDropper == racer && manager.m_coins[i].m_age < AllStarCoinManager::m_setup.m_coinRecollectDisableTime)
				{
					return 0;
				}
				return 1;
			}
		}
	}
	return 1;
}

void AllStarCoinManager::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "AllStarCoins", flags, 0);
	m_setup.Serialise(group, flags);
}

SePtr<SeDefinitionNode > WeaponPodManager::GetDefinitionNode() const
{
	return m_pDefinitionNode;
}

// a coin gets its pod and model instances, the pod starting hidden
void DroppedAllStarCoin::SetNodes(SePtr<WeaponPodInstanceNode > node, SePtr<SeInstanceTransformNode > extra)
{
	m_node = node;
	m_extraNode = extra;
	if (m_node.Get() != 0)
	{
		m_node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
}

void DroppedAllStarCoin::Reset()
{
	m_live = 0;
	SlSimdMath::SlVec(g_SlVector4_Origin).Store(m_start);
	m_age = 0.0f;
	m_bounceHeight = 0.0f;
	SlSimdMath::SlVec(g_SlVector4_Origin).Store(m_position);
	SlSimdMath::SlVec(g_SlVector4_YAxis).Store(m_up);
	SlSimdMath::SlVec(g_SlVector4_ZAxis).Store(m_forward);
	m_pDropper = 0;
	SlSimdMath::SlVec(g_SlVector4_Zero).Store(m_velocity);
	if (m_node.Get() != 0)
	{
		m_node->m_pPickupCallback = 0;
		m_node->m_pPickedUpCallback = 0;
		m_node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		static_cast<SeGraphNode*>(m_node.Get())->SignalDirty();
		m_node.Get()->m_bLocalChanged = 1;
		SlMatN(SlSimdMath::SlVec(SlSimdMath::cXAxis), SlSimdMath::SlVec(SlSimdMath::cYAxis), SlSimdMath::SlVec(SlSimdMath::cZAxis), SlSimdMath::SlVec(SlSimdMath::cWAxis)).Store(m_node.Get()->m_local);
		m_node->OnReset();
	}
	if (m_extraNode.Get() != 0)
	{
		static_cast<SeGraphNode*>(m_extraNode.Get())->SignalDirty();
		m_extraNode.Get()->m_bLocalChanged = 1;
		SlMatN(SlSimdMath::SlVec(SlSimdMath::cXAxis), SlSimdMath::SlVec(SlSimdMath::cYAxis), SlSimdMath::SlVec(SlSimdMath::cZAxis), SlSimdMath::SlVec(SlSimdMath::cWAxis)).Store(m_extraNode.Get()->m_local);
	}
}

// the coin arcs from where it was dropped to where it lands, then bounces three times, each bounce
// half the time and half the height of the one before
void DroppedAllStarCoin::Update(float dt)
{
	const float age = dt + m_age;
	m_age = age;
	const float progress = age / AllStarCoinManager::m_setup.m_coinTimeToLand;
	float fade = age / AllStarCoinManager::m_setup.m_coinVelocityFadeTime;
	fade = fade < 0.0f ? 0.0f : (fade > 1.0f ? 1.0f : fade);
	fade = static_cast<float>(pow(static_cast<double>(fade), 2.0));

	const SlVec oldVelocity(m_velocity);
	const SlVec velocity = SlVec::Splat(fade) * (SlSimdMath::SlVec(g_SlVector4_Zero) - oldVelocity) + oldVelocity;
	velocity.Store(m_velocity);
	(SlVec::Splat(dt) * velocity + SlVec(m_position)).Store(m_position);

	SlVec position(m_position);
	if (progress < 1.0f)
	{
		const float wave = static_cast<float>(sin(static_cast<float>(progress * static_cast<double>(kPi))));
		const float height = wave * m_bounceHeight;
		position = SlVec::Splat(progress) * (position - SlVec(m_start)) + SlVec(m_start) + SlVec::Splat(height) * SlVec(m_up);
	}
	else if (progress < 1.5f)
	{
		const float phase = (progress - 1.0f) * 2.0f;
		const float wave = static_cast<float>(sin(static_cast<float>(phase * static_cast<double>(kPi))));
		const float height = wave * m_bounceHeight * 0.5f;
		position = SlVec::Splat(height) * SlVec(m_up) + position;
	}
	else if (progress < 1.75)
	{
		const float phase = (progress - 1.5f) * 4.0f;
		const float wave = static_cast<float>(sin(static_cast<float>(phase * static_cast<double>(kPi))));
		const float height = wave * m_bounceHeight * 0.25f;
		position = SlVec::Splat(height) * SlVec(m_up) + position;
	}
	else if (progress < 1.875)
	{
		const float phase = (progress - 1.75f) * 8.0f;
		const float wave = static_cast<float>(sin(static_cast<float>(phase * static_cast<double>(kPi))));
		const float height = wave * m_bounceHeight * 0.125f;
		position = SlVec::Splat(height) * SlVec(m_up) + position;
	}

	WeaponPodInstanceNode* const node = m_node.Get();
	if (node->m_state != WeaponPodState_Attracted)
	{
		const SlVec up(m_up);
		const SlVec right = SlSimdMath::Cross3(up, SlVec(m_forward));
		const SlVec forward = SlSimdMath::Cross3(right, up);
		const SlVec row0 = SlSimdMath::Normalise3(right);
		const SlVec row1 = SlSimdMath::Normalise3(up);
		const SlVec row2 = SlSimdMath::Normalise3(forward);
		const float lift = AllStarCoinManager::m_setup.m_coinCollisionBox.Y() * 0.5f;
		SlMatN(row0, row1, row2, SlVec::Splat(lift) * row1 + position).Store(node->m_local);
		node->m_bLocalChanged = 1;
		node->SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(node->m_initialMatrix, node->m_local);
		}
	}
	m_node->SetBoxSize(AllStarCoinManager::m_setup.m_coinCollisionBox);

	const float scale = AllStarCoinManager::m_setup.m_coinModelScale;
	static_cast<SeGraphNode*>(m_extraNode.Get())->SignalDirty();
	m_extraNode.Get()->m_bLocalChanged = 1;
	SlMatN(SlVec(scale, 0.0f, 0.0f, 0.0f), SlVec(0.0f, scale, 0.0f, 0.0f), SlVec(0.0f, 0.0f, scale, 0.0f), SlSimdMath::SlVec(SlSimdMath::cWAxis)).Store(m_extraNode.Get()->m_local);
	SeInstanceTransformNode* const extra = m_extraNode.Get();
	extra->SignalDirty();
	extra->m_bLocalChanged = 1;
	extra->m_local.row[3].Y() = AllStarCoinManager::m_setup.m_coinModelOffset;

	if (m_age >= AllStarCoinManager::m_setup.m_coinRecollectDisableTime)
	{
		m_node->m_pPickupCallback = 0;
	}
	if (m_age > AllStarCoinManager::m_setup.m_coinLifetime)
	{
		Reset();
	}
}

void AllStarCoinManager::Reset()
{
	m_active = 0;
	for (unsigned int i = 0; i < 16; ++i)
	{
		m_coins[i].Reset();
	}
}

void AllStarCoinManager::Shutdown()
{
	if (m_enabled != 0)
	{
		Reset();
		for (unsigned int i = 0; i < 16; ++i)
		{
			SeNodeRelease::Release(m_coins[i].m_node);
		}
		if (m_coinPool.Get() != 0)
		{
			m_coinPool->RemoveFromGraph(1);
			m_coinPool = static_cast<SeInstanceTransformNode*>(0);
		}
		m_enabled = 0;
	}
}

// makes the 16 pods and coin models under one transform node; the pods take no respawn time while
// they are made
void AllStarCoinManager::CreateCoinPool()
{
	if (m_enabled != 0)
	{
		return;
	}
	static const unsigned int allStarCoinHash = SlStringIdHash<92>::Calc("assets/default/track_furniture/scenes/pickupstar_entity.mb:se_entity_root_pickup_star.model", kFnvOffsetBasis);
	const SePtr<SeDefinitionTransformNode > modelDefinition = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(allStarCoinHash);
	const SePtr<WeaponPodDefinitionNode > podDefinition = WeaponPodManager::ms_pSE_RTTI_SINGLETON->GetDefinitionNode();
	const SePtr<SeGraphNode > root = SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode();
	if (modelDefinition.Get() != 0 && podDefinition.Get() != 0 && root.Get() != 0)
	{
		m_coinPool = SeCreateNode<SeInstanceTransformNode>();
	}
	else
	{
		SlDebugPrintfNoLevel("ERROR - AllStarCoinManager::CreateCoinPool - failed to create coin pool due to missing definitions.\n");
	}
	if (m_coinPool.Get() != 0)
	{
		m_coinPool->SetUidName("DroppedAllStarCoins", 1);
		root->AddChildTail(m_coinPool);
		const float respawnTime = podDefinition->m_respawnTime;
		podDefinition->m_respawnTime = 0.0f;
		SlStringT<char> name;
		for (unsigned int i = 0; i < 16; ++i)
		{
			name.Sprintf("DroppedAllStarCoin_Pod_%u", i);
			const SePtr<WeaponPodInstanceNode > pod = podDefinition->Instance(name.AsChar(), 0, 1);
			if (pod.Get() != 0)
			{
				pod->SetWeaponPodHash(0x54D8412F);
				pod->CreateLightColumnParticles();
				name.Sprintf("DroppedAllStarCoin_Model_%u", i);
				const SePtr<SeInstanceTransformNode > model = modelDefinition->Instance(name.AsChar(), pod.Get(), 1);
				if (model.Get() != 0)
				{
					m_coinPool->AddChildTail(pod);
					m_coins[i].SetNodes(pod, model);
				}
			}
		}
		podDefinition->m_respawnTime = respawnTime;
		m_enabled = 1;
	}
}

// A dropped coin holds two node references and starts reset; its destructor drops
// them (the second first). The coin manager makes its 16 coins (0x90 bytes each), starts
// off with no coin pool and resets.

DroppedAllStarCoin::DroppedAllStarCoin()
{
	Reset();
}

AllStarCoinManager::AllStarCoinManager()
{
	m_enabled = 0;
	m_coinPool = static_cast<SeInstanceTransformNode*>(0);
	Reset();
}

// the coin pool made (a tail call)
void AllStarCoinManager::Create()
{
	CreateCoinPool();
}

// While the manager is on and coins are out, each of its 16 dropped coins (0x90 bytes each) that is live
// is updated; a coin that ends is reset and counted off.

void AllStarCoinManager::Update(float dt)
{
	if (m_enabled != 0 && m_active > 0)   // unsigned > 0 (0x006D294F jbe)
	{
		for (unsigned int i = 0; i < 16; ++i)
		{
			DroppedAllStarCoin* const coin = &m_coins[i];
			const unsigned int& live = coin->m_live;
			if (live == 0)
			{
				continue;
			}
			coin->Update(dt);
			if (live == 0)
			{
				coin->Reset();
				--m_active;
			}
		}
	}
}

// the pod's picked-up callback: the coin goes back to the pool
void AllStarCoin_OnCollected(WeaponPodInstanceNode* node)
{
	AllStarCoinManager& manager = RaceHandler::m_pWorld->m_pWeaponManager->m_allStarCoins;
	if (manager.m_enabled != 0 && manager.m_active != 0)
	{
		for (unsigned int i = 0; i < 16; ++i)
		{
			DroppedAllStarCoin& coin = manager.m_coins[i];
			if (coin.m_live != 0 && coin.m_node.Get() == node)
			{
				coin.Reset();
				--manager.m_active;
				return;
			}
		}
	}
}

// the first free coin, or else the oldest one
DroppedAllStarCoin* AllStarCoinManager::AllocateCoin()
{
	DroppedAllStarCoin* best = 0;
	float bestAge = 0.0f;
	for (unsigned int i = 0; i < 16; ++i)
	{
		if (m_coins[i].m_node.Get() == 0)
		{
			continue;
		}
		if (m_coins[i].m_live == 0)
		{
			best = &m_coins[i];
			break;
		}
		if (m_coins[i].m_age > bestAge)
		{
			bestAge = m_coins[i].m_age;
			best = &m_coins[i];
		}
	}
	if (best != 0)
	{
		if (best->m_live != 0)
		{
			best->Reset();
		}
		else
		{
			++m_active;
		}
		best->m_node->m_pPickupCallback = AllStarCoin_CanCollect;
		best->m_node->m_pPickedUpCallback = AllStarCoin_OnCollected;
	}
	return best;
}

// each coin flies from the racer to a random spot around the drop point: the lateral spread of the
// three bands alternates, and each lands up to 3 metres further back
void AllStarCoinManager::OnMessage_DropAllStarCoins(Racer* racer, unsigned int count, const SlSimdMath::SlVector4& from, const SlSimdMath::SlVector4& to, unsigned int seed)
{
	if (racer == 0)
	{
		return;
	}
	if (racer->GetEntity(::eVehicleType_Current) != 0)
	{
		GameEffectParticleSystem* system = 0;
		WeaponHelpers::CreateParticleSystem(system, GameEffectHash_CoinSpawn_01, SePtr<SeInstanceNode>(racer->GetEntity(::eVehicleType_Current)), 2.0f);
	}
	SlSimdMath::SlVector4 side;
	SlSimdMath::SlVector4 up;
	SlSimdMath::SlVector4 direction;
	const NavRacingLineLocation* const location = &racer->m_lineTracker.m_location;
	if (Siff::NavData::Navigation::s_pNavigation != 0 && location != 0)
	{
		// the first two getters' names look swapped: their results are used as side and up
		location->GetTrackSide(&side);
		location->GetTrackUp(&up);
		location->GetTrackDir(&direction);
		side.W() = 0.0f;
		up.W() = 0.0f;
		direction.W() = 0.0f;
	}
	else
	{
		SlSimdMath::SlVec(g_SlVector4_XAxis).Store(side);
		SlSimdMath::SlVec(g_SlVector4_YAxis).Store(up);
		SlSimdMath::SlVec(g_SlVector4_ZAxis).Store(direction);
	}
	SlQuickRand32 random;
	random.Seed(seed);
	const float ranges[3][2] = { { -0.5f, 0.5f },{ -1.0f, -2.0f },{ 1.0f, 2.0f } };
	for (unsigned int i = 0; i < count; ++i)
	{
		DroppedAllStarCoin* const coin = AllocateCoin();
		if (coin == 0)
		{
			continue;
		}
		const float lateral = random.genrand_f32(ranges[i % 3][0], ranges[i % 3][1]);
		const float longitudinal = random.genrand_f32(0.0f, -3.0f);
		const SlVec position = SlVec::Splat(longitudinal) * SlVec(direction) + (SlVec::Splat(lateral) * SlVec(side) + SlVec(to));
		coin->m_live = 1;
		coin->m_start = from;
		position.Store(coin->m_position);
		coin->m_up = up;
		coin->m_forward = direction;
		coin->m_bounceHeight = m_setup.m_coinBounceHeight;
		coin->m_pDropper = racer;
		coin->m_velocity = racer->GetLinVelocity();
		coin->m_node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
		coin->m_node->m_activateDelay = 0.0f;
	}
}

// drops the racer's coins between where it is and a point back down the racing line
void AllStarCoinManager::SendMessage_DropAllStarCoins(Racer& racer, unsigned int count)
{
	SlSimdMath::SlVector4 position;
	position = racer.GetPhysPosition();
	const SlSimdMath::SlVector4 drop = CalcCoinEndPosition(racer);
	unsigned int seed = RandGame.genrand_u32();
	OnMessage_DropAllStarCoins(&racer, count, position, drop, seed);
}

// 0x006D2DE0: drops the coins only while the manager is enabled and there are coins to drop
int AllStarCoinManager::DropCoins(Racer& racer, unsigned int count)
{
	if (m_enabled != 0 && count != 0)
	{
		SendMessage_DropAllStarCoins(racer, count);
	}
	return 0;
}

// the node references are released by their destructors (the second first)
DroppedAllStarCoin::~DroppedAllStarCoin()
{
}
