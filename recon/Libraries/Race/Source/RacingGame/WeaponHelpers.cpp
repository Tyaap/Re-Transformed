#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimdFloat.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <math.h>
#include "WeaponHelpers.h"
#include "GameEffectParticleSystem.h"
#include "Libraries/Race/Source/WeaponManager.h"

#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/WeaponFx.h"   // this file's copies: Context_OnLaunch, Context_OnImpact
#include "WeaponFxClasses.h"
#include "GenericWeaponEffect.h"
#include "WeaponObject.h"
#include "NavRacingLineRef.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"

#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "GameEffectsManager.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "Libraries/Race/Source/World.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class WeaponSetupManager;

int WeaponHelpers_GetRacerLineIndex(Racer* racer);                        // 0x007F3880

void WeaponHelpers::NearestPointToLine(const SlSimdMath::SlVector4& point, const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, SlSimdMath::SlVector4& out)
{
	const SlSimdMath::SlVec start(a);
	const SlSimdMath::SlVec line = SlSimdMath::SlVec(b) - start;
	const SlSimdMath::SlVec t = SlSimdMath::SplatX(SlSimdMath::Dot3(SlSimdMath::SlVec(point) - start, line) / SlSimdMath::LengthSq3(line));
	(t * line + start).Store(out);
}

// a weapon's particle effect stopped (Stop), detached (Reparent to none) and forgotten
void WeaponHelpers::StopParticleSystem(GameEffectParticleSystem*& effect)
{
	if (effect == 0)
	{
		return;
	}
	effect->Stop();
	effect->Reparent(0);
	effect = 0;
}
// The weapon setup manager is the weapon manager's.

WeaponSetupManager* WeaponHelpers::GetWeaponSetupManager()
{
	return WeaponManager::m_weaponSetupManager;
}

WeaponSurfaceTypes WeaponHelpers::GetSurfaceTypeFromDriveMode(const Racer* racer)
{
	if (racer != 0)
	{
		switch (racer->GetDriveMode(1))
		{
		case ::eDriveMode_Car:
			return WeaponSurfaceTypes_Land;
		case ::eDriveMode_Plane:
			return WeaponSurfaceTypes_Air;
		case ::eDriveMode_Boat:
			return WeaponSurfaceTypes_Water;
		}
	}
	return WeaponSurfaceTypes_None;
}

SlSimdMath::SlVector4 WeaponHelpers::GetIdealFireDirection(const SlBody& body, float share)
{
	using namespace SlSimdMath;
	const SlVec v(body.m_velocity.m_linear);
	const SlVec up(body.m_shapeTransform.row[1]);
	const SlVector4 forward = body.m_shapeTransform.row[2];
	SlVec result = SlVec(forward);
	if (LengthSq3(v).X() > 0.01f)
	{
		const SlVec flat = Normalise3(v - Dot3Splat(v, up) * up);
		result = Normalise3((flat - forward) * SlVec::Splat(share) + forward);
	}
	return result;
}

// the racing line a racer follows, or -1
int WeaponHelpers_GetRacerLineIndex(Racer* racer)
{
	if (racer == 0)
	{
		return -1;
	}
	const NavRacingLineTracker* const tracker = &racer->m_lineTracker;
	if (tracker == 0 || Siff::NavData::Navigation::s_pNavigation == 0)
	{
		return -1;
	}
	return Siff::NavData::Navigation::s_pNavigation->GetRacingLineIndex(tracker->m_location.m_pLine);
}

// FindRacingLineIndex: the reference among the link's racing lines whose line
// has the given index, copied out (false when there is none). ShareConnectingRacingLine: whether
// the waypoint link after the tracker's position joins the racer's racing line.
int WeaponHelpers::FindRacingLineIndex(Siff::NavData::NavWaypointLink* link, int index, Siff::NavData::NavRacingLineRef* found)
{
	if (link == 0 || index < 0)
	{
		return 0;
	}
	const unsigned int count = link->m_numLines;
	for (unsigned int i = 0; i < count; ++i)
	{
		const Siff::NavData::NavRacingLineRef& line = link->m_pLines[i];
		const int lineIndex = Siff::NavData::Navigation::s_pNavigation->GetRacingLineIndex(line.m_pLine);
		if (lineIndex >= 0 && lineIndex == index)
		{
			*found = line;
			return 1;
		}
	}
	return 0;
}

int WeaponHelpers::HasLineOfSight(Racer* from, Racer* to, const SlSimdMath::SlSimdFloat& height)
{
	if (to == 0 || from == 0)
	{
		return 0;
	}
	const SlSimdMath::SlVec position(from->GetPhysPosition());
	const SlSimdMath::SlVec up(from->GetPhysicsBody()->m_shapeTransform.row[1]);
	SlSimdMath::SlVector4 start;
	(SlSimdMath::SplatX(SlSimdMath::SlVec(height)) * up + position).Store(start);
	SlSimdMath::SlVector4 ray;
	(SlSimdMath::SlVec(to->GetPhysPosition()) - SlSimdMath::SlVec(start)).Store(ray);
	if (from->m_collisionRay.RayCast(start, ray, CollisionTypes_World | CollisionTypes_Unknown4, 0, 0, 0.0f, 0xFFFFFFFF) != 0)
	{
		const SlCollisionRayCastResult* const hits = from->m_collisionRay.m_pResults;
		for (unsigned int i = 0; i < from->m_collisionRay.m_numHits; ++i)
		{
			if ((hits[i].m_material[0] & 8) == 0)
			{
				return 0;
			}
		}
	}
	return 1;
}

int WeaponHelpers::ShareConnectingRacingLine(NavRacingLineTracker* tracker, Racer* racer, const SlSimdMath::SlVector4&)
{
	if (racer == 0 || tracker == 0 || Siff::NavData::Navigation::s_pNavigation == 0)
	{
		return 0;
	}
	const int line = WeaponHelpers_GetRacerLineIndex(racer);
	if (tracker->GetNextSeg() == 0)
	{
		return 0;
	}
	Siff::NavData::NavWaypointLink* const link = tracker->GetNextSeg()->m_pLink;
	if (link == 0)
	{
		return 0;
	}
	Siff::NavData::NavRacingLineRef found;
	return FindRacingLineIndex(link, line, &found) != 0;
}

void WeaponHelpers::CreateParticleSystem(GameEffectParticleSystem*& effect, GenHashTable_GameEffectHashes name,
	SePtr<SeInstanceNode> parent, float duration)
{
	if (effect != 0)
	{
		return;
	}
	effect = static_cast<GameEffectParticleSystem*>(RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(name));
	if (effect == 0)
	{
		return;
	}
	if (parent.Get() != 0 && effect->GetSystem()->Get() != 0)
	{
		if (effect->GetSystem()->Get()->GetParent().Get() != SePtr<SeGraphNode>(parent.Get()).Get())
		{
			effect->Reparent(parent.Get());
		}
	}
	effect->Restart();
	effect->SetDuration(duration);
	effect->Start(0.0f);
}

// CreateGenericEffect_Launch: the effect is made on the owner's car entity (type 4, none without
// an owner) for the launch context with the time 2, then placed at the position.

void WeaponHelpers::CreateGenericEffect_Launch(GenericWeaponEffect& effect, const WeaponObject& weapon, const SlSimdMath::SlVector4& position)
{
	Racer* const owner = weapon.m_pOwnerRacer;
	SeInstanceNode* const entity = owner != 0 ? owner->GetEntity(::eVehicleType_Current) : 0;
	const SePtr<SeInstanceNode> node(entity);
	effect.Create(node, weapon, WeaponFx::Context_OnLaunch, 2.0f);
	effect.Update(position);
}

// CreateGenericEffect_Impact: on a node, the impact effect (the weapon's scale as the time) placed at the position

void WeaponHelpers::CreateGenericEffect_Impact(SePtr<SeInstanceNode> node, GenericWeaponEffect& effect, const WeaponObject& weapon,
	const SlSimdMath::SlVector4& position)
{
	if (node.Get() == 0)
	{
		return;
	}
	effect.Create(node, weapon, WeaponFx::Context_OnImpact, weapon.m_age);
	effect.Update(position);
}

void WeaponHelpers::CreateGenericEffect_ExplosionStatus(GenericWeaponEffect& effect, WeaponFx::FxDefinitionType type, const Racer& racer,
	WeaponType, const SlSimdMath::SlVector4& position, SePtr<SeInstanceNode> node)
{
	const WeaponFx::FxDefinitionGroup* const group = WeaponFx::GetDefinitionGroupForRacer(racer, type);
	if (group == 0)
	{
		return;
	}
	effect.Create(node, group, WeaponFx::Context_OnExplosionStatus, 2.0f, 0, 0, 0, 0, 0);
	effect.Update(position);
}
