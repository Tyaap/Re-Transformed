#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Libraries/Race/Source/GenHashTable_GameHashes.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "Libraries/Race/Source/Race_GameTypePanza.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "RaceHandler.h"
#include "Race_GameTypeTrackBase.h"
#include "Race_GameTypePanzaEnemy.h"
#include "Libraries/Race/Source/Racer.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlVector4.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeUtils/Common/SeSpline.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeApp.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "SeCore/Common/SeTickRate.h"

namespace
{
	const unsigned int kNoSlot = 12;
	const int kNoString = 0xAA3B91;

	enum
	{
		kPanzaFlag_DieAtEnd = 2,
		kPanzaFlag_PingPong = 4,
		kSplineFlag_Loop = 1,
	};
}

Panza_WaveObject::Panza_WaveObject()
{
}

unsigned int Race_GameTypePanza::CreateEnemyFromDataBase(char* sheet, const char* enemy)
{
	unsigned int slot = kNoSlot;
	Worksheet* const worksheet = static_cast<ExcelData*>(0)->GetWorksheet(sheet);
	if (worksheet == 0)
	{
		return slot;
	}
	for (unsigned int columnIndex = 0; columnIndex <Panza_EnemySettings::kNumColumns; ++columnIndex)
	{
		Column* const column = worksheet->GetColumnByIndex(columnIndex);
		if (column == 0)
		{
			continue;
		}
		char name[256];
		sprintf(name, "%s_%s", enemy, "FireDelay");
		const float fireDelay = column->GetFloat(name, 0.0f);
		sprintf(name, "%s_%s", enemy, "FireRate");
		const float fireRate = column->GetFloat(name, 0.0f);
		sprintf(name, "%s_%s", enemy, "FireCount");
		const int fireCount = column->GetInt(name, 0);
		sprintf(name, "%s_%s", enemy, "BurstRate");
		const float burstRate = column->GetFloat(name, 0.0f);
		sprintf(name, "%s_%s", enemy, "BurstCount");
		const int burstCount = column->GetInt(name, 0);
		sprintf(name, "%s_%s", enemy, "ProjectileHoming");
		const int homing = column->GetInt(name, 0);
		sprintf(name, "%s_%s", enemy, "ProjectileSpeed");
		const float speed = column->GetFloat(name, 0.0f);
		sprintf(name, "%s_%s", enemy, "ProjectileTurnSpeed");
		const float turnSpeed = column->GetFloat(name, 0.0f);
		sprintf(name, "%s_%s", enemy, "ProjectileAcceleration");
		const float acceleration = column->GetFloat(name, 0.0f);
		sprintf(name, "%s_%s", enemy, "ProjectileLifespan");
		const float lifespan = column->GetFloat(name, 0.0f);
		sprintf(name, "%s_%s", enemy, "ProjectileDamage");
		const int damage = column->GetInt(name, 0);
		sprintf(name, "%s_%s", enemy, "Lives");
		const int lives = column->GetInt(name, 0);
		sprintf(name, "%s_%s", enemy, "Score");
		const int score = column->GetInt(name, 0);
		if (columnIndex == 0)
		{
			sprintf(name, "%s_%s", enemy, "Type");
			const char* const type = reinterpret_cast<const char*>(column->GetInt(name, kNoString));
			if (_stricmp(type, "Enemy1") == 0)
			{
				slot = 0;
			}
			else if (_stricmp(type, "EggRobo") == 0)
			{
				slot = 11;
			}
			else
			{
				slot = kNoSlot;
				continue;
			}
		}
		else if (kNoSlot <= slot)
		{
			continue;
		}
		if (m_enemyTypes[slot].m_used != 0)
		{
			return slot;
		}
		m_enemyTypes[slot].m_fireDelay[columnIndex] = fireDelay;
		m_enemyTypes[slot].m_fireCount[columnIndex] = fireCount;
		m_enemyTypes[slot].m_fireRate[columnIndex] = fireRate;
		m_enemyTypes[slot].m_burstCount[columnIndex] = burstCount;
		m_enemyTypes[slot].m_burstRate[columnIndex] = burstRate;
		m_enemyTypes[slot].m_homing[columnIndex] = homing;
		m_enemyTypes[slot].m_speed[columnIndex] = speed;
		m_enemyTypes[slot].m_damage[columnIndex] = damage;
		m_enemyTypes[slot].m_turnSpeed[columnIndex] = turnSpeed;
		m_enemyTypes[slot].m_lives[columnIndex] = lives;
		m_enemyTypes[slot].m_acceleration[columnIndex] = acceleration;
		m_enemyTypes[slot].m_score[columnIndex] = score;
		m_enemyTypes[slot].m_lifespan[columnIndex] = lifespan;
		m_enemyTypes[slot].m_used = 1;
		m_knownEnemyTypes |= 1u << slot;
	}
	return slot;
}

// The length of the spline an object follows: always 0 (the spawner divides the object's spline
// speed by it).
float Panza_WaveObject::GetSplineLength(SeInstanceSplineNode*)
{
	return 0.0f;
}

void Panza_WaveObject::SetupProjectileFromEnemy(int slot, int column)
{
	const Panza_EnemySettings& enemy = m_pMode->m_enemyTypes[slot];
	m_homing = enemy.m_homing[column];
	m_projectileSpeed = enemy.m_speed[column];
	m_turnSpeed = enemy.m_turnSpeed[column];
	m_acceleration = enemy.m_acceleration[column];
	m_life = enemy.m_lifespan[column];
	m_damage = enemy.m_damage[column];
}

void Panza_WaveObject::FaceTarget(const SlSimdMath::SlVector4& target, float, bool away)
{
	using namespace SlSimdMath;
	SlMatrix4A local;
	SlMat(static_cast<SeInstanceTransformNode*>(m_node.Get())->m_local).Store(local);
	const SlVec position(local.r3);
	SlVec forward = SlVec(target) - position;
	if (away)
	{
		forward = SlVec::Zero() - forward;
	}
	const SlVec right = Cross3(SlVec(cYAxis), forward);
	const SlVec up = Cross3(forward, right);
	const float scale = m_speed;
	SlMatrix4 matrix;
	Multiply(SlMat(SlVec(scale, 0.0f, 0.0f, 0.0f), SlVec(0.0f, scale, 0.0f, 0.0f), SlVec(0.0f, 0.0f, scale, 0.0f), SlVec(cWAxis)),
		SlMat(Normalise3(right), Normalise3(up), Normalise3(forward), position))
		.Store(matrix);
	SetObjectMatrix(matrix);
}

// Turns the flight direction towards the target by at most the turn speed (the full turn speed once the target
// is behind) and moves by speed * dt. Returns the step taken.
SlSimdMath::SlVector4& Panza_WaveObject::MoveHomingToTarget(SlSimdMath::SlVector4& step, const SlSimdMath::SlVector4& target, float speed, float dt)
{
	using namespace SlSimdMath;
	SlMatrix4 matrix = static_cast<SeInstanceTransformNode*>(m_node.Get())->m_local;
	SlVector4 position = matrix.row[3];
	const SlVec toTarget = Normalise3(SlVec(target) - SlVec(position));
	const SlVec direction(m_direction);
	const SlVec across = Normalise3(Cross3(Cross3(direction, toTarget), direction));
	float turn = Dot3(across, toTarget).X();
	if (Dot3(direction, toTarget).X() < 0.0f)
	{
		turn = 1.0f;
	}
	const SlVec turned = Normalise3(across * (m_turnSpeed * turn) + direction) * speed;
	turned.Store(m_direction);
	const SlVec moved = turned * dt;
	moved.Store(step);
	(SlVec(position) + moved).Store(position);
	position.W() = 1.0f;
	matrix.row[3] = position;
	SetObjectMatrix(matrix);
	return step;
}

void Panza_WaveObject::CheckHitByWeapon()
{
	TriggerPhantomInstanceNode* const phantom = m_phantom.Get();
	if (phantom == 0 || (phantom->m_racerHitMask & TriggerPhantomInstanceNode::kHitMask_Weapons) == 0)
	{
		return;
	}
	const int index = m_pMode->GetRacerLaunchedWeapon(phantom);
	if (index < 0)
	{
		return;
	}
	Racer* const racer = RaceHandler::GetCar(index);
	if (racer == 0)
	{
		return;
	}
	if (racer->IsLocallyControlled())
	{
		RaceHandler::RaceEventInterface(racer->m_index, kRaceEvent_BarrierShot, phantom->m_linkUids[0], phantom);
	}
}

void Panza_WaveObject::SetupProjectileTarget(unsigned int racerIndex)
{
	Racer* const racer = RaceHandler::GetCar(static_cast<int>(racerIndex));
	const SlSimdMath::SlVec position(racer->GetPhysPosition());
	SlSimdMath::SlVec from = SlSimdMath::SlVec(SlSimdMath::cZero);
	const SeInstanceTransformNode* const node = static_cast<SeInstanceTransformNode*>(m_node.Get());
	if (node != 0)
	{
		from = SlSimdMath::SlVec(node->m_local.row[3]);
	}
	const SlSimdMath::SlVec direction = SlSimdMath::Normalise3(position - from);
	m_target = racerIndex;
	direction.Store(m_direction);
}

void Panza_WaveObject::OnCreate(int wave, int kind)
{
	SeNodeBase* const node = m_node.Get();
	m_wait = 0.0f;
	m_shotTimer = 0.0f;
	m_state = kState_Init;
	m_playState = kWaveState_InPlay;
	m_speed = 2.0f;
	m_visible = 1;
	m_hideDelay = 0;
	m_flags = 0;
	m_lives = 0;
	m_scoreValue = 0;
	m_target = 0;
	m_damage = 1;
	if (node != 0)
	{
		node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender, 0);
	}
	m_lives = 0;
	m_speed = m_slot == 1 ? 2.0f : 1.0f;
	if (m_slot != 1)
	{
		const Panza_EnemySettings& enemy = m_pMode->m_enemyTypes[wave];
		m_bursts = 0;
		m_shots = 0;
		m_burstDelay = enemy.m_fireRate[kind];
		m_numBursts = enemy.m_fireCount[kind];
		m_shotDelay = enemy.m_burstRate[kind];
		m_numShots = enemy.m_burstCount[kind];
		m_column = kind;
		m_timer = enemy.m_fireDelay[kind];
		m_wait = enemy.m_fireRate[kind];
		m_shotTimer = 0.0f;
		m_lives = enemy.m_lives[kind];
		m_scoreValue = enemy.m_score[kind];
	}
}

// A change of behaviour: 3 only from 0, 1 or 2; a hit (4) scores a popup and loses a life, the last one turning it
// into 5, otherwise it is marked hit and speeds up, and its behaviour stays as it was. Being destroyed (5) bursts at the
// object, puts it back at the origin and hides it.
void Panza_WaveObject::SetBehaviour(int behaviour)
{
	const int current = m_state;
	if (current == behaviour)
	{
		return;
	}
	switch (behaviour)
	{
	case kState_Escape:
		if (current != kState_Init && current != kState_Introduce && current != kState_Fight)
		{
			return;
		}
		break;
	case kState_Hit:
	{
		if ((m_flags & 1) != 0)
		{
			return;
		}
		SlSimdMath::SlMatrix4 matrix = static_cast<SeInstanceTransformNode*>(m_node.Get())->m_world;
		m_pMode->AddPopupScore(matrix.row[3], 10);
		--m_lives;
		if (m_lives <= 0)
		{
			SetBehaviour(kState_Die);
			return;
		}
		m_flags |= 1;
		m_speed = m_speed * 1.5f;
		return;
	}
	case kState_Die:
	{
		SeInstanceTransformNode* const node = static_cast<SeInstanceTransformNode*>(m_node.Get());
		// (not in the original: 4 60 Hz ticks' worth of the game type's updates, SeTickRate::kPart_Race)
		m_hideDelay = static_cast<int>(SeTickRate::Ticks(4, SeTickRate::PartN(SeTickRate::kPart_Race)));
		if (node != 0 && m_visible != 0)
		{
			SlSimdMath::SlMatrix4 impact = node->m_world;
			m_pMode->InstanceParticles(const_cast<char*>("SeDefinitionParticleSystem_Homing_Impact_01"), impact, 0);
			SlSimdMath::SlMatrix4 identity;
			SlSimdMath::SlMat::Identity().Store(identity);
			SetObjectMatrix(identity);
			SeNodeBase* const shown = m_node.Get();
			shown->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
		}
		break;
	}
	}
	m_state = behaviour;
}

void Panza_WaveObject::FightGrunt(float dt)
{
	CheckHitByWeapon();
	const float wait = m_wait - dt;
	m_wait = wait;
	if (!(wait <= 0.0f))
	{
		return;
	}
	if (m_bursts < m_numBursts)
	{
		const float shot = m_shotTimer - dt;
		m_shotTimer = shot;
		if (!(shot <= 0.0f))
		{
			return;
		}
		m_shotTimer = m_shotDelay;
		const int freeIndex = static_cast<int>(m_pMode->FindInactiveObject(1));
		if (freeIndex >= 0)
		{
			SlSimdMath::SlMatrix4 matrix;
			SlSimdMath::SlMat(static_cast<SeInstanceTransformNode*>(m_node.Get())->m_world).Store(matrix);
			Panza_WaveObject* const projectile = &m_pMode->m_objects[freeIndex];
			projectile->m_created = 0;
			projectile->SetObjectMatrix(matrix);
			projectile->OnCreate(1, 0);
			projectile->SetupProjectileFromEnemy(m_slot, m_column);
			projectile->SetupProjectileTarget(0);
		}
		++m_shots;
		if (m_shots < m_numShots)
		{
			return;
		}
		++m_bursts;
		m_wait = m_burstDelay;
		m_shots = 0;
		m_shotTimer = 0.0f;
		if (m_bursts < m_numBursts)
		{
			return;
		}
	}
	const int state = m_state;
	if (state != kState_Escape && (state == kState_Init || state == kState_Introduce || state == kState_Fight))
	{
		m_state = kState_Escape;
	}
}

void Panza_WaveObject::MoveBullet(float dt)
{
	const int index = static_cast<int>(m_target);
	Racer* const racer = RaceHandler::m_ppCar != 0 && index >= 0 && index < RaceHandler::m_iNumCarsInRace ? RaceHandler::m_ppCar[index] : 0;
	SlSimdMath::SlVector4 target = racer->GetPhysPosition();
	if (m_homing == 0)
	{
		const SlSimdMath::SlVector4& position = static_cast<SeInstanceTransformNode*>(m_node.Get())->m_local.row[3];
		(SlSimdMath::SlVec(m_direction) * 100.0f + SlSimdMath::SlVec(position)).Store(target);
	}
	SlSimdMath::SlVector4 moved;
	MoveHomingToTarget(moved, target, m_projectileSpeed, dt);
	FaceTarget(target, 0.1f, false);
	m_life -= dt;
	if (m_life < 0.0f)
	{
		SetBehaviour(kState_Die);
	}
}

// the object is put (keeping its turn) at its place along its spline (the place clamped to 0..1 first,
// then moved on by speed * dt) and faced to the first racer. At the end of the spline it turns back (flag 4), dies
// (flag 2) or starts again when the spline is a loop; unless it is immortal (flag 2) its life runs down, and it
// dies when the life is gone.
void Panza_WaveObject::MoveSpline(float dt)
{
	const SePtr<SeInstanceSplineNode> spline = SeApp::ms_pSingleton->FindNodeByUid(m_splineUid, 1, 1);
	if (spline.Get() == 0)
	{
		return;
	}
	float clamped = 0.0f;
	if (!(m_splineTimer < 0.0f))
	{
		clamped = 1.0f;
		if (!(m_splineTimer > 1.0f))
		{
			clamped = m_splineTimer;
		}
	}
	m_splineTimer = clamped;
	SlSimdMath::SlVector4 tangent;
	const SlSimdMath::SlVector4 place = spline->GetSplinePos(clamped, &tangent);
	const SlSimdMath::SlMatrix4& local = static_cast<SeInstanceTransformNode*>(m_node.Get())->m_local;
	m_splineTimer = dt * m_splineSpeed + m_splineTimer;
	SlSimdMath::SlMatrix4 matrix;
	matrix.row[0] = local.row[0];
	matrix.row[1] = local.row[1];
	matrix.row[2] = local.row[2];
	matrix.row[3] = SlSimdMath::SlVec(place.X(), place.Y(), place.Z(), 1.0f);
	SetObjectMatrix(matrix);
	FaceTarget(RaceHandler::GetCar(0)->GetPhysPosition(), 0.1f, false);
	if ((m_flags & kPanzaFlag_PingPong) != 0)
	{
		if (m_splineTimer >= 1.0f)
		{
			m_splineSpeed = -m_splineSpeed;
		}
		if (m_splineTimer <= 0.0f)
		{
			m_splineSpeed = -m_splineSpeed;
		}
	}
	else if ((m_flags & kPanzaFlag_DieAtEnd) != 0)
	{
		if (m_splineTimer >= 1.0f)
		{
			SetBehaviour(kState_Die);
		}
	}
	else if ((spline->m_splineFlags & kSplineFlag_Loop) != 0 && m_splineTimer >= 1.0f)
	{
		m_splineTimer = m_splineTimer - 1.0f;
	}
	if ((m_flags & kPanzaFlag_DieAtEnd) == 0)
	{
		m_life -= dt;
		if (m_life < 0.0f)
		{
			SetBehaviour(kState_Die);
		}
	}
}

void Panza_WaveObject::Update_Introduce(float dt)
{
	m_timer -= dt;
	if (m_timer < 0.0f && m_state != kState_Fight)
	{
		m_state = kState_Fight;
	}
	CheckHitByWeapon();
}

void Panza_WaveObject::Update_Init(float)
{
	m_state = kState_Introduce;
}

void Panza_WaveObject::Update_Fight(float dt)
{
	if (m_slot == 1)
	{
		CheckHitByWeapon();
	}
	else
	{
		FightGrunt(dt);
	}
}

void Panza_WaveObject::Update_Escape(float)
{
	CheckHitByWeapon();
}

void Panza_WaveObject::Update_Die(float)
{
	if (m_hideDelay != 0)
	{
		--m_hideDelay;
		return;
	}
	SeNodeBase* const node = m_node.Get();
	if (node != 0 && m_visible != 0)
	{
		node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		m_visible = 0;
	}
	m_playState = kWaveState_Inactive;
	m_state = kState_Hidden;
}

void Panza_WaveObject::Move(float dt)
{
	if (m_slot == 1)
	{
		MoveBullet(dt);
	}
	else
	{
		MoveSpline(dt);
	}
}

void Panza_WaveObject::Update(float dt)
{
	switch (m_state)
	{
	case kState_Init:
		Update_Init(dt);
		break;
	case kState_Introduce:
		Update_Introduce(dt);
		Move(dt);
		break;
	case kState_Fight:
		Update_Fight(dt);
		Move(dt);
		break;
	case kState_Escape:
		Update_Escape(dt);
		Move(dt);
		break;
	case kState_Hit:
		Move(dt);
		break;
	case kState_Die:
		Update_Die(dt);
		break;
	}
	if ((m_flags & 1) != 0)
	{
		m_flags &= ~1;
		m_speed /= 1.5f;
	}
}
