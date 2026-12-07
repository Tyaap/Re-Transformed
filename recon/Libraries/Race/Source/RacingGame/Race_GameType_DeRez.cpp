
#include "Libraries/Navigation/Game/Source/NavObjectInfo.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_DeRez.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlPhysics/Common/SlXML.h"
#include "cFrontEndManager.h"
#include "RacePosition.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

#include <math.h>
#include <string.h>
#include "GameStringHashes.h"

#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Race_GameTypeBase.h"
#include "Track.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Race_GameTypeTrackBase.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SeSceneGraph/Common/SeLocator.h"
#include "Libraries/Race/Source/GameEventTypeHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SlXMLAttribute;

// The saved tuning values of this file's setup classes (the XML names are the original strings).
// The generated classes have no member names for these values; the XML names are the original strings.

static float startDelay = 4.0f;                           // 0x00B8B080
static float minSpeed = 0.5f;                           // 0x00B8B084
static float maxSpeed = 1.5f;                           // 0x00B8B088
static float accelerationTime = 3600.0f;                        // 0x00B8B08C
static float mineTime = 5.0f;                           // 0x00B8B090
float g_Race_GameTypeDeRez_00B8B094 = 80.0f;                          // 0x00B8B094
float g_Race_GameTypeDeRez_00B8B0E0 = 1.0f;                           // 0x00B8B0E0  (1, the sway phase step)
float g_Race_GameTypeDeRez_00B8B0E4 = 4.0f;                           // 0x00B8B0E4  (4, the mine spacing)
unsigned int g_Race_GameTypeDeRez_folderLaps = 3;   // 0x00B8B0E8 the laps with a folder of objects
static unsigned int DerezTotalMines = 8;                       // 0x00B8B098
static float mineTimeInterval = 10.0f;    // 0x00B8B09C

namespace
{
	const double kHitRadiusSquared = 1600.0;
	const float kHitSlowTime = 5.0f;
	const float kHitSlowFactor = 0.5f;

	const float kLine_LookAhead = 10.5f;
	const float kLine_Ease = 0.1f;

	const unsigned int kNumMines = 0x40;
	const int kEvent_HitTrackObject = static_cast<int>(HASH_TargetSmash);
	const float kMine_DropHeight = 100.0f;
	const float kMine_DropHeightStep = 10.0f;
	const float kSwayWidth = 0.45f;
	const char* const kExplosion = "SeDefinitionParticleSystem_Crate_A_EXP";
}

// The mines (a block of 0x40 triggers of 0x560 bytes: the node, the matrix, the flags and the life). A wave (every
// mineTimeInterval) drops DerezTotalMines mines ahead of the leader while the line is behind it: from MinesDistance
// on, every 4 m, swaying across the track by 0.45 of its width times the sine of a phase (a step of 1 a mine), 1 m
// up and onto the track surface. A dropped mine takes the first free trigger: it is shown, lives mineTime +-2 s
// (random seed) and falls into place from 100 m (+10 m a mine of the wave) above. Each frame a live mine moves at
// most 3 m towards its place; at the end of its life it blows up (the crate explosion) and goes away (1000 m up,
// hidden).

void Race_GameTypeDeRez::SerialiseModeXmlSheet(SlXMLAttribute* parent, unsigned int flags)
{
	if (parent != 0)
	{
		SlXML::AccessF32(parent, "startDelay", &startDelay, flags, 0.0f, 600.0f, 0.01f);
		SlXML::AccessF32(parent, "minSpeed", &minSpeed, flags, 0.01f, 10.0f, 0.01f);
		SlXML::AccessF32(parent, "maxSpeed", &maxSpeed, flags, 0.01f, 10.0f, 0.01f);
		SlXML::AccessF32(parent, "accelerationTime", &accelerationTime, flags, 1.0f, 1000.0f, 1.0f);
		SlXML::AccessU32(parent, "DerezTotalMines", &DerezTotalMines, flags, 1, 100);
		SlXML::AccessF32(parent, "MinesDistance", &g_Race_GameTypeDeRez_00B8B094, flags, 10.0f, 600.0f, 1.0f);
		SlXML::AccessF32(parent, "mineTime", &mineTime, flags, 1.0f, 600.0f, 1.0f);
		SlXML::AccessF32(parent, "mineTimeInterval", &mineTimeInterval, flags, 1.0f, 600.0f, 1.0f);
	}
}

void Race_GameTypeDeRez::SerialiseModeXmlData(SlXMLAttribute* parent, unsigned int flags)
{
	const char* sheet = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTuningSheet();
	if (sheet == 0)
	{
		sheet = "De-Rez";
	}
	if (flags != 0)
	{
		SlXMLAttribute* const group = SlXML::AccessAttribute(parent, sheet, flags, 1);
		SerialiseModeXmlSheet(group, flags);
	}
}

int Race_GameTypeDeRez::EnableGameNodes(unsigned int enable)
{
	if (Race_GameTypeBase::EnableGameNodes(enable) == 0)
	{
		return 0;
	}
	if (enable != 0)
	{
		m_nodesOn = 1;
	}
	return 1;
}

// (the PC build only measures the racer against the line: the elimination itself is gone)
void Race_GameTypeDeRez::CheckRacerElimination(unsigned int index)
{
	Racer* const racer = RaceHandler::GetCar(static_cast<int>(index));
	if (racer == 0)
	{
		return;
	}
	const NavRacingLineTracker* const tracker = &racer->m_lineTracker;
	if (tracker != 0)
	{
		using namespace SlSimdMath;
		const SlVec offset = SlVec(racer->GetPhysPosition()) - SlVec(m_line.m_position);
		const float distanceSq = LengthSq3(offset).X();
		if (distanceSq < 1600.0)
		{
			// the racer's speed along the line is worked out and not used
			const float along = Dot3(SlVec(m_line.m_velocity), offset).X();
		}
	}
}

// the shown track objects are drawn four times their size
void Race_GameTypeDeRez::UpdateTrackObjects()
{
	using namespace SlSimdMath;
	for (unsigned int i = 0; i < m_numObjects; ++i)
	{
		GameTypeRace_Trigger& object = m_objects[i];
		if ((object.m_playState & 1) == 0)
		{
			continue;
		}
		// the object's matrix scaled by 4 (the scale matrix times it)
		const float s = 4.0f;
		const SlVec r0 = SlVec(s, 0.0f, 0.0f, 0.0f);
		const SlVec r1 = SlVec(0.0f, s, 0.0f, 0.0f);
		const SlVec r2 = SlVec(0.0f, 0.0f, s, 0.0f);
		const SlVec r3 = SlVec(cWAxis);
		const SlMatrix4& matrix = object.m_matrix;
		const SlVec o0 = (SplatW(r0) * matrix.row[3] + SplatY(r0) * matrix.row[1]) + (SplatZ(r0) * matrix.row[2] + SplatX(r0) * matrix.row[0]);
		const SlVec o1 = (SplatW(r1) * matrix.row[3] + SplatY(r1) * matrix.row[1]) + (SplatZ(r1) * matrix.row[2] + SplatX(r1) * matrix.row[0]);
		const SlVec o2 = (SplatW(r2) * matrix.row[3] + SplatY(r2) * matrix.row[1]) + (SplatZ(r2) * matrix.row[2] + SplatX(r2) * matrix.row[0]);
		const SlVec o3 = (SplatW(r3) * matrix.row[3] + SplatY(r3) * matrix.row[1]) + (SplatZ(r3) * matrix.row[2] + SplatX(r3) * matrix.row[0]);
		SlMatrix4R scaled;
		o0.Store(scaled.row[0]);
		o1.Store(scaled.row[1]);
		o2.Store(scaled.row[2]);
		o3.Store(scaled.row[3]);
		object.SetObjectMatrix(scaled.AsMatrix4());
	}
}

// how far the line is from the racer
float Race_GameTypeDeRez::GetderezDistance(unsigned int index)
{
	float distance = 0.0f;
	Racer* const racer = RaceHandler::GetCar(static_cast<int>(index));
	if (racer != 0)
	{
		distance = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(m_line.m_position) - SlSimdMath::SlVec(racer->GetPhysPosition()))).X();
	}
	return distance;
}

// a track object the line passes (within 40 and behind it) is hit, and slows the line down
void Race_GameTypeDeRez::CheckObjectCollision()
{
	for (unsigned int i = 0; i < m_numObjects; ++i)
	{
		GameTypeRace_Trigger& object = m_objects[i];
		if ((object.m_playState & 2) != 0)
		{
			continue;
		}
		const SlSimdMath::SlVec offset = SlSimdMath::SlVec(object.m_matrix.row[3]) - SlSimdMath::SlVec(m_line.m_position);
		if (SlSimdMath::LengthSq3(offset).X() < kHitRadiusSquared &&
			SlSimdMath::Dot3(SlSimdMath::SlVec(m_line.m_velocity), offset).X() < 0.0f)
		{
			m_line.m_slowFactor = kHitSlowFactor;
			m_line.m_slowTime = kHitSlowTime;
			object.m_playState |= 2;
		}
	}
}

// A wall's or a mine's trigger gets its collision phantom; the kind of the phantom is returned.

unsigned int Race_GameTypeDeRez::AddPhantomForType(GameTypeRace_Trigger* triggers, int index, const char* name)
{
	unsigned int definition = 0;
	unsigned int message = 0;
	if (_stricmp(name, "Derez_Wall") == 0)
	{
		definition = SlStringIdHash<21>::Calc("Derez_Collision_Wall", kFnvOffsetBasis);
		message = HASH_TargetSmash;
	}
	if (_stricmp(name, "Derez_Mine") == 0)
	{
		definition = SlStringIdHash<21>::Calc("Derez_Collision_Mine", kFnvOffsetBasis);
		message = HASH_Checkpoint;
	}
	triggers[index].SetupPhantom(index, definition, message, 0, 0);
	return definition;
}

void DeRezLine::Reset()
{
	m_lookAhead = 0x14;
	m_targetWaypoint = static_cast<unsigned int>(-10);
	m_navObjectInfo.Setup(::eNavObjectType_Racer, 1.5f, -5.0f, 300.0f, 0x441, 0.0f);
	m_speed = minSpeed;
	m_velocity = g_SlVector4_Zero;
	m_fadeTime = 0.0f;
	m_slowFactor = 1.0f;
	m_slowTime = 0.0f;
}

void DeRezLine::Move(float dt)
{
	if (!(startDelay < RaceHandler::m_RaceTime.m_fTime))
	{
		return;
	}
	NavRacingLineLocation location;
	float along;
	GetPointDownRacingLine(kLine_LookAhead, &location, &along, 0, 0);
	const SlSimdMath::SlVector4 middle = location.GetPointOnCrossSection(0.5f, 0);
	location.GetTrackUp(&m_crossSection);
	location.GetTrackDir(&m_trackDir);
	location.GetTrackSide(&m_trackUp);
	m_trackWidth = location.GetTrackWidth();

	using namespace SlSimdMath;
	SlVector4& position = m_position;
	SlVector4& velocity = m_velocity;
	const SlVec v(velocity);
	SlVec way = SlVec(middle) - position;
	if (Dot3(v, way).X() < 0.0f)
	{
		way = v;
	}
	float speed = m_speed;
	if (m_slowTime > 0.0f)
	{
		m_slowTime = m_slowTime - dt;
		speed = m_slowFactor * speed;
		if (m_slowTime < 0.0f)
		{
			m_slowFactor = 1.0f;
		}
	}
	const SlVector4 target = Normalise3(way) * SlVec::Splat(speed);
	velocity.X() = velocity.X() + (target.X() - velocity.X()) * kLine_Ease;
	velocity.Y() = velocity.Y() + (target.Y() - velocity.Y()) * kLine_Ease;
	velocity.Z() = velocity.Z() + (target.Z() - velocity.Z()) * kLine_Ease;
	(SlVec(velocity) + position).Store(position);
	m_position.W() = 1.0f;
	UpdatePosition(m_position, 0);
}

void Race_GameTypeDeRez::Reset()
{
	m_swayPhase = 0.0f;
	m_started = 0;
	m_nodesOn = 0;
	m_mineTimer = 0.0f;
	m_numObjects = 0;
	m_objectsReady = 0;
	m_line.Reset();
}

bool DeRezLine::SetStartPos()
{
	SlSimdMath::SlMatrix4 grid;
	if (!RaceHandler::m_pTrack->GetGridPosition(0, grid))
	{
		return false;
	}
	const SlSimdMath::SlVector4 position = grid.row[3];
	FindRacingLineParams params;
	params.m_position = SlSimdMath::SlVector4(position);
	PickRandomSafeRacingLine(params);
	m_position = position;
	return true;
}

Race_GameTypeDeRez::Race_GameTypeDeRez()
{
	static_cast<Race_GameTypeBase*>(this)->Reset();
}

// RaceEventInterface: a racer hitting track object N (0xC17A3014) blows the object up, sends mine N away and marks the
// object shown; hitting mine N (0x68982E18) blows the mine up and hides it, then marks it live again (both as compiled).
void Race_GameTypeDeRez::RaceEventInterface(int racer, int event, int index, void*)
{
	if (RaceHandler::GetCar(racer) == 0)
	{
		return;
	}
	if (event == kEvent_HitTrackObject)
	{
		if ((m_objects[index].m_playState & 1) != 0)
		{
			InstanceParticles(const_cast<char*>(kExplosion), m_objects[index].m_matrix, 0);
		}
		SlSimdMath::SlVec(_mm_setr_ps(0.0f, 1000.0f, 0.0f, 0.0f)).Store(m_mines[index].m_matrix.row[3]);
		m_mines[index].SetObjectMatrix(m_mines[index].m_matrix);
		m_objects[index].m_playState |= 1;
	}
	else if (event == HASH_Checkpoint)
	{
		if ((m_mines[index].m_playState & 1) != 0)
		{
			InstanceParticles(const_cast<char*>(kExplosion), m_mines[index].m_matrix, 0);
			SeNodeBase* const node = m_mines[index].m_node.Get();
			m_mines[index].m_playState &= ~1;
			if (node != 0)
			{
				node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
			}
		}
		m_mines[index].m_playState |= 1;
	}
}

void Race_GameTypeDeRez::TriggerMine(unsigned int wave, SlSimdMath::SlMatrix4& matrix)
{
	for (unsigned int i = 0; i < kNumMines; ++i)
	{
		if ((m_mines[i].m_playState & 1) != 0)
		{
			continue;
		}
		const float spread = m_random.genrand_f32(-2.0f, 2.0f);
		SeNodeBase* const node = m_mines[i].m_node.Get();
		node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
		m_mines[i].m_timeLeft = mineTime + spread;
		SlSimdMath::SlVector4 position = matrix.row[3];
		position.Y() = position.Y() + kMine_DropHeight + static_cast<float>(wave) * kMine_DropHeightStep;
		m_mines[i].m_matrix = matrix;
		m_mines[i].m_matrix.row[3].W() = 1.0f;
		SlSimdMath::SlMatrix4 start = m_mines[i].m_matrix;
		start.row[3] = position;
		m_mines[i].SetObjectMatrix(start);
		m_mines[i].m_playState |= 1;
		return;
	}
}

// the line starts once it found its place on the grid, then moves and hits
void Race_GameTypeDeRez::UpdateDeRezLine(float delta)
{
	if (!m_started)
	{
		if (m_line.SetStartPos())
		{
			m_started = 1;
		}
		if (!m_started)
		{
			return;
		}
	}
	m_line.Move(delta);
	const unsigned int racers = static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers);
	for (unsigned int i = 0; i < racers; ++i)
	{
		CheckRacerElimination(i);
	}
	CheckObjectCollision();
}

void Race_GameTypeDeRez::TriggerMineWave(float dt)
{
	m_mineTimer = dt + m_mineTimer;
	if (!(mineTimeInterval < m_mineTimer))
	{
		return;
	}
	m_mineTimer = 0.0f;
	const unsigned int leader = static_cast<unsigned int>(RaceHandler::m_pRacePositions->m_racer);
	Racer* const racer = RaceHandler::GetCar(static_cast<int>(leader));
	if (!(GetderezDistance(leader) > 0.0f))
	{
		return;
	}
	float ahead = 0.0f;
	for (unsigned int i = 0; i < DerezTotalMines; ++i)
	{
		SlSimdMath::SlVector4 position = SlSimdMath::SlVec(racer->GetPhysPosition());
		NavRacingLineLocation location;
		if (!Race_GameTypeTrackBase::GetTrackBeyondRacer(leader, g_Race_GameTypeDeRez_00B8B094 + ahead, location, position))
		{
			continue;
		}
		const float sway = location.GetTrackWidth() * kSwayWidth * sinf(m_swayPhase);
		const float along = 0.0f;                        // adds a zero offset along the track
		SlSimdMath::SlVector4 up;
		SlSimdMath::SlVector4 dir;
		SlSimdMath::SlVector4 cross;
		location.GetTrackSide(&up);
		location.GetTrackDir(&dir);
		location.GetTrackUp(&cross);
		position = SlSimdMath::SlVec::Splat(sway) * SlSimdMath::SlVec(up) + SlSimdMath::SlVec(position) + SlSimdMath::SlVec::Splat(along) * SlSimdMath::SlVec(dir);
		position.Y() = position.Y() + 1.0f;
		SlSimdMath::SlMatrix4A matrix = GetTrackIntersect(position, up, cross, dir);
		TriggerMine(i, matrix.AsMatrix4());
		ahead = g_Race_GameTypeDeRez_00B8B0E4 + ahead;
		m_swayPhase = m_swayPhase + g_Race_GameTypeDeRez_00B8B0E0;
	}
}

// Walls and mines are both the same cube's definition. Only the pointer is returned: the entity
// manager keeps its own reference.
SeDefinitionNode* Race_GameTypeDeRez::FindObjectDefinition(const char* name)
{
	const char* path = 0;
	if (_stricmp(name, "Derez_Wall") == 0)
	{
		path = "assets/default/track_furniture/scenes/primcube_entity.mb:se_entity_root_primcube.model";
	}
	if (_stricmp(name, "Derez_Mine") == 0)
	{
		path = "assets/default/track_furniture/scenes/primcube_entity.mb:se_entity_root_primcube.model";
	}
	if (path == 0)
	{
		return 0;
	}
	return SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(path).Get();
}

// Every locator in a lap's folder places one object, its tag naming the definition. The folder itself gets shown.
void Race_GameTypeDeRez::SetupTrackObjectsByLap(SePtr<SeInstanceNode > folder, unsigned int lap)
{
	if (folder.Get() == 0)
	{
		return;
	}
	folder.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	SePtr<SeGraphNode > child = folder->m_pFirstChild;
	while (child.Get() != 0)
	{
		if (child->IsA(SeInstanceLocatorNode::m_SE_RTTI) && m_numObjects < 0x100)
		{
			SeInstanceTransformNode* const locator = static_cast<SeInstanceTransformNode*>(child.Get());
			const char* const tag = child->GetTag();
			SeInstanceNode* const root = static_cast<SeInstanceNode*>(RaceHandler::m_pTrack->m_pRoot.Get());
			GameTypeRace_Trigger& object = m_objects[m_numObjects];
			const SePtr<SeInstanceNode > instance = FindObjectDefinition(tag)->Instance(0, root, 0);
			object.m_node = instance;
			if (object.m_node.Get() != 0)
			{
				AddPhantomForType(m_objects, m_numObjects, tag);
				locator->SignalDirty();
				locator->m_bLocalChanged = 1;
				object.m_matrix = locator->m_local;
				SeInstanceTransformNode* const placed = static_cast<SeInstanceTransformNode*>(object.m_node.Get());
				placed->SignalDirty();
				placed->m_bLocalChanged = 1;
				locator->SignalDirty();
				locator->m_bLocalChanged = 1;
				placed->m_local = locator->m_local;
				object.m_poolDelay = lap;
				object.m_unknown373 = 1;
				++m_numObjects;
			}
		}
		child = child->m_pNextSibling;
	}
}

// The objects of each lap are in the track's folder <name>/Lap<n>/. Returns how many objects there are now.
int Race_GameTypeDeRez::SetupTrackObjectsByFolder(char* name)
{
	for (unsigned int lap = 0; lap < g_Race_GameTypeDeRez_folderLaps; ++lap)
	{
		char subFolder[1024];
		sprintf(subFolder, "Lap%d/", lap + 1);
		SetupTrackObjectsByLap(FindTrackFolder(name, subFolder), lap);
	}
	return static_cast<int>(m_numObjects);
}

// 0x0077AE30 folded on PC with Race_GameTypeAllStarsMechanic::LoadedInit
void Race_GameTypeDeRez::LoadedInit()
{
	this->::Race_GameTypeBase::LoadedInit();
}

// 0x0078FAD0 folded on PC with Race_GameTypeCheckpointChallenge::Init
void Race_GameTypeDeRez::Init()
{
	Reset();
}

// 0x007984F0 folded on PC with Race_GameTypeCheckpointChallenge::UpdateCurrentPositions
void Race_GameTypeDeRez::UpdateCurrentPositions(RacePosition* positions)
{
	this->::Race_GameTypeBase::UpdateCurrentPositions(positions);
}

void Race_GameTypeDeRez::UpdateTrackObstacles(float dt)
{
	static float speed = 3.0f;                                              // 0x00B8B0EC
	using namespace SlSimdMath;
	TriggerMineWave(dt);
	for (unsigned int i = 0; i < kNumMines; ++i)
	{
		GameTypeRace_Trigger& mine = m_mines[i];
		if ((mine.m_playState & 1) == 0)
		{
			continue;
		}
		const SeInstanceTransformNode* const node = static_cast<const SeInstanceTransformNode*>(mine.m_node.Get());
		if (node != 0)
		{
			const SlVec d = SlVec(mine.m_matrix.row[3]) - node->m_local.row[3];
			float step = Sqrt(Dot3(d, d)).X();
			if (step > speed)
			{
				step = speed;
			}
			const SlVec n = SplatX(InvLength(Dot3(d, d)));
			SlMatrix4R matrix;
			SlVec(node->m_local.row[0]).Store(matrix.row[0]);
			SlVec(node->m_local.row[1]).Store(matrix.row[1]);
			SlVec(node->m_local.row[2]).Store(matrix.row[2]);
			SetW(ClearW(n * d * SplatX(SlVec(_mm_load_ss(&step)))) + node->m_local.row[3], SlVec(cOne)).Store(matrix.row[3]);
			mine.SetObjectMatrix(matrix.AsMatrix4());
		}
		if (mine.m_timeLeft > 0.0f)
		{
			mine.m_timeLeft = mine.m_timeLeft - dt;
		}
		else
		{
			mine.m_playState &= ~1;
			InstanceParticles(const_cast<char*>(kExplosion), mine.m_matrix, 0);
			SlSimdMath::SlVec(_mm_setr_ps(0.0f, 1000.0f, 0.0f, 0.0f)).Store(mine.m_matrix.row[3]);
			mine.SetObjectMatrix(mine.m_matrix);
			SeNodeBase* const shown = mine.m_node.Get();
			if (shown != 0)
			{
				shown->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
			}
		}
	}
}

// Each mine gets its instance under the track's root (hidden, at the origin) and its collision phantom.
void Race_GameTypeDeRez::SetupMines()
{
	SeDefinitionNode* const definition = FindObjectDefinition("Derez_Mine");
	if (definition == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < kNumMines; ++i)
	{
		GameTypeRace_Trigger& mine = m_mines[i];
		mine.m_node = definition->Instance(0, static_cast<SeInstanceNode*>(RaceHandler::m_pTrack->m_pRoot.Get()), 0);
		if (mine.m_node.Get() != 0)
		{
			AddPhantomForType(m_mines, i, "Derez_Mine");
			SlSimdMath::SlMat::Identity().Store(mine.m_matrix);
			mine.SetObjectMatrix(mine.m_matrix);
			mine.m_node.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
			mine.m_poolDelay = 0;
			mine.m_unknown373 = 1;
		}
	}
}

// The de-rez mode: the track base, its racing line tracker, three values set to 0, 0.5 and 0, its 0x100 triggers and 0x40
// more (0x560 bytes each) made in place, then it resets.

DeRezLine::DeRezLine()
{
	m_fadeTime = 0.0f;
	m_speed = 0.5f;
	m_unknown1F8 = 0.0f;
}

void Race_GameTypeDeRez::ModeUpdate(float dt)
{
	Race_GameTypeBase::ModeUpdate(dt);
	float ramp = RaceHandler::m_RaceTime.m_fTime / accelerationTime;
	if (ramp < 0.0f)
	{
		ramp = 0.0f;
	}
	else if (ramp > 1.0f)
	{
		ramp = 1.0f;
	}
	float& speed = m_line.m_speed;
	speed = ramp * (maxSpeed - minSpeed) * dt + speed;
	if (maxSpeed < speed)
	{
		speed = maxSpeed;
	}
	if (speed < minSpeed)
	{
		speed = minSpeed;
	}
	if (m_nodesOn != 0 && m_objectsReady == 0)
	{
		m_numObjects = 0;
		if (SetupTrackObjectsByFolder(const_cast<char*>("DeRez1")) != 0)
		{
			SetupMines();
			m_objectsReady = 1;
		}
	}
	if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
	{
		UpdateDeRezLine(dt);
		UpdateTrackObjects();
		UpdateTrackObstacles(dt);
	}
}

// 0x007A9BC0: forwards to Race_GameTypeBase::OnNetMessage_RaceModeEvent (0x0071D650)
void Race_GameTypeDeRez::OnNetMessage_RaceModeEvent(int racer, int event, int value, int extra)
{
	this->::Race_GameTypeBase::OnNetMessage_RaceModeEvent(racer, event, value, extra);
}
