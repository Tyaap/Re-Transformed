// The "checkpoint challenge" (question / answer gates) mode. Driving through a question gate raises
// mode event 4, which poses a new sum and stands its three possible answers in the track as cubes
// with trigger volumes; driving through one of them raises mode event 8, which scores it.
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Race_GameTypeCheckpointChallenge.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SlPhysics/Common/SlXML.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/Race/Source/GameEventTypeHashes.h"
#include "Libraries/Race/Source/RacingGame/eRaceModeEvent.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class RacePosition;
class SlXMLAttribute;

static int QuestionScore = 100;     // 0x00B887B0

namespace
{
	// Guessed: the names.
	enum
	{
		kModeEvent_Question = 4,
		kModeEvent_Answer = 8
	};

	const int kRaceEvent_QuestionGate = static_cast<int>(HASH_TargetSmash);
}

void Race_GameTypeCheckpointChallenge::SerialiseModeXmlData(SlXMLAttribute* attribute, unsigned int mode)
{
	const char* sheet = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTuningSheet();
	if (sheet == 0)
	{
		sheet = "CheckPointChallenge";
	}
	if (mode != 0)
	{
		SlXMLAttribute* const section = SlXML::AccessAttribute(attribute, sheet, mode, 1);
		if (section != 0)
		{
			SlXML::AccessS32(section, "QuestionScore", &QuestionScore, mode, 1, 1000);
		}
	}
}
// EnableGameNodes: the base switches the mode's nodes; when they were switched on the mode
// notes that it has to set itself up.
int Race_GameTypeCheckpointChallenge::EnableGameNodes(unsigned int enable)
{
	if (Race_GameTypeBase::EnableGameNodes(enable) == 0)
	{
		return 0;
	}
	if (enable != 0)
	{
		m_nodesEnabled = 1;
	}
	return 1;
}

// The checkpoint challenge's destructor: each of the eight items still shown is removed from the scene,
// the mode resets and the items go.
Race_GameTypeCheckpointChallenge::~Race_GameTypeCheckpointChallenge()
{
	CheckpointChallengeItem* item = m_items;
	int count = 8;
	do
	{
		SeInstanceTransformNode* const node = item->m_pNode.Get();
		if (item->m_shown != 0 && node != 0)
		{
			node->RemoveFromGraph(1);
		}
		++item;
	} while (--count != 0);
	Reset();
}

void Race_GameTypeCheckpointChallenge::AnswerMessage(int racerIndex, int, void* gate)
{
	const Racer* const racer = RaceHandler::GetCar(racerIndex);
	if (racer != 0 && !racer->IsUnderAiControl() && gate != 0)
	{
		SendNetMessage_RaceModeEvent(racerIndex, kModeEvent_Answer, static_cast<SeNodeBase*>(gate)->m_uid, 0);
	}
}

void Race_GameTypeCheckpointChallenge::QuestionMessage(int racerIndex, int, void* gate)
{
	const Racer* const racer = RaceHandler::GetCar(racerIndex);
	if (racer != 0 && !racer->IsUnderAiControl())
	{
		SendNetMessage_RaceModeEvent(racerIndex, kModeEvent_Question, static_cast<SeNodeBase*>(gate)->m_uid, 0);
	}
}

void Race_GameTypeCheckpointChallenge::PlayerAddScore(unsigned int racerIndex, int score)
{
	m_players[racerIndex].m_score += score;
	if (RaceHandler::m_ppCar != 0 && static_cast<int>(racerIndex) >= 0 &&
		static_cast<int>(racerIndex) < RaceHandler::m_iNumCarsInRace)
	{
		const Racer* const racer = RaceHandler::m_ppCar[racerIndex];
		if (racer != 0)
		{
			racer->m_pRacerStats->m_score += score;
		}
	}
}

void Race_GameTypeCheckpointChallenge::ResetScores()
{
	for (int i = 0; i < 8; ++i)
	{
		CheckpointChallengePlayer& player = m_players[i];
		player.m_score = 0;
		player.m_unknown8 = 0;
		player.m_unknown4 = 0;
		player.m_unknown10 = 0;
		player.m_done = 0;
	}
}

void Race_GameTypeCheckpointChallenge::UpdateGameOverCheck()
{
	// over once every player has answered everything
	bool stillPlaying = false;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace)
		{
			const Racer* const racer = RaceHandler::m_ppCar[i];
			if (racer != 0 && racer->m_pRacerStats != 0 && m_players[i].m_done != 1)
			{
				stillPlaying = true;
			}
		}
	}
	if (stillPlaying)
	{
		return;
	}
	SendNetMessage_RaceModeEvent(0, ::eRaceModeEvent_GameWon, 0, 0);
}

// FNV-1 of a 36 character name
unsigned int CheckpointChallenge_HashName(const char* name, unsigned int hash)
{
	for (int i = 0; i < 36; ++i)
	{
		hash = hash * kFnvPrime ^ static_cast<int>(name[i]);
	}
	return hash;
}

void Race_GameTypeCheckpointChallenge::RaceEventInterface(int racerIndex, int event, int param, void* data)
{
	if (RaceHandler::m_ppCar == 0 || racerIndex < 0 || racerIndex >= RaceHandler::m_iNumCarsInRace ||
		RaceHandler::m_ppCar[racerIndex] == 0)
	{
		return;
	}
	if (event == HASH_Checkpoint)
	{
		AnswerMessage(racerIndex, param, data);
	}
	else if (event == kRaceEvent_QuestionGate)
	{
		QuestionMessage(racerIndex, param, data);
	}
}

void Race_GameTypeCheckpointChallenge::ModeUpdate(float)
{
	m_clock += SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	if (m_nodesEnabled != 0 && m_started == 0)
	{
		m_started = 1;
	}
	if (Network_IsNetworkGame())
	{
		Network_AmIHost();
	}
}

// A reset drops the started flag and each item's two nodes, sets the network seed, resets the
// scores and the elapsed time.
void Race_GameTypeCheckpointChallenge::Reset()
{
	m_started = 0;
	for (int i = 0; i < 8; ++i)
	{
		CheckpointChallengeItem& item = m_items[i];
		item.m_pNode = 0;
		item.m_pTrigger = 0;
		item.m_flags = 0;
		item.m_shownTime = 0.0f;
	}
	m_nodesEnabled = 0;
	m_random.Seed(1234);
	ResetScores();
	m_clock = 0.0f;
}

// A new sum: two digits, and which of the three answers is the right one; the other two are one
// out either way.
void Race_GameTypeCheckpointChallenge::GenerateQuestion(SeInstanceTransformNode*)
{
	const unsigned char first = static_cast<unsigned char>(m_random.genrand_u32() & 0xFF) % 10;
	const unsigned char second = static_cast<unsigned char>(m_random.genrand_u32() & 0xFF) % 10;
	const unsigned char pick = static_cast<unsigned char>(m_random.genrand_u32() & 0xFF) % 10;
	m_first = first;
	m_second = second;
	m_questionActive = 1;
	m_result = 0;
	const unsigned int correct = pick % 3;
	const int sum = first + second;
	m_correctIndex = correct;
	m_answers[correct] = sum;
	m_answers[(correct + 1) % 3] = sum + 1;
	m_answers[(correct + 2) % 3] = sum - 1;
}

// The items shown so far leave the scene.
void Race_GameTypeCheckpointChallenge::HideItems()
{
	for (int i = 0; i < 8; ++i)
	{
		CheckpointChallengeItem& item = m_items[i];
		if (item.m_shown != 0 && item.m_pNode.Get() != 0)
		{
			item.m_pNode.Get()->RemoveFromGraph(1);
			item.m_pNode = 0;
			item.m_pTrigger = 0;
			item.m_shownTime = 0.0f;
			item.m_flags = 0;
		}
	}
}

// A racer drove through an answer: it scores if right, and that answer's cube disappears.
void Race_GameTypeCheckpointChallenge::SetAnswer(int racer, int gateUid)
{
	const TriggerPhantomInstanceNode* const gate = static_cast<TriggerPhantomInstanceNode*>(
		TriggerPhantomManager::ms_pSE_RTTI_SINGLETON->FindInstance(gateUid).Get());
	if (gate == 0)
	{
		return;
	}
	const unsigned int answer = gate->m_linkUids[0];
	if (answer == m_correctIndex)
	{
		PlayerAddScore(racer, QuestionScore);
		m_result = 1;
	}
	else
	{
		m_result = 2;
	}
	SeInstanceTransformNode* const node = m_items[answer].m_pNode.Get();
	if (node != 0)
	{
		node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
}

// An item starts with no cube, no trigger and not active.
CheckpointChallengeItem::CheckpointChallengeItem()
{
	m_pNode = 0;
	m_pTrigger = 0;
	m_active = 0;
}

// The item's transform, also its cube's local matrix.
void CheckpointChallengeItem::SetTransform(const SlSimdMath::SlMatrix4& matrix)
{
	SlSimdMath::CopyMatrix(m_transform, matrix);
	SeInstanceTransformNode* const node = m_pNode.Get();
	node->SignalDirty();
	node->m_bLocalChanged = 1;
	SlSimdMath::CopyMatrix(node->m_local, matrix);
}

// The item's trigger volume, under its cube: the volume's message and answer index.
TriggerPhantomInstanceNode* CheckpointChallengeItem::CreateTrigger(unsigned int index, unsigned int definition,
	unsigned int message, int numActivations)
{
	SeDefinitionNode* const found = TriggerPhantomManager::ms_pSE_RTTI_SINGLETON->FindDefinition(definition).Get();
	if (found == 0)
	{
		return 0;
	}
	m_pTrigger = SePtr<TriggerPhantomInstanceNode>(
		static_cast<TriggerPhantomInstanceNode*>(found->Instance(0, m_pNode.Get(), 0).Get()));
	TriggerPhantomInstanceNode* const trigger = m_pTrigger.Get();
	if (trigger == 0)
	{
		return 0;
	}
	trigger->m_messageHashes[0] = message;
	trigger->m_linkUids[0] = index;
	trigger->m_numActivations = numActivations;
	m_active = 1;
	return trigger;
}

// The checkpoint challenge: the track base, its eight items, no question yet, the random state's
// marker, then it resets.
Race_GameTypeCheckpointChallenge::Race_GameTypeCheckpointChallenge()
{
	m_questionActive = 0;
	static_cast<Race_GameTypeBase*>(this)->Reset();
}

// One answer's cube: beside the gate (alternately left and right, four units per step), dropped
// on to whatever is below it, with its trigger volume.
void Race_GameTypeCheckpointChallenge::CreateAnswerItem(unsigned int index, SeDefinitionNode* definition,
	const SlSimdMath::SlMatrix4& gate, int)
{
	using namespace SlSimdMath;
	CheckpointChallengeItem& item = m_items[index];
	item.m_pNode = SePtr<SeInstanceTransformNode>(static_cast<SeInstanceTransformNode*>(
		definition->Instance(0, static_cast<SeInstanceNode*>(RaceHandler::m_pTrack->m_pRoot.Get()), 0).Get()));
	if (item.m_pNode.Get() == 0)
	{
		return;
	}
	SlMatrix4 transform;
	const SlVec right(gate.row[0]);
	const SlVec up(gate.row[1]);
	transform.row[0] = gate.row[0];
	transform.row[1] = gate.row[1];
	transform.row[2] = gate.row[2];
	float side = static_cast<float>((index + 1) >> 1) * 4.0f;
	if ((index & 1) == 0)
	{
		side = -side;
	}
	SlVector4 position;
	(SlVec::Splat(side) * right + SlVec(gate.row[3])).Store(position);
	position.W() = 1.0f;
	transform.row[3] = position;
	const SlVector4 direction = (SlVec(cZero) - up) * SlVec::Splat(5.0f);
	SlCollisionWorld& world = SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world;
	SlCollisionRay ray;
	world.Add(&ray);
	if (ray.RayCast(transform.row[3], direction, 0xFFFFFFFF, 0, 0, 0.0f, 0xFFFFFFFF) != 0)
	{
		(SlVec(ray.m_pResults->m_point) + up).Store(position);
		position.W() = 1.0f;
		transform.row[3] = position;
	}
	world.Remove(&ray);
	item.SetTransform(transform);
	if (item.m_pNode.Get() != 0)
	{
		item.CreateTrigger(index, CheckpointChallenge_HashName("CheckpointChallenge_Collision_Answer", kFnvOffsetBasis),
			HASH_Checkpoint, 1);
	}
}

// The three answers' cubes around a gate.
void Race_GameTypeCheckpointChallenge::CreateAnswerItems(SeInstanceTransformNode* gate)
{
	const char* const kCube = "assets/default/track_furniture/scenes/primcube_entity.mb:se_entity_root_primcube.model";
	const SlSimdMath::SlMatrix4& world = gate->m_world;
	SeDefinitionNode* const first = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(kCube).Get();
	SeDefinitionNode* const second = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(kCube).Get();
	SeDefinitionNode* const third = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(kCube).Get();
	if (first != 0 && second != 0 && third != 0)
	{
		CreateAnswerItem(0, first, world, m_answers[0]);
		CreateAnswerItem(1, second, world, m_answers[1]);
		CreateAnswerItem(2, third, world, m_answers[2]);
	}
}

// A racer drove through a question gate: the old answers go, and the gate's linked node is where
// the new question's stand.
void Race_GameTypeCheckpointChallenge::SetQuestion(int, int gateUid)
{
	const TriggerPhantomInstanceNode* const gate = static_cast<TriggerPhantomInstanceNode*>(
		TriggerPhantomManager::ms_pSE_RTTI_SINGLETON->FindInstance(gateUid).Get());
	if (gate == 0)
	{
		return;
	}
	SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(gate->m_links[0].Get());
	if (target == 0)
	{
		return;
	}
	const SePtr<SeInstanceTransformNode> held(target);
	HideItems();
	GenerateQuestion(target);
	CreateAnswerItems(target);
}

// 0x0077AE30 folded on PC with Race_GameTypeAllStarsMechanic::LoadedInit
void Race_GameTypeCheckpointChallenge::LoadedInit()
{
	this->::Race_GameTypeBase::LoadedInit();
}

// A race mode event from the network: 4 is a racer's question gate, 8 a racer's answer; the base
// class handles every event too.
void Race_GameTypeCheckpointChallenge::OnNetMessage_RaceModeEvent(int racer, int event, int data, int extra)
{
	switch (event)
	{
	case ::eRaceModeEvent_GameWon:
		// guessed name: release-empty (its debug output stripped); the call keeps case 1 as its own label (f343)
		DebugModeCompleted();
		break;
	case kModeEvent_Question:
		SetQuestion(racer, data);
		break;
	case kModeEvent_Answer:
		SetAnswer(racer, data);
		break;
	}
	Race_GameTypeBase::OnNetMessage_RaceModeEvent(racer, event, data, extra);
}

void Race_GameTypeCheckpointChallenge::Init()
{
	Reset();
}

// 0x007984F0: forwards to Race_GameTypeBase::UpdateCurrentPositions (0x0071D2C0)
void Race_GameTypeCheckpointChallenge::UpdateCurrentPositions(RacePosition* positions)
{
	this->::Race_GameTypeBase::UpdateCurrentPositions(positions);
}
