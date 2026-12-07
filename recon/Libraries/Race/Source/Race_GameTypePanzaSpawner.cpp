#include "Libraries/Race/Source/Race_GameTypePanzaSpawner.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Race_GameTypePanza.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypePanzaEnemy.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeTrackBase.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SePtr.h"
#include "SeUtils/Common/SeSpline.h"
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include <stdio.h>
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// Back to done with nothing spawned (the timer and count cleared), then Activate starts it waiting.
void Panza_WaveSpawner::Reset()
{
	m_spawned = 0;
	m_timer = 0.0f;
	m_state = PanzaWaveState_Done;
}

void Panza_WaveSpawner::Activate()
{
	m_state = PanzaWaveState_Waiting;
}

void Panza_WaveSpawner::Init(Race_GameTypePanza* mode)
{
	m_enemyType = 0;
	m_pNode = 0;
	m_interval = 0.0f;
	m_startDelay = 0.0f;
	m_splineUid = 0;
	m_count = 0;
	SlSimdMath::SlMat::Identity().Store(m_matrix);
	m_speed = 0.0f;
	m_tagHash = 0;
	m_timer = 0.0f;
	m_flags = 0;
	m_spawned = 0;
	m_pMode = mode;
	m_state = PanzaWaveState_Done;
}

// One spawner of the phantom named by "tag": its settings are the "<prefix>_..." cells of the
// sheet's first column, it starts at the start of the spline "splineUid".
bool Panza_WaveSpawner::CreateFromDataBase(const char* tag, const char* prefix, char* sheet, unsigned int splineUid)
{
	bool created = false;
	SePtr<SeInstanceSplineNode> spline(static_cast<SeInstanceSplineNode*>(SeApp::ms_pSingleton->FindNodeByUid(splineUid, 1, 1).Get()));
	Worksheet* worksheet;
	Column* column;
	if (spline.Get() != 0 && (worksheet = static_cast<ExcelData*>(0)->GetWorksheet(sheet)) != 0 && (column = worksheet->GetColumnByIndex(0)) != 0)
	{
		char name[256];
		sprintf(name, "%s_%s", prefix, "SpawnDelay");
		const float delay = column->GetFloat(name, 0.0f);
		sprintf(name, "%s_%s", prefix, "SpawnInterval");
		const float interval = column->GetFloat(name, 0.0f);
		sprintf(name, "%s_%s", prefix, "SpawnCount");
		const int count = column->GetInt(name, 0);
		sprintf(name, "%s_%s", prefix, "SpawnType");
		const char* const type = column->GetString(name, "");
		sprintf(name, "%s_%s", prefix, "Speed");
		const float speed = column->GetFloat(name, 0.0f);
		sprintf(name, "%s_%s", prefix, "Difficulty");
		const int difficulty = column->GetInt(name, 0);
		sprintf(name, "%s_%s", prefix, "DieAtEnd");
		const int dieAtEnd = column->GetInt(name, 0);
		sprintf(name, "%s_%s", prefix, "PingPong");
		const int pingPong = column->GetInt(name, 0);
		sprintf(name, "%s_%s", prefix, "LifeSpan");
		const float lifeSpan = column->GetFloat(name, 0.0f);
		const unsigned int enemy = m_pMode->CreateEnemyFromDataBase(sheet, type);
		if (enemy < 12)
		{
			m_interval = interval;
			m_startDelay = delay;
			m_count = count;
			m_enemyType = enemy;
			m_tagHash = Hash(tag);
			m_speed = speed;
			m_lifeSpan = lifeSpan;
			m_splineUid = splineUid;
			m_difficulty = difficulty;
			if (dieAtEnd != 0)
			{
				m_flags |= 2;
			}
			if (pingPong != 0)
			{
				m_flags |= 4;
			}
			SlSimdMath::SlVector4 tangent;
			m_matrix.row[3] = spline->GetSplinePos(0.0f, &tangent);
			created = true;
		}
	}
	return created;
}

bool Panza_WaveSpawner::SpawnObject(unsigned int index)
{
	if (m_pMode == 0)
	{
		return false;
	}
	const int slot = static_cast<int>(m_pMode->FindInactiveObject(m_enemyType));
	if (slot < 0)
	{
		return false;
	}
	Panza_WaveObject& object = m_pMode->m_objects[slot];
	object.OnCreate(static_cast<int>(m_enemyType), m_difficulty);
	object.m_created = static_cast<int>(index);
	object.SetObjectMatrix(m_matrix);
	object.m_splineTimer = 0.0f;
	object.m_splineUid = m_splineUid;
	object.m_splineSpeed = m_speed;
	object.m_flags |= m_flags;
	object.m_life = m_lifeSpan;
	SePtr<SeNodeBase> spline(SeApp::ms_pSingleton->FindNodeByUid(m_splineUid, 1, 1).Get());
	if (spline.Get() != 0)
	{
		object.m_splineSpeed = object.m_splineSpeed / object.GetSplineLength(static_cast<SeInstanceSplineNode*>(spline.Get()));
	}
	return true;
}

void Panza_WaveSpawner::Update(float dt)
{
	PanzaWaveState& state = m_state;
	switch (state)
	{
	case PanzaWaveState_Waiting:
	{
		m_timer = m_timer + dt;
		if (m_startDelay <= m_timer)
		{
			state = PanzaWaveState_Spawning;
			m_timer = m_interval;
		}
		break;
	}
	case PanzaWaveState_Spawning:
	{
		if (static_cast<unsigned int>(m_count) <= m_spawned)
		{
			state = PanzaWaveState_Done;
			return;
		}
		m_timer = m_timer + dt;
		if (m_interval <= m_timer)
		{
			m_timer = 0.0f;
			SpawnObject(m_spawned);
			m_spawned = m_spawned + 1;
		}
		break;
	}
	}
}

// A phantom names its spline per column of the sheet: its tag's row in each column is the prefix
// of one spawner's settings, up to eight of them.
bool Race_GameTypePanza::CreateSpawnersFromPhantom(const TriggerPhantomInstanceNode* phantom, char* sheet)
{
	Worksheet* const worksheet = static_cast<ExcelData*>(0)->GetWorksheet(sheet);
	if (worksheet == 0)
	{
		return false;
	}
	const char* const tag = phantom->GetTag();
	const unsigned int columns = worksheet->m_columnCount < 8 ? worksheet->m_columnCount : 8;
	for (unsigned int i = 0; i < columns; ++i)
	{
		const unsigned int spline = phantom->m_linkUids[i];
		Column* const column = worksheet->GetColumnByIndex(i);
		if (column == 0)
		{
			continue;
		}
		const char* const prefix = column->GetString(tag, "");
		if (prefix == 0 || *prefix == 0)
		{
			SlDebugPrintfNoLevel("CreateSpawnersFromPhantom Failed : %s\n", tag);
		}
		else if (m_spawners[m_spawnerCount].CreateFromDataBase(tag, prefix, sheet, spline))
		{
			++m_spawnerCount;
		}
	}
	return true;
}

// Every trigger phantom directly under the folder makes its spawners; the folder is marked first.
void Race_GameTypePanza::CreateSpawnersFromFolder(SePtr<SeGraphNode> folder)
{
	Worksheet* const worksheet = static_cast<ExcelData*>(0)->GetWorksheet("Panza_1");
	if (worksheet == 0 || worksheet->GetColumnByIndex(0) == 0 || folder.Get() == 0)
	{
		return;
	}
	folder->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	for (SePtr<SeGraphNode> child = folder->m_pFirstChild; child.Get() != 0; child = SePtr<SeGraphNode>(child->m_pNextSibling))
	{
		if (child->IsA(TriggerPhantomInstanceNode::m_SE_RTTI))
		{
			CreateSpawnersFromPhantom(static_cast<TriggerPhantomInstanceNode*>(child.Get()), "Panza_1");
		}
	}
}

// A panza spawner starts empty: an identity transform, no mode or definition, its timers
// and counts cleared, kind 2.
Panza_WaveSpawner::Panza_WaveSpawner()
{
	m_timer = 0.0f;
	m_spawned = 0;
	SlSimdMath::SlMat::Identity().Store(m_matrix);
	m_interval = 0.0f;
	m_startDelay = 0.0f;
	m_state = PanzaWaveState_Done;
	m_speed = 0.0f;
	m_splineUid = 0;
	m_lifeSpan = 0.0f;
	m_count = 0;
	m_enemyType = 0;
	m_pMode = 0;
	m_tagHash = 0;
	m_difficulty = 0;
	m_flags = 0;
}
