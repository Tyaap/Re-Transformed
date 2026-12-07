// Bodies from decomp/_unknown_file/*, mostly across many classes.
// A front-end scene is a touch menu first (ITouchMenu) and a mouse menu second (IMouseMenu); the mouse
// menu's notifications go to the matching touch menu ones. The same code serves every class laid out
// that way (game states with their own interface share these bodies).
// The IMouseMenu slots have no recovered names (MouseMenu_AreaPressed .. MouseMenu_Progress); the
// pairing follows the forwarders.
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/CStringGenerator.h"

#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/Frontend/cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/StateMachine.h"

#include "Libraries/Race/Source/Frontend/MenuInterfaceForwarders.h"

#include "Libraries/Race/Source/GameStateShowRewardEarned.h"

#include "Libraries/Race/Source/PauseMenu.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SeCore/Common/SeClockManager.h"

#include "Libraries/Race/Source/RacingGame/c3dManager.h"
#include "cCharacterSelectMulti.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cFrontEndScene.h"

#include "cGrandPrixDiffSelect.h"
#include "cGrandPrixSelect.h"
#include "cLicence.h"
#include "cMatchMakingMenu.h"
#include "cPartyPlayDiffSelect.h"
#include "cSingleRaceDiffSelect.h"
#include "cSingleRaceTrackSelect.h"
#include "cTouchAreaList.h"
#include "cWorldTourEventDetailsAndDiffSelect.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include "SlMemory/Common/SlMemory.h"

void cFruitMachineCallback::MouseMenu_AreaClicked(unsigned int area)
{
	TouchMenu_AreaPressed(area);
}

// The same forwarders in the classes that override them (each class still has its own override):
// a click is the touch release, a roll-over over a difficulty is the touch press.

void cFrontEndScene::MouseMenu_AreaClicked(unsigned int area)
{
	TouchMenu_AreaReleased(area);
}

void cMatchMakingMenu::MouseMenu_AreaClicked(unsigned int area)
{
	TouchMenu_AreaPressed(area);
}

void cSingleRaceDiffSelect::MouseMenu_AreaRollOver(unsigned int area)
{
	TouchMenu_AreaPressed(area);
}

void cGrandPrixDiffSelect::MouseMenu_AreaRollOver(unsigned int area)
{
	TouchMenu_AreaPressed(area);
}

void cPartyPlayDiffSelect::MouseMenu_AreaRollOver(unsigned int area)
{
	TouchMenu_AreaPressed(area);
}

void cWorldTourEventDetailsAndDiffSelect::MouseMenu_AreaRollOver(unsigned int area)
{
	TouchMenu_AreaPressed(area);
}

void GameState_ShowSelectDifficulty::MouseMenu_AreaRollOver(unsigned int area)
{
	TouchMenu_AreaPressed(area);
}

void GameState_ShowResultsGrandPrix::MouseMenu_AreaClicked(unsigned int area)
{
	TouchMenu_AreaReleased(area);
}

void GameState_ShowResultsSingleRace::MouseMenu_AreaClicked(unsigned int area)
{
	TouchMenu_AreaReleased(area);
}

void GameState_ShowResultsTimeAttack::MouseMenu_AreaClicked(unsigned int area)
{
	TouchMenu_AreaReleased(area);
}

void GameState_ShowRewardEarned::MouseMenu_AreaClicked(unsigned int area)
{
	TouchMenu_AreaReleased(area);
}

void GameState_ShowStandingsGrandPrix::MouseMenu_AreaClicked(unsigned int area)
{
	TouchMenu_AreaReleased(area);
}

void GameState_ShowPreGameSequence::MouseMenu_AreaClicked(unsigned int area)
{
	TouchMenu_AreaReleased(area);
}

void PauseMenu::MouseMenu_AreaPressed(unsigned int area)
{
	TouchMenu_AreaPressed(area);
}

void PauseMenu::MouseMenu_AreaReleased(unsigned int area)
{
	TouchMenu_AreaReleased(area);
}

void PauseMenu::MouseMenu_ValueChanged(unsigned int area, unsigned int value)
{
	TouchMenu_ValueChanged(area, value);
}

void PauseMenu::MouseMenu_Progress()
{
	TouchMenu_Progress();
}

void PopUpManager::MouseMenu_SelectionChanged(unsigned int area)
{
	TouchMenu_SelectionChanged(area);
}

void GameState_ShowFinalOptionsMenu::MouseMenu_SelectionChanged(unsigned int area)
{
	TouchMenu_SelectionChanged(area);
}

void GameState_ShowFinalOptionsMenu::MouseMenu_Progress()
{
	TouchMenu_Progress();
}

void cFrontEndScene::MouseMenu_AreaReleasedOutside(unsigned int area)
{
	TouchMenu_AreaReleasedOutside(area);
}

void cFrontEndScene::MouseMenu_AreaRollOver(unsigned int area)
{
	TouchMenu_AreaRollOver(area);
}

void cFrontEndScene::MouseMenu_AreaRollOff(unsigned int area)
{
	TouchMenu_AreaRollOff(area);
}

void cFrontEndScene::MouseMenu_SelectionChanged(unsigned int area)
{
	TouchMenu_SelectionChanged(area);
}

void cFrontEndScene::MouseMenu_ValueChanged(unsigned int area, unsigned int value)
{
	TouchMenu_ValueChanged(area, value);
}

void cFrontEndScene::MouseMenu_Progress()
{
	TouchMenu_Progress();
}

void cFrontEndScene::MouseMenu_AreaPressed(unsigned int area)
{
	TouchMenu_AreaPressed(area);
}
