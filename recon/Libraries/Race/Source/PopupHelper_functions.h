#pragma once

class SlGamepad;

namespace PopupHelper
{
// Guessed: the name. The pop-up's touch areas (PopupTouch::Setup): this + the option.
enum
{
	kArea_Options = 0x7000000
};

void PlayOnLoadSaveIcon();  // 0x00752320
void PlayOffLoadSaveIcon();  // 0x00752420
void KillLoadSaveIconScene();  // 0x007524A0
void PlayOffPopup();  // 0x007524D0
void KillPopupScene();  // 0x00752600
bool HasPopupAnimFinished();  // 0x00752660
void PlayHighlighterChange(unsigned int to, unsigned int from);  // 0x00752690
void PlayHighlighterChange_Touch(unsigned int to, unsigned int from);  // 0x00752760
void ReMapPromptButton(SlGamepad* gamepad);  // 0x00752790
void PlayOnPopup(unsigned int header, unsigned int body, int numOptions, unsigned int, unsigned int* options, unsigned int rhsText, unsigned int textFlags,
	unsigned int sceneFlags, SlGamepad* pad);  // 0x00752950
}
