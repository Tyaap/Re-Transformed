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
void PlayHighlighterChange(unsigned int, unsigned int);  // 0x00752690
void PlayHighlighterChange_Touch(unsigned int, unsigned int);  // 0x00752760
void ReMapPromptButton(SlGamepad*);  // 0x00752790
void PlayOnPopup(unsigned int, unsigned int, int, unsigned int, unsigned int*, unsigned int, unsigned int, unsigned int, SlGamepad*);  // 0x00752950
}
