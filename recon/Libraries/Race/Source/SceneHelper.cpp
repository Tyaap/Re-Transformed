#include "Libraries/Race/Source/SceneHelper.h"
#include "CSizedStringGen.inl"

#include "CSizedStringGen.h"
#include "CurrentKeyFrameState.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "GameDatabase.h"
#include "GrandPrixTournament.h"
#include "PartyManager.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SlInput/Common/SlInput.h"
#include "Libraries/Race/Source/RacingGame/Track.h"

#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/Frontend/cFrontEndScene.h"
#include "DisplayListNode.h"
#include "TimeTrialPlayer.h"
#include "ToolSceneManager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "Finisher.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/UIDataFunctions.h"
#include <float.h>
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// CSceneHelper drives one SumoTool scene of the results and standings screens: it keeps the
// scene name, the object it waits on, an optional display list and the
// racer index of each row (ten rows). Objects are addressed as "<scene>\<object>" and the
// per row ones as "<scene>\<prefix><row>" (rows count from 1, the last row is filled first).
// The names of the functions come from the console build
// symbols (CSceneHelper's members and the UI data functions, matched by behaviour); the member
// names, the k* constants and the locals are descriptive guesses.

namespace
{
	const int kNoRacer = 0xFF;
	const int kNumRows = 10;
	const unsigned int kNoFocus = 8;
	const unsigned int kFrontEndFocus = 1;

	// grand prix standings: points, then time
	struct StandingsEntry
	{
		int racer;
		unsigned int points;
		float time;
	};
}

// RaceHandler::GetCar with the "no racer" index
// kept: a static function of the original
static Racer* GetRacer(int index)
{
	if (index == kNoRacer)
	{
		return 0;
	}
	return RaceHandler::GetCar(index);
}

// GetSceneManager: the SumoTool manager's scene manager
SceneManager* GetSceneManager()
{
	return static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
}

const char* CreateStringFromTimeMS(float time, bool hideZeroMinutes, bool thousandths)
{
	static char szBuffer[256];                                              // 0x00C52070
	bool negative = false;
	if (time < 0.0f)
	{
		time = -time;
		negative = true;
	}
	const int ms = static_cast<int>(time * 1000.0f);
	const int totalSeconds = ms / 1000;
	int minutes = totalSeconds / 60;
	int seconds = totalSeconds % 60;
	const int hundredths = ms / 10 % 100;
	const int fraction = ms - totalSeconds * 1000;
	if (hideZeroMinutes && minutes == 0)
	{
		if (negative)
		{
			seconds = -seconds;
		}
		if (thousandths)
		{
			sprintf(szBuffer, "%02d.%03d", seconds, fraction);
		}
		else
		{
			sprintf(szBuffer, "%02d.%02d", seconds, hundredths);
		}
		return szBuffer;
	}
	if (negative)
	{
		minutes = -minutes;
	}
	if (thousandths)
	{
		sprintf(szBuffer, "%d:%02d.%03d", minutes, seconds, fraction);
	}
	else
	{
		sprintf(szBuffer, "%d:%02d.%02d", minutes, seconds, hundredths);
	}
	return szBuffer;
}

const char* CreateStringFromTimeOffsetMS(float time)
{
	static char szBuffer[256];                                              // 0x00C52170
	bool negative = false;
	if (time < 0.0f)
	{
		time = -time;
		negative = true;
	}
	const int ms = static_cast<int>(time * 1000.0f);
	int seconds = ms / 1000;
	const int fraction = ms - seconds * 1000;
	if (negative)
	{
		seconds = -seconds;
	}
	if (ms == 0)
	{
		sprintf(szBuffer, "");
	}
	else if (seconds == 0 && negative)
	{
		sprintf(szBuffer, "-0.%03d", fraction);
	}
	else
	{
		sprintf(szBuffer, "%+d.%03d", seconds, fraction);
	}
	return szBuffer;
}

unsigned int HashSceneObjectName(const char* scene, const char* object)
{
	char name[256];
	sprintf_s(name, sizeof(name), "%s\\%s", scene, object);
	return Hash(name);
}

RacerInfo* GetRacerInfoForCar(int index)
{
	Racer* const racer = GetRacer(index);
	if (racer != 0)
	{
		return racer->m_pRacerInfo;
	}
	return 0;
}

void ReleaseFocus(unsigned int& focus)
{
	if (focus == kNoFocus)
	{
		return;
	}
	if (PopUpManager::ms_pSE_RTTI_SINGLETON->IsPopUpDisplayed() != 0)
	{
		PopUpManager::ms_pSE_RTTI_SINGLETON->SetReturnFocus(focus);
		focus = kNoFocus;
		return;
	}
	SlInput::SetFocusChannel(focus);
	focus = kNoFocus;
}

bool InputSkip(unsigned int device, unsigned int controllers, unsigned int playSound)
{
	if (Network_IsNetworkGame())
	{
		return false;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->UpdateControllers(controllers, true);
	if ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(device) & ::cFrontEndManager::Button_Accept) == 0)
	{
		return false;
	}
	if (playSound != 0)
	{
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
	}
	return true;
}

namespace
{
	// kept: the qsort callback, a real function of the original (0x00859740)
	int __cdecl CompareStandings(const void* a, const void* b)
	{
		const StandingsEntry* const first = static_cast<const StandingsEntry*>(a);
		const StandingsEntry* const second = static_cast<const StandingsEntry*>(b);
		if (first->points > second->points)
		{
			return -1;
		}
		if (first->points < second->points)
		{
			return 1;
		}
		if (first->time < second->time)
		{
			return -1;
		}
		return first->time > second->time ? 1 : 0;
	}
}

// orders the rows by grand prix points (then time) and records the round's standings
void CSceneHelper::SortPlayersForGandPrixStandings()
{
	StandingsEntry entries[kNumRows];
	for (int i = RaceHandler::m_iNumActiveRacers - 1; i >= 0; --i)
	{
		Racer* const racer = GetRacer(i);
		if (racer != 0 && racer->m_pRacerInfo != 0)
		{
			entries[i].time = GrandPrixTournament::GetRacerTime(i, -1);
			entries[i].points = GetRacerPointsTotal(GetRacer(i));
			entries[i].racer = i;
		}
	}
	qsort(entries, RaceHandler::m_iNumActiveRacers, sizeof(StandingsEntry), CompareStandings);
	for (unsigned int row = 0; row < static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers); ++row)
	{
		m_order[row] = entries[row].racer;
		GrandPrixTournament::SetRoundStandingsPosition(row, entries[row].racer, GrandPrixTournament::m_CurrentRound - 1);
	}
}

// the rows in finishing order
void CSceneHelper::PopulatePlayerData()
{
	int* order = m_order;
	for (int row = 0; row < kNumRows; ++row)
	{
		order[row] = -1;
	}
	for (int row = 0; row < RaceHandler::m_iNumActiveRacers; ++row)
	{
		*order++ = RaceHandler::m_FinalPositions[row].m_racer;
	}
}

void CaptureFocus(unsigned int& focus)
{
	focus = kNoFocus;
	if (SlInput::ms_uCurrentFocusChannel == kFrontEndFocus)
	{
		return;
	}
	focus = SlInput::ms_uCurrentFocusChannel;
	if (PopUpManager::ms_pSE_RTTI_SINGLETON->IsPopUpDisplayed() == 0)
	{
		SlInput::SetFocusChannel(kFrontEndFocus);
		return;
	}
	PopUpManager::ms_pSE_RTTI_SINGLETON->SetReturnFocus(kFrontEndFocus);
}
void CSceneHelper::SetObjectColour(unsigned int object, const unsigned char* colour)
{
	ToolSceneManager()->SetOverrideType(object, OverrideType_Colour);
	CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(object);
	if (state != 0)
	{
		state->m_alpha = colour[0];
		state->m_red = colour[1];
		state->m_green = colour[2];
		state->m_blue = colour[3];
	}
}

bool CSceneHelper::ObjectAnimFinished()
{
	return ToolSceneManager()->IsObjectAnimFinished(m_waitObject);
}

bool CSceneHelper::ObjectAnimFinished(unsigned int object)
{
	return ToolSceneManager()->IsObjectAnimFinished(object);
}

bool CSceneHelper::CreateScene(const char* name, bool show, unsigned int parent)
{
	SceneManager* const scenes = ToolSceneManager();
	if (scenes == 0)
	{
		return false;
	}
	const bool created = scenes->CreateScene(Hash(name), show, parent);
	if (created)
	{
		m_name.Sprintf(name);
	}
	PopulatePlayerData();
	return created;
}

void CSceneHelper::SetRacerTimes(const char* prefix, CSizedStringGen** texts, int size)
{
	char name[256];
	const int* order = &m_order[RaceHandler::m_iNumActiveRacers];     // walked down, one entry per row
	for (int row = RaceHandler::m_iNumActiveRacers; row != 0; --row)
	{
		--order;
		const int index = *order;
		Racer* const racer = GetRacer(index);
		if (racer == 0)
		{
			continue;
		}
		const RacerStats* const stats = racer->m_pRacerStats;
		if (stats == 0 || GetRacer(index) == 0)
		{
			continue;
		}
		if (!GetRacerFinished(racer))
		{
			sprintf_s(name, sizeof(name), "%s\\%s%i", m_name.AsChar(), prefix, row);
			const unsigned int object = Hash(name);
			ToolSceneManager()->ChangeTextObjectString(object, Hash("DNF"));
		}
		else
		{
			const float time = stats->m_finishTime;
			strcpy_s(texts[row - 1]->m_pBuffer, size, CreateStringFromTimeMS(time, false, false));
			sprintf_s(name, sizeof(name), "%s\\%s%i", m_name.AsChar(), prefix, row);
			const unsigned int object = Hash(name);
			ToolSceneManager()->ChangeTextObjectString(object, texts[row - 1]);
		}
	}
}

void CSceneHelper::SetRacerTimesForStandings(const char* prefix, CSizedStringGen** texts, int size)
{
	char name[256];
	const int* order = &m_order[RaceHandler::m_iNumActiveRacers];     // walked down, one entry per row
	for (int row = RaceHandler::m_iNumActiveRacers; row != 0; --row)
	{
		--order;
		const float time = GrandPrixTournament::GetRacerTime(*order, -1);
		strcpy_s(texts[row - 1]->m_pBuffer, size, CreateStringFromTimeMS(time, false, false));
		sprintf_s(name, sizeof(name), "%s\\%s%i", m_name.AsChar(), prefix, row);
		const unsigned int object = Hash(name);
		ToolSceneManager()->ChangeTextObjectString(object, texts[row - 1]);
	}
}

void CSceneHelper::SetRacerNames(const char* prefix, CSizedStringGen** texts, int size)
{
	char name[256];
	const int* order = &m_order[RaceHandler::m_iNumActiveRacers];     // walked down, one entry per row
	for (int row = RaceHandler::m_iNumActiveRacers; row != 0; --row)
	{
		--order;
		strcpy_s(texts[row - 1]->m_pBuffer, size, GetPlayerGametagString(*order));
		sprintf_s(name, sizeof(name), "%s\\%s%i", m_name.AsChar(), prefix, row);
		const unsigned int object = Hash(name);
		ToolSceneManager()->ChangeTextObjectString(object, texts[row - 1]);
	}
}

void CSceneHelper::SetRacerImage(const char* prefix, bool alternative)
{
	char name[256];
	const int* order = &m_order[RaceHandler::m_iNumActiveRacers];     // walked down, one entry per row
	for (int row = RaceHandler::m_iNumActiveRacers; row != 0; --row)
	{
		--order;
		Racer* const racer = GetRacer(*order);
		if (racer == 0)
		{
			continue;
		}
		const RacerInfo* const info = racer->m_pRacerInfo;
		if (info == 0)
		{
			continue;
		}
		const unsigned int texture = alternative ? static_cast<unsigned int>(info->m_imageListHash) : static_cast<unsigned int>(info->m_charSelectIconHash);
		sprintf_s(name, sizeof(name), "%s\\%s%i", m_name.AsChar(), prefix, row);
		const unsigned int object = Hash(name);
		ToolSceneManager()->SetNewTexture(object, texture);
	}
}

// an arrow for the places gained or lost since the last round, nothing when unchanged
void CSceneHelper::SetRacerDelta(const char* prefix)
{
	char name[256];
	const int* order = &m_order[RaceHandler::m_iNumActiveRacers];     // walked down, one entry per row
	for (int row = RaceHandler::m_iNumActiveRacers; row != 0; --row)
	{
		--order;
		Racer* const racer = GetRacer(*order);
		if (racer == 0)
		{
			continue;
		}
		const int delta = GetRacerDelta(racer);
		if (delta == 0)
		{
			sprintf_s(name, sizeof(name), "%s\\%s%i", m_name.AsChar(), prefix, row);
			const unsigned int object = Hash(name);
			ToolSceneManager()->HideObject(object, true);
		}
		else if (delta < 1)
		{
			sprintf_s(name, sizeof(name), "%s\\%s%i", m_name.AsChar(), prefix, row);
			const unsigned int object = Hash(name);
			SceneManager* const scenes = ToolSceneManager();
			scenes->SetNewTexture(object, Hash("ResultIcon_DownArrow.tga"));
		}
		else
		{
			sprintf_s(name, sizeof(name), "%s\\%s%i", m_name.AsChar(), prefix, row);
			const unsigned int object = Hash(name);
			SceneManager* const scenes = ToolSceneManager();
			scenes->SetNewTexture(object, Hash("ResultIcon_UpArrow.tga"));
		}
	}
}

void CSceneHelper::SetRacerPoints(const char* prefix, CSizedStringGen** texts, int size)
{
	char name[256];
	const int* order = &m_order[RaceHandler::m_iNumActiveRacers];     // walked down, one entry per row
	for (int row = RaceHandler::m_iNumActiveRacers; row != 0; --row)
	{
		--order;
		Racer* const racer = GetRacer(*order);
		if (racer == 0)
		{
			continue;
		}
		// the one variadic argument is the points or, for a racer without any, the scene's text
		union
		{
			int m_points;
			const char* m_text;
		} value;
		value.m_points = GetRacerPoints(racer);
		const char* format = "%d";
		if (value.m_points < 0)
		{
			// the scene's own "DNF" text
			SceneManager* const scenes = ToolSceneManager();
			const unsigned int text = Hash("DNF");
			value.m_text = scenes->GetTextString(Hash(m_name.AsChar()), text);
			format = "%s";
		}
		sprintf_s(texts[row - 1]->m_pBuffer, size, format, value.m_points);
		sprintf_s(name, sizeof(name), "%s\\%s%i", m_name.AsChar(), prefix, row);
		const unsigned int object = Hash(name);
		ToolSceneManager()->ChangeTextObjectString(object, texts[row - 1]);
	}
}

void CSceneHelper::SetRacerPointsTotal(const char* prefix, CSizedStringGen** texts, int size)
{
	char name[256];
	const int* order = &m_order[RaceHandler::m_iNumActiveRacers];     // walked down, one entry per row
	for (int row = RaceHandler::m_iNumActiveRacers; row != 0; --row)
	{
		--order;
		Racer* const racer = GetRacer(*order);
		if (racer == 0)
		{
			continue;
		}
		sprintf_s(texts[row - 1]->m_pBuffer, size, "%d", GetRacerPointsTotal(racer));
		sprintf_s(name, sizeof(name), "%s\\%s%i", m_name.AsChar(), prefix, row);
		const unsigned int object = Hash(name);
		ToolSceneManager()->ChangeTextObjectString(object, texts[row - 1]);
	}
}

void CSceneHelper::SetRacerOnlinePoints(const char* prefix, CSizedStringGen** texts, int size)
{
	char name[256];
	const int* order = &m_order[RaceHandler::m_iNumActiveRacers];     // walked down, one entry per row
	for (int row = RaceHandler::m_iNumActiveRacers; row != 0; --row)
	{
		--order;
		Racer* const racer = GetRacer(*order);
		if (racer == 0)
		{
			continue;
		}
		sprintf_s(texts[row - 1]->m_pBuffer, size, "%+d", GetRacerOnlinePoints(racer));
		sprintf_s(name, sizeof(name), "%s\\%s%i", m_name.AsChar(), prefix, row);
		const unsigned int object = Hash(name);
		ToolSceneManager()->ChangeTextObjectString(object, texts[row - 1]);
	}
}

void CSceneHelper::SetRacerSticker(const char* prefix, int slot)
{
	char name[256];
	const int* order = &m_order[RaceHandler::m_iNumActiveRacers];     // walked down, one entry per row
	for (int row = RaceHandler::m_iNumActiveRacers; row != 0; --row)
	{
		--order;
		Racer* const racer = GetRacer(*order);
		if (racer == 0)
		{
			continue;
		}
		const int id = racer->m_index;
		sprintf_s(name, sizeof(name), "%s\\%s%i", m_name.AsChar(), prefix, row);
		const unsigned int object = Hash(name);
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int images = Hash("STICKERSIMAGES");
		scenes->SetNewTexture(object, Hash(GetProfileStickerForRacer(id, slot)), images);
	}
}

void CSceneHelper::SetRacerSecondaryGoalOutcomes(const char* prefix)
{
	char name[256];
	const int* order = &m_order[RaceHandler::m_iNumActiveRacers];     // walked down, one entry per row
	for (int row = RaceHandler::m_iNumActiveRacers; row != 0; --row)
	{
		--order;
		Racer* const racer = GetRacer(*order);
		if (racer == 0)
		{
			continue;
		}
		const int id = racer->m_index;
		sprintf_s(name, sizeof(name), "%s\\%s%i", m_name.AsChar(), prefix, row);
		const unsigned int object = Hash(name);
		ToolSceneManager()->SetNewTexture(object, Hash(GetGrandPrixSecondaryGoalOutcomeIcon(id, -1)));
	}
}

// "<prefix><row>_BAR_<round>" per round played so far
void CSceneHelper::SetRacerSecondaryGoalOutcomesAllRounds(const char* prefix)
{
	char name[256];
	const int* order = &m_order[RaceHandler::m_iNumActiveRacers];     // walked down, one entry per row
	for (int row = RaceHandler::m_iNumActiveRacers; row != 0; --row)
	{
		--order;
		Racer* const racer = GetRacer(*order);
		if (racer == 0)
		{
			continue;
		}
		for (unsigned int round = 0; round < GrandPrixTournament::m_CurrentRound; ++round)
		{
			sprintf_s(name, sizeof(name), "%s\\%s%i_BAR_%i", m_name.AsChar(), prefix, row, round + 1);
			const int id = racer->m_index;
			SceneManager* const sceneManager = ToolSceneManager();
			const unsigned int texture = Hash(GetGrandPrixSecondaryGoalOutcomeIcon(id, round));
			sceneManager->SetNewTexture(Hash(name), texture);
		}
	}
}

void CSceneHelper::SetAIPlayerObjectColour(const char* prefix, const unsigned char* colour)
{
	char name[256];
	const int* order = &m_order[RaceHandler::m_iNumActiveRacers];     // walked down, one entry per row
	for (int row = RaceHandler::m_iNumActiveRacers; row != 0; --row)
	{
		--order;
		Racer* const racer = GetRacer(*order);
		if (racer == 0 || !racer->IsUnderAiControl())
		{
			continue;
		}
		sprintf_s(name, sizeof(name), "%s\\%s%i", m_name.AsChar(), prefix, row);
		SetObjectColour(Hash(name), colour);
	}
}

// colours the row of the racer with control type "control"; "humansOnly" skips AI and remote
// racers, and "numbering" 1 counts the rows among the human players instead of all racers
void CSceneHelper::SetPlayerObjectColour(const char* prefix, int control, const unsigned char* colour, int humansOnly, int numbering)
{
	char name[256];
	int row = RaceHandler::m_iNumActiveRacers;
	int humanRow = RaceHandler::GetNumHumanRacers();
	for (; row != 0; --row)
	{
		Racer* const racer = GetRacer(m_order[row - 1]);
		if (racer == 0)
		{
			continue;
		}
		const int racerControl = racer->m_control;
		if (racerControl != EControlType_AI && racerControl != EControlType_RemoteAI)
		{
			--humanRow;
		}
		if ((humansOnly == 0 || (racerControl != EControlType_AI && racerControl != EControlType_RemoteAI && racerControl != EControlType_Remote)) &&
			racerControl == control)
		{
			++humanRow;
			int number = humanRow;
			if (numbering != 1)
			{
				number = row;
			}
			sprintf_s(name, sizeof(name), "%s\\%s%i", m_name.AsChar(), prefix, number);
			SetObjectColour(Hash(name), colour);
			break;
		}
	}
}

void CSceneHelper::SetObjectColour(const char* object, const unsigned char* colour)
{
	char name[256];
	sprintf_s(name, sizeof(name), "%s\\%s", m_name.AsChar(), object);
	SetObjectColour(Hash(name), colour);
}

void CSceneHelper::ShowObject(const char* object, bool show)
{
	char name[256];
	sprintf_s(name, sizeof(name), "%s\\%s", m_name.AsChar(), object);
	const unsigned int hash = Hash(name);
	ToolSceneManager()->ShowObject(hash, show);
}

void CSceneHelper::HideObject(const char* object, bool hide)
{
	char name[256];
	sprintf_s(name, sizeof(name), "%s\\%s", m_name.AsChar(), object);
	const unsigned int hash = Hash(name);
	ToolSceneManager()->HideObject(hash, hide);
}

// hides "<prefix><n>" for every row after the last racer, until there is no such object
void CSceneHelper::HideEmptyRows(const char* prefix)
{
	char name[256];
	int row = RaceHandler::m_iNumActiveRacers + 1;
	sprintf_s(name, sizeof(name), "%s\\%s%i", m_name.AsChar(), prefix, row);
	unsigned int hash = Hash(name);
	while (ToolSceneManager()->HideObject(hash, true) != 0)
	{
		++row;
		sprintf_s(name, sizeof(name), "%s\\%s%i", m_name.AsChar(), prefix, row);
		hash = Hash(name);
	}
}

void CSceneHelper::HideNonHumanRacerObjects(const char* prefix)
{
	char name[256];
	const int* order = &m_order[RaceHandler::m_iNumActiveRacers];     // walked down, one entry per row
	for (int row = RaceHandler::m_iNumActiveRacers; row != 0; --row)
	{
		--order;
		Racer* const racer = GetRacer(*order);
		if (racer == 0 || !racer->IsUnderAiControl())
		{
			continue;
		}
		sprintf_s(name, sizeof(name), "%s\\%s%i", m_name.AsChar(), prefix, row);
		const unsigned int hash = Hash(name);
		ToolSceneManager()->HideObject(hash, true);
	}
}

void CSceneHelper::HideNonMainHumanRacerObjects(const char* prefix)
{
	char name[256];
	const int* order = &m_order[RaceHandler::m_iNumActiveRacers];     // walked down, one entry per row
	for (int row = RaceHandler::m_iNumActiveRacers; row != 0; --row)
	{
		--order;
		Racer* const racer = GetRacer(*order);
		if (racer == 0)
		{
			continue;
		}
		const int control = racer->m_control;
		if (control == EControlType_AI || control == EControlType_RemoteAI || control != static_cast<int>(cFrontEndManager::m_MasterPlayerDevice))
		{
			sprintf_s(name, sizeof(name), "%s\\%s%i", m_name.AsChar(), prefix, row);
			const unsigned int hash = Hash(name);
			ToolSceneManager()->HideObject(hash, true);
		}
	}
}

void CSceneHelper::PlayObjectAnim(const char* object, const char* startAnim, const char* endAnim, PLAYBACKTYPE playback, bool reset)
{
	char name[256];
	sprintf_s(name, sizeof(name), "%s\\%s", m_name.AsChar(), object);
	const unsigned int hash = Hash(name);
	SceneManager* const scenes = ToolSceneManager();
	const unsigned int end = Hash(endAnim);
	scenes->PlayObjectAnimByHash(hash, Hash(startAnim), end, playback, reset);
}

void CSceneHelper::PlayObjectAnim(const char* object, const char* startAnim, const char* loopAnim, const char* endAnim,
	PLAYBACKTYPE playback, int loops, bool reset)
{
	char name[256];
	sprintf_s(name, sizeof(name), "%s\\%s", m_name.AsChar(), object);
	const unsigned int hash = Hash(name);
	SceneManager* const playScenes = ToolSceneManager();
	const unsigned int end = Hash(endAnim);
	const unsigned int loop = Hash(loopAnim);
	playScenes->PlayObjectAnimByHash(hash, Hash(startAnim), loop, end, playback, loops, reset);
}

void CSceneHelper::WaitObjectAnim(const char* object)
{
	char name[256];
	sprintf_s(name, sizeof(name), "%s\\%s", m_name.AsChar(), object);
	m_waitObject = Hash(name);
}

void CSceneHelper::SetObjectKeyframe(const char* object, const char* animation, const char* keyframe, float time, bool hold)
{
	char name[256];
	sprintf_s(name, sizeof(name), "%s\\%s", m_name.AsChar(), object);
	const unsigned int hash = Hash(name);
	SceneManager* const scenes = ToolSceneManager();
	const unsigned int frame = Hash(keyframe);
	scenes->SetObjectKeyframeByHash(hash, Hash(animation), frame, time, hold);
}

void CSceneHelper::ChangeObjectString(const char* object, unsigned int text)
{
	char name[256];
	sprintf_s(name, sizeof(name), "%s\\%s", m_name.AsChar(), object);
	const unsigned int hash = Hash(name);
	ToolSceneManager()->ChangeTextObjectString(hash, text);
}

void CSceneHelper::ChangeObjectString(const char* object, unsigned int text, unsigned int table)
{
	char name[256];
	sprintf_s(name, sizeof(name), "%s\\%s", m_name.AsChar(), object);
	const unsigned int hash = Hash(name);
	ToolSceneManager()->ChangeTextObjectString(hash, text, table);
}

void CSceneHelper::ChangeObjectString(const char* object, CSizedStringGen* text)
{
	char name[256];
	sprintf_s(name, sizeof(name), "%s\\%s", m_name.AsChar(), object);
	const unsigned int hash = Hash(name);
	ToolSceneManager()->ChangeTextObjectString(hash, text);
}

void CSceneHelper::ChangeObjectStringToPlayerName(const char* object, int racer, CSizedStringGen* text, int size)
{
	strcpy_s(text->m_pBuffer, size, GetPlayerGametagString(racer));
	ChangeObjectString(object, text);
}

void CSceneHelper::ChangeObjectStringToCharacterName(const char* object, int racer, CSizedStringGen* text, int size)
{
	Racer* const car = GetRacer(racer);
	if (car == 0)
	{
		return;
	}
	const RacerInfo* const info = car->m_pRacerInfo;
	if (info != 0)
	{
		strcpy_s(text->m_pBuffer, size, info->m_pDisplayName);
		ChangeObjectString(object, text);
	}
}
void CSceneHelper::SetNewTexture(const char* object, const char* texture)
{
	char name[256];
	sprintf_s(name, sizeof(name), "%s\\%s", m_name.AsChar(), object);
	const unsigned int hash = Hash(name);
	ToolSceneManager()->SetNewTexture(hash, Hash(texture));
}

void CSceneHelper::SetNewTexture(const char* object, const char* texture, const char* table)
{
	char name[256];
	sprintf_s(name, sizeof(name), "%s\\%s", m_name.AsChar(), object);
	const unsigned int hash = Hash(name);
	SceneManager* const scenes = ToolSceneManager();
	const unsigned int tableHash = Hash(table);
	scenes->SetNewTexture(hash, Hash(texture), tableHash);
}

void CSceneHelper::SetNewTexture(const char* object, unsigned int texture)
{
	char name[256];
	sprintf_s(name, sizeof(name), "%s\\%s", m_name.AsChar(), object);
	const unsigned int hash = Hash(name);
	ToolSceneManager()->SetNewTexture(hash, texture);
}

void CSceneHelper::SetNewTexture(const char* object, unsigned int texture, unsigned int table)
{
	char name[256];
	sprintf_s(name, sizeof(name), "%s\\%s", m_name.AsChar(), object);
	const unsigned int hash = Hash(name);
	ToolSceneManager()->SetNewTexture(hash, texture, table);
}

void CSceneHelper::SetTrackName(const char* object, CSizedStringGen*, int)
{
	if (RaceHandler::m_pTrack == 0)
	{
		return;
	}
	const TrackInfo* const info = RaceHandler::m_pTrack->m_pInfo;
	if (info != 0)
	{
		const unsigned int table = Hash("BUTTON_BAR");
		ChangeObjectString(object, Hash(info->m_pSumoToolRefString), table);
	}
}

void CSceneHelper::SetBestCurrentTimeTrialTime(const char* object, CSizedStringGen* text, int size)
{
	const float time = GetBestCurrentTimeTrialTime();
	if (!(time <= 0.0f) && time != kNoTime)
	{
		strcpy_s(text->m_pBuffer, size, CreateStringFromTimeMS(time, false, true));
		ChangeObjectString(object, text);
		return;
	}
	strcpy_s(text->m_pBuffer, size, "--:--:---");
	ChangeObjectString(object, text);
}

void CSceneHelper::SetOldBestCurrentTimeTrialTime(const char* object, CSizedStringGen* text, int size)
{
	const float time = GetOldBestCurrentTimeTrialTime();
	if (!(time <= 0.0f) && time != kNoTime)
	{
		strcpy_s(text->m_pBuffer, size, CreateStringFromTimeMS(time, false, true));
		ChangeObjectString(object, text);
		return;
	}
	strcpy_s(text->m_pBuffer, size, "--:--:---");
	ChangeObjectString(object, text);
}

void CSceneHelper::SetTimeTrialTime(const char* prefix, const TimeTrialPlayer& player, unsigned int index, CSizedStringGen* text, int size)
{
	char object[32];
	sprintf_s(object, sizeof(object), "%s%d", prefix, index + 1);
	if (player.m_time <= 0.0f || player.m_time == kNoTime)
	{
		strcpy_s(text->m_pBuffer, size, "--:--:---");
	}
	else
	{
		strcpy_s(text->m_pBuffer, size, CreateStringFromTimeMS(player.m_time, false, true));
	}
	ChangeObjectString(object, text);
}

void CSceneHelper::SetTimeTrialCharacterImage(const char* prefix, const TimeTrialPlayer& player, unsigned int index)
{
	char object[32];
	sprintf_s(object, sizeof(object), "%s%d", prefix, index + 1);
	unsigned int texture;
	const unsigned int racerHash = player.m_racer;
	if (racerHash == 0xFFFFFFFF)
	{
		texture = Hash("HalfUnlocked_Normal.tga");
	}
	else
	{
		const RacerInfo* const info = GameDatabase::GetRacer(racerHash);
		texture = info != 0 ? info->m_charSelectIconHash : Hash("HalfUnlocked_Normal.tga");
	}
	SetNewTexture(object, texture);
}

void CSceneHelper::SetTimeTrialMedalIcon(const char* object, int medal)
{
	switch (medal)
	{
	case 0:
		SetNewTexture(object, Hash("Medal_TimeAtack_AllStar.tga"));
		return;
	case 1:
		SetNewTexture(object, Hash("Medal_TimeAtack_Gold.tga"));
		return;
	case 2:
		SetNewTexture(object, Hash("Medal_TimeAtack_Silver.tga"));
		return;
	case 3:
		SetNewTexture(object, Hash("Medal_TimeAtack_Bronze.tga"));
		return;
	case 4:
		SetNewTexture(object, Hash("Medal_TimeAtack_No.tga"));
		return;
	default:
		return;
	}
}

// the five rows of the time trial board: the local player's row plays "USER", the others "ERMOTE"
void CSceneHelper::SetTimeTrialLocalPosition(const char* format, unsigned int localRow)
{
	char object[64];
	char name[256];
	for (unsigned int row = 0; row < 5; ++row)
	{
		sprintf_s(object, sizeof(object), format, row + 1);
		if (row == localRow)
		{
			sprintf_s(name, sizeof(name), "%s\\%s", m_name.AsChar(), object);
			const unsigned int hash = Hash(name);
			SceneManager* const scenes = ToolSceneManager();
			const unsigned int end = Hash("USER");
			scenes->PlayObjectAnimByHash(hash, Hash("USER"), end, PLAYBACK_LINEAR, true);
		}
		else
		{
			sprintf_s(name, sizeof(name), "%s\\%s", m_name.AsChar(), object);
			const unsigned int hash = Hash(name);
			SceneManager* const scenes = ToolSceneManager();
			const unsigned int end = Hash("ERMOTE");
			scenes->PlayObjectAnimByHash(hash, Hash("ERMOTE"), end, PLAYBACK_LINEAR, true);
		}
	}
}

void CSceneHelper::LockElement(const char* object)
{
	char name[64];
	sprintf_s(name, sizeof(name), "%s\\%s", m_name.AsChar(), object);
	ToolSceneManager()->SetObjectLockState(Hash(name), true);
}

void CSceneHelper::UnlockElement(const char* object)
{
	char name[64];
	sprintf_s(name, sizeof(name), "%s\\%s", m_name.AsChar(), object);
	ToolSceneManager()->SetObjectLockState(Hash(name), false);
}

void CSceneHelper::Hide()
{
	const char* const name = m_name.AsChar();
	SceneManager* const scenes = ToolSceneManager();
	scenes->HideScene(Hash(name));
}

void CSceneHelper::Show()
{
	const char* const name = m_name.AsChar();
	SceneManager* const scenes = ToolSceneManager();
	scenes->ShowScene(Hash(name));
}

void CSceneHelper::Release()
{
	if (m_name.m_pData != 0 && m_name.m_pData[0] != 0)
	{
		const char* const name = m_name.AsChar();
		SceneManager* const scenes = ToolSceneManager();
		scenes->KillScene(Hash(name));
	}
	m_name.Clear();
	if (m_pDisplayList.Get() != 0)
	{
		m_pDisplayList->RemoveDisplayList();
	}
	m_pDisplayList = 0;
}

void CSceneHelper::SetTimeTrialSplitTime(const char* prefix, unsigned int board, const TimeTrialPlayer& player, unsigned int index, CSizedStringGen* text, int size)
{
	char object[32];
	sprintf_s(object, sizeof(object), "%s%d", prefix, index + 1);
	if (player.m_position == 1)
	{
		strcpy_s(text->m_pBuffer, size, "");
	}
	else if (player.m_time <= 0.0f || player.m_time == kNoTime)
	{
		strcpy_s(text->m_pBuffer, size, "--:---");
	}
	else
	{
		const TimeTrialPlayer leader = GetTimeTrialPlayer(0, board);
		if (!(leader.m_time <= 0.0f) && leader.m_time != kNoTime)
		{
			sprintf_s(text->m_pBuffer, size, "%s", CreateStringFromTimeOffsetMS(player.m_time - leader.m_time));
		}
		else
		{
			strcpy_s(text->m_pBuffer, size, "+00:000");
		}
	}
	ChangeObjectString(object, text);
}

// The whole table, five rows of position, name, time, split and character. A row without a player hides its objects.
// "texts" has the four strings of each row.
void CSceneHelper::SetTimeTrialStats(const char* position, const char* name, const char* time, const char* split, const char* image,
	const char* localPosition, unsigned int board, CSizedStringGen** texts, int size)
{
	if (PartyManager::IsNetworkAvailableForMaster(false) && board == 1)
	{
		int row = 4;
		if (GetTimeTrialBeatenStaffGhosts() != 0)
		{
			const int above = GetPlayerTimeTrialPosition(1) - 1;
			if (above < 0)
			{
				row = 0;
			}
			else if (above <= 4)
			{
				row = above;
			}
		}
		SetTimeTrialLocalPosition(localPosition, row);
	}
	for (unsigned int row = 0; row < 5; ++row, texts += 4)
	{
		if (!PartyManager::IsNetworkAvailableForMaster(false) && GetIsPlayerTimeTrialPosition(row, board))
		{
			SetTimeTrialLocalPosition(localPosition, row);
		}
		const TimeTrialPlayer player = GetTimeTrialPlayer(row, board);
		if (player.m_valid == 0)
		{
			char object[64];
			sprintf_s(object, sizeof(object), "%s%d", position, row + 1);
			HideObject(object, true);
			sprintf_s(object, sizeof(object), "%s%d", name, row + 1);
			HideObject(object, true);
			sprintf_s(object, sizeof(object), "%s%d", time, row + 1);
			HideObject(object, true);
			sprintf_s(object, sizeof(object), "%s%d", split, row + 1);
			HideObject(object, true);
			sprintf_s(object, sizeof(object), "%s%d", image, row + 1);
			HideObject(object, true);
			continue;
		}
		if (player.m_position == -1)
		{
			strcpy_s(texts[0]->m_pBuffer, size, "-");
		}
		else
		{
			sprintf_s(texts[0]->m_pBuffer, size, "%d", player.m_position);
		}
		char object[32];
		sprintf_s(object, sizeof(object), "%s%d", position, row + 1);
		ChangeObjectString(object, texts[0]);
		sprintf_s(object, sizeof(object), "%s%d", name, row + 1);
		strcpy_s(texts[1]->m_pBuffer, size, player.m_name.AsChar());
		ChangeObjectString(object, texts[1]);
		SetTimeTrialTime(time, player, row, texts[2], size);
		SetTimeTrialSplitTime(split, board, player, row, texts[3], size);
		SetTimeTrialCharacterImage(image, player, row);
	}
}

CSceneHelper::CSceneHelper()
{
	m_unknown54 = 0;
	m_unknown58 = 0x40;
}

CSceneHelper::~CSceneHelper()
{
	Release();
}

// returns whether the scene was made
bool CSceneHelper::CreateDisplayList(const char* name, unsigned int layer)
{
	m_pDisplayList = SeCreateNode<HUD::DisplayListNode>();
	m_pDisplayList->CreateDisplayList(name, layer, 1);
	return CreateScene(name, true, m_pDisplayList->m_renderList);
}
