#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/PLAYBACKTYPE.h"

class RacerInfo;
class SceneManager;

// SceneHelper.cpp: its free functions
const char* CreateStringFromTimeMS(float time, bool hideZeroMinutes, bool thousandths);  // 0x00859380
const char* CreateStringFromTimeOffsetMS(float time);  // 0x008594B0
unsigned int HashSceneObjectName(const char* scene, const char* object);  // 0x00859570
void ReleaseFocus(unsigned int& focus);  // 0x00859600
bool InputSkip(unsigned int device, unsigned int controllers, unsigned int playSound);  // 0x00859650
void CaptureFocus(unsigned int& focus);  // 0x008598E0

SceneManager* GetSceneManager();  // 0x0066F5C0
RacerInfo* GetRacerInfoForCar(int index);  // 0x008595D0

class CSizedStringGen;
class TimeTrialPlayer;
namespace HUD { class DisplayListNode; }

class CSceneHelper
{
public:
	void SetTimeTrialStats(const char* position, const char* name, const char* time, const char* split, const char* image, const char* localPosition,
		unsigned int board, CSizedStringGen** texts, int size);  // 0x0085BEF0
	void SetObjectColour(unsigned int object, const unsigned char* colour);  // 0x008596A0
	bool ObjectAnimFinished();  // 0x00859700
	bool ObjectAnimFinished(unsigned int object);  // 0x00859720
	void SortPlayersForGandPrixStandings();  // 0x00859790
	void PopulatePlayerData();  // 0x00859890
	bool CreateScene(const char* name, bool show, unsigned int parent);  // 0x00859930
	void SetRacerTimes(const char* prefix, CSizedStringGen** texts, int size);  // 0x008599A0
	void SetRacerTimesForStandings(const char* prefix, CSizedStringGen** texts, int size);  // 0x00859B90
	void SetRacerNames(const char* prefix, CSizedStringGen** texts, int size);  // 0x00859C90
	void SetRacerImage(const char* prefix, bool alternative);  // 0x00859D70
	void SetRacerDelta(const char* prefix);  // 0x00859E90
	void SetRacerPoints(const char* prefix, CSizedStringGen** texts, int size);  // 0x0085A050
	void SetRacerPointsTotal(const char* prefix, CSizedStringGen** texts, int size);  // 0x0085A1D0
	void SetRacerOnlinePoints(const char* prefix, CSizedStringGen** texts, int size);  // 0x0085A300
	void SetRacerSticker(const char* prefix, int slot);  // 0x0085A430
	void SetRacerSecondaryGoalOutcomes(const char* prefix);  // 0x0085A570
	void SetRacerSecondaryGoalOutcomesAllRounds(const char* prefix);  // 0x0085A680
	void SetAIPlayerObjectColour(const char* prefix, const unsigned char* colour);  // 0x0085A7C0
	void SetPlayerObjectColour(const char* prefix, int control, const unsigned char* colour, int humansOnly, int numbering);  // 0x0085A910
	void SetObjectColour(const char* object, const unsigned char* colour);  // 0x0085AA30
	void ShowObject(const char* object, bool show);  // 0x0085AB00
	void HideObject(const char* object, bool hide);  // 0x0085AB90
	void HideEmptyRows(const char* prefix);  // 0x0085AC20
	void HideNonHumanRacerObjects(const char* prefix);  // 0x0085AD00
	void HideNonMainHumanRacerObjects(const char* prefix);  // 0x0085AE00
	void PlayObjectAnim(const char* object, const char* startAnim, const char* endAnim, PLAYBACKTYPE playback, bool reset);  // 0x0085AF10
	void PlayObjectAnim(const char* object, const char* startAnim, const char* loopAnim, const char* endAnim, PLAYBACKTYPE playback, int loops, bool reset);  // 0x0085AFD0
	void WaitObjectAnim(const char* object);  // 0x0085B0B0
	void SetObjectKeyframe(const char* object, const char* animation, const char* keyframe, float time, bool hold);  // 0x0085B120
	void ChangeObjectString(const char* object, unsigned int text);  // 0x0085B1E0
	void ChangeObjectString(const char* object, unsigned int text, unsigned int table);  // 0x0085B270
	void ChangeObjectString(const char* object, CSizedStringGen* text);  // 0x0085B310
	void ChangeObjectStringToPlayerName(const char* object, int racer, CSizedStringGen* text, int size);  // 0x0085B3A0
	void ChangeObjectStringToCharacterName(const char* object, int racer, CSizedStringGen* text, int size);  // 0x0085B3E0
	void SetNewTexture(const char* object, const char* texture);  // 0x0085B440
	void SetNewTexture(const char* object, const char* texture, const char* table);  // 0x0085B4E0
	void SetNewTexture(const char* object, unsigned int texture);  // 0x0085B590
	void SetNewTexture(const char* object, unsigned int texture, unsigned int table);  // 0x0085B620
	void SetTrackName(const char* object, CSizedStringGen*, int);  // 0x0085B6C0
	void SetBestCurrentTimeTrialTime(const char* object, CSizedStringGen* text, int size);  // 0x0085B700
	void SetOldBestCurrentTimeTrialTime(const char* object, CSizedStringGen* text, int size);  // 0x0085B7A0
	void SetTimeTrialTime(const char* prefix, const TimeTrialPlayer& player, unsigned int index, CSizedStringGen* text, int size);  // 0x0085B840
	void SetTimeTrialCharacterImage(const char* prefix, const TimeTrialPlayer& player, unsigned int index);  // 0x0085B900
	void SetTimeTrialMedalIcon(const char* object, int medal);  // 0x0085B9A0
	void SetTimeTrialLocalPosition(const char* format, unsigned int localRow);  // 0x0085BA50
	void LockElement(const char* object);  // 0x0085BBA0
	void UnlockElement(const char* object);  // 0x0085BC20
	void Hide();  // 0x0085BCA0
	void Show();  // 0x0085BCE0
	void Release();  // 0x0085BD20
	void SetTimeTrialSplitTime(const char* prefix, unsigned int board, const TimeTrialPlayer& player, unsigned int index, CSizedStringGen* text, int size);  // 0x0085BD90
	CSceneHelper();  // 0x0085C470
	~CSceneHelper();  // 0x0085C4A0
	bool CreateDisplayList(const char* name, unsigned int layer);  // 0x0085C510

	SlStringT<char> m_name; // +0x0
	unsigned int m_waitObject; // +0x20
	SePtr<HUD::DisplayListNode> m_pDisplayList; // +0x24
	int m_order[10]; // +0x2C
	int m_unknown54; // +0x54
	int m_unknown58; // +0x58
};
