#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeCore/Common/SeClockManager.h"

#include "SlInput/Common/SlGamepadVirtual_Platform.h"
#include "cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include "SlInput/Common/SlInput.h"
#include <stdio.h>
#include <string.h>
#include "cPartyMenu.h"
#include <stdarg.h>
#include "Libraries/Race/Source/PartyManager.h"
#include "SlInput/Common/SlGamepad.h"
#include "ButtonGlyph.h"
#include "Libraries/Race/Source/PopupHelper_functions.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/TextureObject.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneEntry.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/TextObject.h"
#include "cTouchAreaList.h"
#include "Libraries/Race/Source/SmoVector2.h"
#include "TouchArea.h"
#include "cPartyPlayChooseNetType.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/eFrontEndMode.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// the button bar scene's objects, hashed: one run per bar (the scene has one), indexed
// bar * kBar_Stride + object (the constants' names are guesses, after the objects' names)
enum
{
	kBar_Scene = 0,
	kBar_LeftText = 1,
	kBar_CentreText = 2,
	kBar_RightText = 3,
	kBar_Divider = 4,
	kBar_OpenText = 5,
	kBar_JoinText = 6,
	kBar_CountdownTimer = 7,
	kBar_WaitingGroup = 8,
	kBar_HelpText = 9,
	kBar_ButtonGroup = 10,
	kBar_PartyScene = 11,
	kBar_PartyMenu = 12,
	kBar_IconsGroupWiiU = 13,
	kBar_Icons = 14,
	kBar_IconsLocked = 19,
	kBar_IconsNoEntry = 24,
	kBar_IconsGroup = 29,
	kBar_BackButton = 30,
	kBar_BackButtonPointer = 31,
	kBar_FriendsPointer = 32,
	kBar_Stride = 34,
	kNumBars = 1
};

unsigned int g_ButtonBarObjects[] =
{
	Hash("BUTTON_BAR"),
	Hash("BUTTON_BAR\\LEFT_DYN"),
	Hash("BUTTON_BAR\\CENTRE_DYN"),
	Hash("BUTTON_BAR\\RIGHT_DYN"),
	Hash("BUTTON_BAR\\DIVIDER"),
	Hash("BUTTON_BAR\\TEXT_OPEN"),
	Hash("BUTTON_BAR\\TEXT_JOIN"),
	Hash("BUTTON_BAR\\COUNTDOWN_TIMER"),
	Hash("BUTTON_BAR\\WAITING_GROUP"),
	Hash("BUTTON_BAR\\HELP_TEXT"),
	Hash("BUTTON_BAR\\BUTTONGROUP"),
	Hash("PARTY_MENU"),
	Hash("BUTTON_BAR\\PARTY_MENU"),
	Hash("BUTTON_BAR\\ICONS_GROUP_WIIU"),
	Hash("BUTTON_BAR\\ICON_P1"),
	Hash("BUTTON_BAR\\ICON_P2"),
	Hash("BUTTON_BAR\\ICON_P3"),
	Hash("BUTTON_BAR\\ICON_P4"),
	Hash("BUTTON_BAR\\ICON_P5"),
	Hash("BUTTON_BAR\\ICON_P1_LOCKED"),
	Hash("BUTTON_BAR\\ICON_P2_LOCKED"),
	Hash("BUTTON_BAR\\ICON_P3_LOCKED"),
	Hash("BUTTON_BAR\\ICON_P4_LOCKED"),
	Hash("BUTTON_BAR\\ICON_P5_LOCKED"),
	Hash("BUTTON_BAR\\ICON_P1_NO_ENTRY"),
	Hash("BUTTON_BAR\\ICON_P2_NO_ENTRY"),
	Hash("BUTTON_BAR\\ICON_P3_NO_ENTRY"),
	Hash("BUTTON_BAR\\ICON_P4_NO_ENTRY"),
	Hash("BUTTON_BAR\\ICON_P5_NO_ENTRY"),
	Hash("BUTTON_BAR\\ICONS_GROUP"),
	Hash("BUTTON_BAR\\BACK_BUTTON"),
	Hash("BUTTON_BAR\\BACK_BUTTON_POINTER"),
	Hash("BUTTON_BAR\\FRIENDS_POINTER")
};    // 0x00BDF6CC
unsigned int g_ButtonBar_buttonWidths[2][8];       // 0x00BDF558  the buttons' widths (1000 per scene width)
unsigned int g_ButtonBar_replacedButtons[2][8];    // 0x00BDF598  the buttons of the glyphs ReplaceText put in
int s_TextButtonStartPoints[2][8];            // 0x00BDF5D8  and their character positions

unsigned int g_ButtonBar_replacedCounts[2];                          // 0x00BDF618

unsigned int g_ButtonBar_defaultRenderList;                                  // 0x00BDF6C8

static const ButtonGlyph* GetButtonMappingTable(SlGamepad* gamepad, unsigned int player, bool touch);   // 0x0073EB50 (the pad in eax)

ButtonGlyph g_ButtonBar_KeyButtons[14] =
{
	{ 0x8080EF41u, Hash("UI_Button_360_A.tga"), ::cFrontEndManager::Button_Accept },
	{ 0x8180ef42, Hash("UI_Button_360_B.tga"), ::cFrontEndManager::Button_Cancel },
	{ 0x8280ef58, Hash("UI_Button_360_X.tga"), ::cFrontEndManager::Button_X },
	{ 0x8380ef59, Hash("UI_Button_360_Y.tga"), ::cFrontEndManager::Button_Y },
	{ 0x8480ef4c, Hash("UI_Button_360_LS.tga"), ::cFrontEndManager::Button_LeftShoulder },
	{ 0x8680ef52, Hash("UI_Button_360_RS.tga"), ::cFrontEndManager::Button_RightShoulder },
	{ 0x8580ef54, Hash("UI_Button_360_LT.tga"), ::cFrontEndManager::Button_LeftTrigger },
	{ 0x8780ef46, Hash("UI_Button_360_RT.tga"), ::cFrontEndManager::Button_RightTrigger },
	{ 0x8880ef47, Hash("UI_Button_360_Start.tga"), ::cFrontEndManager::Button_Start },
	{ 0x8e80ef53, Hash("UI_Button_360_Back.tga"), ::cFrontEndManager::Button_Back },
	{ 0x9180ef44, Hash("UI_Button_360_LS_Down_Press.tga"), ::cFrontEndManager::Button_LeftThumb },
	{ 0x80800043, 0, 1 },
	{ 0x80800050, 0, 1 },
	{ 0, 0, 0 }
};      // 0x00B7AD60
ButtonGlyph g_ButtonBar_KeyboardButtons[14] =
{
	{ 0x8C80EF41u, Hash("UI_Button_PC_Return.tga"), ::cFrontEndManager::Button_Accept },
	{ 0x8980ef42, Hash("UI_Button_PC_Esc.tga"), ::cFrontEndManager::Button_Cancel },
	{ 0x8d80ef58, Hash("UI_Button_PC_Tab.tga"), ::cFrontEndManager::Button_X },
	{ 0x8a80ef59, Hash("UI_Button_PC_F1.tga"), ::cFrontEndManager::Button_Y },
	{ 0x9080ef4c, Hash("UI_Button_PC_Backslash.tga"), ::cFrontEndManager::Button_LeftShoulder },
	{ 0x8b80ef52, Hash("UI_Button_PC_F2.tga"), ::cFrontEndManager::Button_RightShoulder },
	{ 0x8580ef54, Hash("UI_Button_360_LT.tga"), ::cFrontEndManager::Button_LeftTrigger },
	{ 0x8780ef46, Hash("UI_Button_360_RT.tga"), ::cFrontEndManager::Button_RightTrigger },
	{ 0x8f80ef47, Hash("UI_Button_PC_Space.tga"), ::cFrontEndManager::Button_Start },
	{ 0x9280ef44, Hash("UI_Button_PC_M.tga"), ::cFrontEndManager::Button_LeftThumb },
	{ 0x8e80ef53, 0, 1 },
	{ 0x80800043, 0, 1 },
	{ 0x80800050, 0, 1 },
	{ 0, 0, 0 }
};      // 0x00B7AE08

ButtonGlyph g_ButtonBar_TiltButtons[14] =
{
	{ 0xAF80EF41u, Hash("UI_Button_Touch.tga"), ::cFrontEndManager::Button_Accept },
	{ 0xaf80ef42u, Hash("UI_Button_Touch.tga"), ::cFrontEndManager::Button_Cancel },
	{ 0xaf80ef58u, Hash("UI_Button_Touch.tga"), ::cFrontEndManager::Button_X },
	{ 0xaf80ef59u, Hash("UI_Button_Touch.tga"), ::cFrontEndManager::Button_Y },
	{ 0xaf80ef4cu, Hash("UI_Button_Touch.tga"), ::cFrontEndManager::Button_LeftShoulder },
	{ 0xaf80ef52u, Hash("UI_Button_Touch.tga"), ::cFrontEndManager::Button_RightShoulder },
	{ 0xaf80ef54u, Hash("UI_Button_Touch.tga"), ::cFrontEndManager::Button_LeftTrigger },
	{ 0xaf80ef46u, Hash("UI_Button_Touch.tga"), ::cFrontEndManager::Button_RightTrigger },
	{ 0xaf80ef47u, Hash("UI_Button_Touch.tga"), ::cFrontEndManager::Button_Start },
	{ 0xaf80ef44u, Hash("UI_Button_Touch.tga"), ::cFrontEndManager::Button_LeftThumb },
	{ 0xaf80ef53u, Hash("UI_Button_Touch.tga"), 0x1 },
	{ 0xaf800043u, Hash("UI_Button_Touch.tga"), 0x1 },
	{ 0xaf800050u, Hash("UI_Button_Touch.tga"), 0x1 },
	{ 0x0u, 0, 0 }
};      // 0x00B7AEB0

ButtonGlyph g_ButtonBar_PadButtons[15] = {
	{ { 0x8080EF41u }, 0, 0 },
	{ { 0x8180EF42u }, 0, 0 },
	{ { 0x8280EF58u }, 0, 0 },
	{ { 0x8380EF59u }, 0, 0 },
	{ { 0x8480EF4Cu }, 0, 0 },
	{ { 0x8680EF52u }, 0, 0 },
	{ { 0x8580EF54u }, 0, 0 },
	{ { 0x8780EF46u }, 0, 0 },
	{ { 0x8880EF51u }, 0, 0 },
	{ { 0x8D80EF5Au }, 0, 0 },
	{ { 0x8C80EF31u }, 0, 0 },
	{ { 0x8980EF32u }, 0, 0 },
	{ { 0x8A80EF33u }, 0, 0 },
	{ { 0x8B80EF34u }, 0, 0 },
	{ { 0xEF00 }, 0, 0 }
};                                // 0x00B7ABD8  the touch table

const ButtonGlyph* ButtonBar_GetButtonTable(bool pad);      // 0x0073E6C0

// The bar owns seven objects, each deleted through its virtual destructor.
cButtonBar::~cButtonBar()
{
	delete m_pGen1;
	delete m_pGen2;
	delete m_pGen3;
	delete m_pSavedGen1;
	delete m_pSavedGen2;
	delete m_pSavedGen3;
	delete m_pGen7;
}

void cButtonBar::ShowFriendsListPrompt(bool show)
{
	m_friendsHidden = !show;
	if (show)
	{
		ToolSceneManager()->ShowObject(g_ButtonBarObjects[kBar_OpenText], true);
		ToolSceneManager()->ShowObject(g_ButtonBarObjects[kBar_FriendsPointer], true);
		return;
	}
	ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_OpenText], true);
	ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_FriendsPointer], true);
}

void cButtonBar::SetFriendsPromptFlash(bool flash)
{
	m_friendsFlash = flash;
}

void cButtonBar::UpdateFriendsListFlash()
{
	static float fFlashTime = 0.6f;                                       // 0x00B7AF5C
	static bool bOn = true;                                               // 0x00B7AF58
	if (!m_friendsFlash || m_friendsHidden != 0)
	{
		return;
	}
	fFlashTime -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	if (fFlashTime < 0.0f)
	{
		// toggle every 0.6 seconds
		bOn = !bOn;
		fFlashTime = 0.6f;
		if (bOn)
		{
			ToolSceneManager()->ShowObject(g_ButtonBarObjects[kBar_OpenText], true);
			return;
		}
		ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_OpenText], true);
	}
}

void cButtonBar::SetHelpText(unsigned int text, unsigned int scene)
{
	m_helpText = text;
	m_helpScene = scene;
	if (text == 0)
	{
		ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_HelpText], true);
		return;
	}
	ToolSceneManager()->ShowObject(g_ButtonBarObjects[kBar_HelpText], true);
	SceneManager* const scenes = ToolSceneManager();
	if (static_cast<char>(scenes->ChangeTextObjectString(g_ButtonBarObjects[kBar_HelpText], m_helpText,
		m_helpScene)) == 0)
	{
		// no such text
		ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_HelpText], true);
	}
}

// The party member icons of the bar (the original's name UpdatePartyMemberGfx). With a party and the bar in
// use (`reset` clears the icons' "off" state first): the party prompt starts looping, then each of
// the five member icons plays ON for a member in the party, and otherwise once OFF (or loops when
// that pad has sub pads). The master member's locked icon plays ON. Then by front end mode: the
// party menu (4) shows NO ENTRY for the other members; mode 5 and online mode 6 show each other
// member LOCKED when in the party, else NO ENTRY; both hide the party prompt. Local mode 6 with two
// members shows the other member LOCKED. A full party (4) hides the party prompt.

const ButtonGlyph* ButtonBar_GetButtonTable(bool pad)
{
	return pad ? g_ButtonBar_PadButtons : g_ButtonBar_KeyButtons;
}

bool cButtonBar::HasFinished()
{
	for (unsigned int bar = 0; bar < kNumBars; ++bar)
	{
		if ((m_barMask & (1 << bar)) != 0)
		{
			if (!ToolSceneManager()->IsObjectAnimFinished(g_ButtonBarObjects[bar * kBar_Stride + kBar_ButtonGroup]) &&
				!ToolSceneManager()->IsObjectAnimFinished(g_ButtonBarObjects[bar * kBar_Stride + kBar_PartyMenu]))
			{
				return false;
			}
		}
	}
	return true;
}

void cButtonBar::Kill()
{
	if ((m_barMask & 1) != 0)
	{
		ToolSceneManager()->KillScene(g_ButtonBarObjects[kBar_Scene]);
	}
	m_extraPrompt = 0;
	m_friendsHidden = 0;
}
int cButtonBar::GetReplacedButtonPosition(int slot, int index)
{
	return s_TextButtonStartPoints[slot][index];
}

unsigned int cButtonBar::GetReplacedButton(int slot, int index)
{
	return g_ButtonBar_replacedButtons[slot][index];
}

// The constructor: the bar's string generators (the last one short), the party prompt shown, no
// buttons, gamepad or flash, the texts empty; the extra prompt is on with a touch screen.

cButtonBar::cButtonBar()
{
	m_pGen1 = new CSizedStringGen(0x100);
	m_pGen2 = new CSizedStringGen(0x100);
	m_pGen3 = new CSizedStringGen(0x100);
	m_pSavedGen1 = new CSizedStringGen(0x100);
	m_pSavedGen2 = new CSizedStringGen(0x100);
	m_pSavedGen3 = new CSizedStringGen(0x100);
	m_pGen7 = new CSizedStringGen(0x40);
	m_party = 1;
	m_barMask = 0;
	m_pGamepad = 0;
	m_gamepadIndex = 0;
	m_friendsHidden = 0;
	m_friendsFlash = false;
	m_extraPrompt = 0;
	m_extraButton = ::cFrontEndManager::Button_Cancel;
	m_text1[0] = 0;
	m_text2[0] = 0;
	m_text3[0] = 0;
	if (g_pTouchScreenDevice != 0)
	{
		m_extraPrompt = 1;
	}
}

const ButtonGlyph* GetButtonMappingTable(SlGamepad* gamepad, unsigned int, bool touch)
{
	if (touch)
	{
		return g_ButtonBar_PadButtons;
	}
	if (_stricmp("SlGamepadVirtual_Platform", gamepad->GetClassName()) == 0)
	{
		SlInputDevice* const source = static_cast<SlGamepadVirtual_Platform*>(gamepad)->m_pLastUsed;
		if (source != 0)
		{
			switch (source->GetType())
			{
			case SlInputDeviceType_Keyboard:
				return g_ButtonBar_KeyboardButtons;
			case SlInputDeviceType_Gamepad:
				if (static_cast<SlGamepadVirtual_Platform*>(gamepad)->m_lastUsedIsTouch == 1)
				{
					return g_ButtonBar_TiltButtons;
				}
				break;
			}
		}
	}
	else
	{
		if (_stricmp("SlGamepadMenu_Platform", gamepad->GetClassName()) == 0)
		{
			switch (static_cast<SlGamepadMenu_Platform*>(gamepad)->m_lastUsed)
			{
			case SlInputDeviceType_Keyboard:
				return g_ButtonBar_KeyboardButtons;
			case SlInputDeviceType_Gamepad:
				return g_ButtonBar_KeyButtons;
			case SlInputDeviceType_Touch:
				return g_ButtonBar_TiltButtons;
			}
		}
		else if (_stricmp("SlGamepadTouchTilt_Platform", gamepad->GetClassName()) == 0)
		{
			return g_ButtonBar_TiltButtons;
		}
	}
	return g_ButtonBar_KeyButtons;
}

// Each of a text line's buttons (their glyphs put in by ReplaceText) gets a touch area over its
// stretch of the text, 45 units high against the line's position, and the two extra prompts one.

void cButtonBar::SetupTouchAreas(::cTouchAreaList* areas, int line)
{
	CTextObject* const text = static_cast<CTextObject*>(line == 0 ? ToolSceneManager()->GetSumoObject(g_ButtonBarObjects[kBar_LeftText]) : ToolSceneManager()->GetSumoObject(g_ButtonBarObjects[kBar_RightText]));
	if (text != 0)
	{
		const float pixelWidth = text->m_pScene->m_pixelWidth;
		if (static_cast<int>(g_ButtonBar_replacedCounts[line]) > 0)
		{
			const double scale = 1000.0 / pixelWidth;
			unsigned int measured = 0;
			for (int i = 0; i < static_cast<int>(g_ButtonBar_replacedCounts[line]); ++i)
			{
				const unsigned int width = text->GetStringPixelWidth(s_TextButtonStartPoints[line][i + 1] - i * 2 - 2) - measured;
				measured += width;
				g_ButtonBar_buttonWidths[line][i] = width;
				g_ButtonBar_buttonWidths[line][i] = static_cast<unsigned int>(static_cast<float>(g_ButtonBar_buttonWidths[line][i]) * scale);
			}
		}
		if (areas != 0)
		{
			SmoVector2 position;
			text->GetObjectPosition(position);
			position.x = position.x * 1000.0f;
			const float y = position.y * 1000.0f;
			position.y = y - 45.0f;
			for (int i = 0; i < static_cast<int>(g_ButtonBar_replacedCounts[line]); ++i)
			{
				const float right = position.x + static_cast<float>(g_ButtonBar_buttonWidths[line][i]);
				const CSceneEntry* const scene = text->m_pScene;
				const SiffTransform& transform = scene->m_transforms[2];
				const float* const matrix = transform.m_matrix;
				TouchAreaRect rect;
				rect.m_left = position.x / 1000.0f;
				rect.m_top = position.y / 1000.0f;
				rect.m_right = right / 1000.0f;
				rect.m_bottom = 1.0f;
				const float top = rect.m_left * matrix[3] + rect.m_top * matrix[4] + matrix[5];
				rect.m_left = rect.m_left * matrix[0] + rect.m_top * matrix[1] + matrix[2];
				rect.m_top = top;
				const float bottom = rect.m_right * matrix[3] + matrix[4] + matrix[5];
				rect.m_right = rect.m_right * matrix[0] + matrix[1] + matrix[2];
				rect.m_bottom = bottom;
				areas->AddArea(rect, static_cast<const TouchAreaTransform&>(transform), static_cast<const TouchAreaTransform&>(scene->m_transforms[3]), g_ButtonBar_replacedButtons[line][i], 3, TouchArea::kFlag_OwnEdges | TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
				position.x = right;
			}
		}
	}
	if (m_extraPrompt != 0 && areas != 0)
	{
		areas->AddArea(g_ButtonBarObjects[kBar_BackButtonPointer], m_extraButton, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	}
	if (m_friendsHidden == 0 && areas != 0)
	{
		areas->AddArea(g_ButtonBarObjects[kBar_FriendsPointer], ::cFrontEndManager::Button_X, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	}
}

void cButtonBar::ReplaceText(unsigned char* out, const unsigned char* text, int line, SlGamepad* gamepad, unsigned int player, bool touch)
{
	int written = 0;
	if (line < 0)
	{
		line = 0xFF;
	}
	const unsigned int length = static_cast<unsigned int>(strlen(reinterpret_cast<const char*>(text)));
	if (line < 2)
	{
		g_ButtonBar_replacedCounts[line] = 0;
		s_TextButtonStartPoints[line][0] = 0;
		g_ButtonBar_replacedButtons[line][0] = 0;
	}
	if (gamepad == 0)
	{
		gamepad = m_pGamepad;
		if (gamepad == 0)
		{
			const unsigned int member = PartyManager::IsInitialised() != 0 ? static_cast<unsigned int>(PartyManager::GetMasterMember()) : 0;
			const unsigned int count = static_cast<unsigned int>(g_pInputDevices->size());
			if (count == 0)
			{
				gamepad = 0;
			}
			else if (member >= count)
			{
				gamepad = 0;
			}
			else
			{
				gamepad = static_cast<SlGamepad*>((*g_pInputDevices)[member]);
			}
		}
	}
	for (unsigned int i = 0; i < length; ++i)
	{
		const unsigned char c = text[i];
		if (i < length - 2)
		{
			if (c != '{' || text[i + 2] != '}')
			{
				out[written] = c;
				++written;
				continue;
			}
			unsigned int button = 1;
			const ButtonGlyph* row = GetButtonMappingTable(gamepad, player, touch);
			bool found = false;
			for (unsigned char letter = row->m_letter; letter != 0; letter = row[1].m_letter, ++row)
			{
				if (text[i + 1] == letter)
				{
					if (row->m_utf8[0] != 0)
					{
						out[written] = row->m_utf8[0];
						out[written + 1] = row->m_utf8[1];
						out[written + 2] = row->m_utf8[2];
					}
					button = row->m_buttonMask;
					found = true;
					break;
				}
			}
			if (line < 2)
			{
				const unsigned int slot = g_ButtonBar_replacedCounts[line];
				g_ButtonBar_replacedButtons[line][slot] = button;
				s_TextButtonStartPoints[line][slot] = written;
				g_ButtonBar_replacedCounts[line] = slot + 1;
			}
			if (found)
			{
				written += 3;
			}
			i += 2;
		}
		else
		{
			out[written] = c;
			++written;
		}
	}
	if (line < 2)
	{
		s_TextButtonStartPoints[line][g_ButtonBar_replacedCounts[line]] = written - 1;
	}
	out[written] = 0;
}

// A text object's string with its button glyphs (three bytes, a UTF-8 private-use character) put
// back through the pad's: each becomes "{letter}" from the table, or the letter from the given list
// (used in turn, three bytes apart, each repeated three times); then the glyphs of the pad are put
// in. A glyph that isn't in the table leaves its three bytes as they were in the buffer.
void cButtonBar::RemapTextObjButtons(unsigned int object, char* letters, SlGamepad* gamepad, unsigned int player, bool touch)
{
	const unsigned int kGlyphBytes = 3;
	const unsigned char kGlyphLead = 0xEF;

	if (gamepad == 0)
	{
		gamepad = m_pGamepad;
		if (gamepad == 0)
		{
			const unsigned int member = PartyManager::IsInitialised() != 0 ? static_cast<unsigned int>(PartyManager::GetMasterMember()) : 0;
			gamepad = static_cast<SlGamepad*>(SlInput::GetInputDevice(member));
		}
	}
	CTextObject* const text = g_object_manager.GetTextObject(object);
	if (text == 0)
	{
		return;
	}
	CSizedStringGen* const generator = new CSizedStringGen(0x100);
	const char* const source = text->m_pRecord->m_pString;
	const unsigned int length = static_cast<unsigned int>(strlen(source));
	unsigned char remapped[0x100];
	unsigned char* out = remapped;
	unsigned int letterIndex = 0;
	for (unsigned int i = 0; i <= length; ++i)
	{
		const unsigned char second = static_cast<unsigned char>(source[i + 1]);
		const unsigned char third = static_cast<unsigned char>(source[i + 2]);
		if (i >= length - 2 || static_cast<unsigned char>(source[i]) != kGlyphLead || (second & 0x80) == 0 || (third & 0x80) == 0)
		{
			*out++ = static_cast<unsigned char>(source[i]);
			continue;
		}
		if (letters != 0)
		{
			const char letter = letters[letterIndex];
			letterIndex += kGlyphBytes;
			out[0] = letter;
			out[1] = letter;
			out[2] = letter;
			if (letterIndex > strlen(letters) - kGlyphBytes)
			{
				letterIndex = 0;
			}
		}
		else
		{
			for (const ButtonGlyph* row = ButtonBar_GetButtonTable(touch); row->m_letter != 0; ++row)
			{
				if (row->m_utf8[0] == kGlyphLead && row->m_utf8[1] == second && row->m_utf8[2] == third)
				{
					out[0] = '{';
					out[1] = row->m_letter;
					out[2] = '}';
					break;
				}
			}
		}
		out += kGlyphBytes;
		i += kGlyphBytes - 1;
	}
	ReplaceText(reinterpret_cast<unsigned char*>(generator->m_pBuffer), remapped, -1, gamepad, player, touch);
	text->CopyStringGenerator(generator);
	delete generator;
}

void cButtonBar::RemapTexureObjButton(unsigned int object, char letter, SlGamepad* gamepad, unsigned int player, bool touch)
{
	// the PC build ignores the pad given (the Wii U uses it when not null): the bar's pad, else the master member's
	gamepad = m_pGamepad;
	if (gamepad == 0)
	{
		const unsigned int member = static_cast<unsigned int>(PartyManager::GetMasterMember());
		gamepad = static_cast<SlGamepad*>(SlInput::GetInputDevice(member));
	}
	if (letter == 0)
	{
		if (GetButtonMappingTable(gamepad, player, touch) == g_ButtonBar_KeyButtons)
		{
			return;
		}
		const CTextureObject* const textureObject = g_object_manager.GetTextureObject(object);
		if (textureObject == 0)
		{
			return;
		}
		const unsigned int shown = textureObject->m_pData->m_textureHash;
		const ButtonGlyph* row = g_ButtonBar_KeyButtons;
		for (; row->m_letter != 0 && row->m_texture != shown; ++row)
		{
		}
		letter = row->m_letter;
		if (letter == 0)
		{
			return;
		}
	}
	const ButtonGlyph* row = GetButtonMappingTable(gamepad, player, touch);
	for (; static_cast<unsigned char>(row->m_letter) != 0 && static_cast<unsigned char>(row->m_letter) != static_cast<unsigned char>(letter); ++row)
	{
	}
	if (row->m_letter == 0)
	{
		return;
	}
	if (row->m_texture == 0)
	{
		ToolSceneManager()->HideObject(object, true);
		return;
	}
	if (ToolSceneManager()->SetNewTexture(object, row->m_texture) == 0)
	{
		ToolSceneManager()->SetNewTexture(object, row->m_texture, g_ButtonBarObjects[kBar_Scene]);
	}
}

// RefreshButtonPrompts: the bar's three prompts (the texts from the source texts, buttons 0xFF, 0 and 1)
// are rebuilt for the bar's pad and button set (or the one given); a shown bar (flag 1 of its state word)
// also refreshes the scene's prompt objects; without a given set the popup's prompts follow; and the
// prompt texts of the licence, sticker grid, lobby, menu and leaderboard scenes are remapped.
void cButtonBar::RefreshButtonPrompts(unsigned int, unsigned int buttonSet)
{
	const unsigned int set = buttonSet != 0xFFFFFFFF ? buttonSet : m_gamepadIndex;
	ReplaceText(reinterpret_cast<unsigned char*>(m_pGen1->m_pBuffer), reinterpret_cast<const unsigned char*>(m_text1), 0xFF, m_pGamepad, set, false);
	ReplaceText(reinterpret_cast<unsigned char*>(m_pGen2->m_pBuffer), reinterpret_cast<const unsigned char*>(m_text2), 0, m_pGamepad, set, false);
	ReplaceText(reinterpret_cast<unsigned char*>(m_pGen3->m_pBuffer), reinterpret_cast<const unsigned char*>(m_text3), 1, m_pGamepad, set, false);
	if ((m_barMask & 1) != 0)
	{
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ChangeTextObjectString(g_ButtonBarObjects[kBar_LeftText], m_pGen1);
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ChangeTextObjectString(g_ButtonBarObjects[kBar_RightText], m_pGen3);
		RemapTextObjButtons(g_ButtonBarObjects[kBar_OpenText], 0, m_pGamepad, set, false);
		RemapTextObjButtons(g_ButtonBarObjects[kBar_JoinText], 0, m_pGamepad, set, false);
	}
	if (buttonSet == 0xFFFFFFFF)
	{
		PopupHelper::ReMapPromptButton(0);
	}
	RemapTextObjButtons(Hash("LICENCE\\STICKERSTEXT"), 0, 0, 0, false);
	RemapTextObjButtons(Hash("LICENCE\\STICKERSTEXT_0"), 0, 0, 0, false);
	RemapTextObjButtons(Hash("LICENCE\\STICKERSTEXT_1"), 0, 0, 0, false);
	RemapTextObjButtons(Hash("LICENCE\\BACKTEXT"), 0, 0, 0, false);
	RemapTextObjButtons(Hash("LICENCE\\BACKTEXT_0"), 0, 0, 0, false);
	RemapTextObjButtons(Hash("LICENCE\\BACKTEXT_1"), 0, 0, 0, false);
	RemapTextObjButtons(Hash("STICKER_GRID\\BACKTEXT"), 0, 0, 0, false);
	RemapTextObjButtons(Hash("STICKER_GRID\\SELECTTEXT"), 0, 0, 0, false);
	RemapTextObjButtons(Hash("STICKER_GRID\\SELECTTEXT_0"), 0, 0, 0, false);
	RemapTextObjButtons(Hash("STICKER_GRID\\BACKTEXT_0"), 0, 0, 0, false);
	RemapTextObjButtons(Hash("LOBBYNEW\\TOP_BUTTON"), 0, 0, 0, false);
	RemapTextObjButtons(Hash("MENUSCENE\\BUTTON_TEXT"), 0, 0, 0, false);
	RemapTextObjButtons(Hash("LOBBY_SEARCHING\\LOBBY_SEARCHING_BUTTONTEXT"), 0, 0, 0, false);
	RemapTextObjButtons(Hash("MINI_LEADERBOARD\\TOP_DYN"), 0, 0, 0, false);
}

void cButtonBar::UpdatePartyMemberGfx(bool reset)
{
	if (PartyManager::IsInitialised())
	{
		if (reset)
		{
			m_memberIconOff[0] = 0;
			m_memberIconOff[1] = 0;
			m_memberIconOff[2] = 0;
			m_memberIconOff[3] = 0;
			m_memberIconOff[4] = 0;
		}
		if ((m_barMask & 1) != 0)
		{
			bool loops[5] = {};
			unsigned int pads = 0;
			if (g_pInputDevices != 0)
			{
				pads = SlInput::GetNumInputDevices();
				if (static_cast<int>(pads) >= 4)
				{
					pads = 4;
				}
			}
			for (unsigned int i = 0; i < pads; ++i)
			{
				const SlInputDevice* const device = SlInput::GetInputDevice(i);
				if (device != 0 && device->m_present != 0 && i < 5 && g_InputDevicesByPad[i] != 0 &&
					static_cast<SlGamepadMenu_Platform*>(g_InputDevicesByPad[i])->HasSubPads())
				{
					loops[i] = true;
				}
			}
			if (m_partyPromptLoop == 0)
			{
				ToolSceneManager()->ShowObject(g_ButtonBarObjects[kBar_JoinText], true);
				ToolSceneManager()->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_JoinText], Hash("LOOP_START"), Hash("LOOP_START"), Hash("LOOP_END"),
					PLAYBACK_LINEAR, -1, true);
				m_partyPromptLoop = 1;
			}
			if (PartyManager::IsMemberEnabled(0))
			{
				ToolSceneManager()->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_Icons + 0], Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
				m_memberIconOff[0] = 0;
			}
			else if (m_memberIconOff[0] == 0)
			{
				SceneManager* const scenes = ToolSceneManager();
				if (loops[0])
				{
					scenes->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_Icons + 0], Hash("LOOP_START"), Hash("LOOP_START"), Hash("LOOP_END"),
						PLAYBACK_LINEAR, -1, true);
				}
				else
				{
					scenes->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_Icons + 0], Hash("OFF"), Hash("OFF"), PLAYBACK_LINEAR, true);
				}
				m_memberIconOff[0] = 1;
			}
			if (PartyManager::IsMemberEnabled(1))
			{
				ToolSceneManager()->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_Icons + 1], Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
				m_memberIconOff[1] = 0;
			}
			else if (m_memberIconOff[1] == 0)
			{
				SceneManager* const scenes = ToolSceneManager();
				if (loops[1])
				{
					scenes->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_Icons + 1], Hash("LOOP_START"), Hash("LOOP_START"), Hash("LOOP_END"),
						PLAYBACK_LINEAR, -1, true);
				}
				else
				{
					scenes->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_Icons + 1], Hash("OFF"), Hash("OFF"), PLAYBACK_LINEAR, true);
				}
				m_memberIconOff[1] = 1;
			}
			if (PartyManager::IsMemberEnabled(2))
			{
				ToolSceneManager()->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_Icons + 2], Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
				m_memberIconOff[2] = 0;
			}
			else if (m_memberIconOff[2] == 0)
			{
				SceneManager* const scenes = ToolSceneManager();
				if (loops[2])
				{
					scenes->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_Icons + 2], Hash("LOOP_START"), Hash("LOOP_START"), Hash("LOOP_END"),
						PLAYBACK_LINEAR, -1, true);
				}
				else
				{
					scenes->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_Icons + 2], Hash("OFF"), Hash("OFF"), PLAYBACK_LINEAR, true);
				}
				m_memberIconOff[2] = 1;
			}
			if (PartyManager::IsMemberEnabled(3))
			{
				ToolSceneManager()->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_Icons + 3], Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
				m_memberIconOff[3] = 0;
			}
			else if (m_memberIconOff[3] == 0)
			{
				SceneManager* const scenes = ToolSceneManager();
				if (loops[3])
				{
					scenes->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_Icons + 3], Hash("LOOP_START"), Hash("LOOP_START"), Hash("LOOP_END"),
						PLAYBACK_LINEAR, -1, true);
				}
				else
				{
					scenes->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_Icons + 3], Hash("OFF"), Hash("OFF"), PLAYBACK_LINEAR, true);
				}
				m_memberIconOff[3] = 1;
			}
			if (PartyManager::IsMemberEnabled(4))
			{
				ToolSceneManager()->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_Icons + 4], Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
				m_memberIconOff[4] = 0;
			}
			else if (m_memberIconOff[4] == 0)
			{
				SceneManager* const scenes = ToolSceneManager();
				if (loops[4])
				{
					scenes->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_Icons + 4], Hash("LOOP_START"), Hash("LOOP_START"), Hash("LOOP_END"),
						PLAYBACK_LINEAR, -1, true);
				}
				else
				{
					scenes->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_Icons + 4], Hash("OFF"), Hash("OFF"), PLAYBACK_LINEAR, true);
				}
				m_memberIconOff[4] = 1;
			}
		}
	}
	if ((m_barMask & 1) != 0)
	{
		const int master = PartyManager::IsInitialised() ? PartyManager::GetMasterMember() : 0;
		ToolSceneManager()->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_IconsLocked + master], Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
	}

	const int mode = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode;
	if (mode == eFrontEndMode_TimeAttack)
	{
		if ((m_barMask & 1) != 0)
		{
			for (unsigned int i = 0; i < 4; ++i)
			{
				if (i != static_cast<unsigned int>(PartyManager::GetMasterMember()))
				{
					ToolSceneManager()->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_IconsNoEntry + i], Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
				}
			}
			ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_JoinText], true);
			m_partyPromptLoop = 0;
		}
	}
	if (mode == eFrontEndMode_Online || (mode == eFrontEndMode_PartyPlay && !cPartyPlayChooseNetType::m_bIsLocal))
	{
		if ((m_barMask & 1) != 0)
		{
			const unsigned int master = PartyManager::IsInitialised() ? PartyManager::GetMasterMember() : 0;
			for (unsigned int i = 0; i < 4; ++i)
			{
				if (i != master)
				{
					if (!PartyManager::IsInitialised() || !PartyManager::IsMemberEnabled(i))
					{
						ToolSceneManager()->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_IconsNoEntry + i], Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
					}
					else
					{
						ToolSceneManager()->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_IconsLocked + i], Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
					}
				}
			}
			ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_JoinText], true);
			m_partyPromptLoop = 0;
		}
	}
	if (mode == eFrontEndMode_PartyPlay && cPartyPlayChooseNetType::m_bIsLocal)
	{
		if ((m_barMask & 1) != 0 && PartyManager::IsInitialised() && PartyManager::CountMemberNum() == 2)
		{
			for (unsigned int i = 0; i < 4; ++i)
			{
				if (PartyManager::IsMemberEnabled(i) && i != static_cast<unsigned int>(PartyManager::GetMasterMember()))
				{
					ToolSceneManager()->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_IconsLocked + i], Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
				}
			}
		}
	}

	if (PartyManager::IsInitialised() && PartyManager::CountMemberNum() == 4 && (m_barMask & 1) != 0)
	{
		ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_JoinText], true);
		m_partyPromptLoop = 0;
	}
}

void cButtonBar::TriggerOnOld()
{
	for (int i = 0; i < 5; ++i)
	{
		m_memberIconOff[i] = 0;
	}
	m_party = m_savedParty;
	m_partyPromptLoop = 0;
	if ((m_barMask & 1) != 0)
	{
		if (!ToolSceneManager()->IsSceneCreated(g_ButtonBarObjects[kBar_Scene]))
		{
			ToolSceneManager()->CreateScene(g_ButtonBarObjects[kBar_Scene], true, 0);
		}
		if (!ToolSceneManager()->IsSceneCreated(g_ButtonBarObjects[kBar_PartyScene]))
		{
			ToolSceneManager()->CreateScene(g_ButtonBarObjects[kBar_PartyScene], true, 0);
		}
		ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_CountdownTimer], true);
		ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_WaitingGroup], true);
		ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_HelpText], true);
		ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_CentreText], true);
		char* const saved1 = m_saved1;
		if (saved1 == 0)
		{
			ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_LeftText], true);
		}
		else
		{
			strncpy_s(m_text1, 0x100, saved1, 0x100);
			ReplaceText(reinterpret_cast<unsigned char*>(m_pGen1->m_pBuffer), reinterpret_cast<const unsigned char*>(m_text1), 0,
				m_pGamepad, m_gamepadIndex, false);
			ToolSceneManager()->ChangeTextObjectString(g_ButtonBarObjects[kBar_LeftText], m_pGen1);
			ToolSceneManager()->ShowObject(g_ButtonBarObjects[kBar_LeftText], true);
		}
		if (m_saved3[0] == '\0')
		{
			ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_RightText], true);
		}
		else
		{
			strncpy_s(m_text3, 0x100, m_saved3, 0x100);
			ReplaceText(reinterpret_cast<unsigned char*>(m_pGen3->m_pBuffer), reinterpret_cast<const unsigned char*>(m_text3), 1,
				m_pGamepad, m_gamepadIndex, false);
			ToolSceneManager()->ChangeTextObjectString(g_ButtonBarObjects[kBar_RightText], m_pGen3);
			ToolSceneManager()->ShowObject(g_ButtonBarObjects[kBar_RightText], true);
		}
		if (m_extraPrompt == '\0')
		{
			ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_BackButton], true);
		}
		else
		{
			ToolSceneManager()->ShowObject(g_ButtonBarObjects[kBar_BackButton], true);
		}
		if (static_cast<char>(m_party) == '\0')
		{
			cPartyMenu::m_Disabled = true;
			ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_PartyMenu], true);
		}
		else
		{
			cPartyMenu::m_Disabled = false;
			ToolSceneManager()->ShowObject(g_ButtonBarObjects[kBar_PartyMenu], true);
			ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_IconsGroupWiiU], true);
			RemapTextObjButtons(g_ButtonBarObjects[kBar_OpenText], 0, 0, 0, false);
		}
		ToolSceneManager()->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_PartyMenu], Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
		ToolSceneManager()->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_ButtonGroup], Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
	}
	UpdatePartyMemberGfx(false);
	sprintf_s(m_pGen1->m_pBuffer, 0x100, "%s", m_pSavedGen1->m_pBuffer);
	sprintf_s(m_pGen2->m_pBuffer, 0x100, "%s", m_pSavedGen2->m_pBuffer);
	sprintf_s(m_pGen3->m_pBuffer, 0x100, "%s", m_pSavedGen3->m_pBuffer);
	SetHelpText(m_savedHelp, m_savedHelpScene);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_waitingShown = 0;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_votingWaitShown = 0;
}

void cButtonBar::TriggerOff()
{
	if ((m_barMask & 1) != 0)
	{
		SceneManager* scenes = ToolSceneManager();
		unsigned int end = Hash("OFF");
		unsigned int start = Hash("OFF");
		scenes->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_PartyMenu], start, end, PLAYBACK_LINEAR, true);
		scenes = ToolSceneManager();
		end = Hash("OFF");
		start = Hash("OFF");
		scenes->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_ButtonGroup], start, end, PLAYBACK_LINEAR, true);
	}
	UpdatePartyMemberGfx(false);
}

// SetText: when asked to remember the current bar (the first byte), the three texts, generators,
// help line and party flag are saved for TriggerOnOld. The new help line and scene
// and party flag are stored; the variable arguments are a count of {prefix, text hash} pairs for
// the first line (each appended as "<prefix><text> "; the second line gets a copy of it) and
// then a count of pairs for the third line. The button glyphs are substituted in all three and
// the extra prompt is shown when a glyph of button 0x40 was put in.
void cButtonBar::SetText(unsigned int scene, unsigned int helpText, bool party, int count, bool remember, ...)
{
	m_remember = remember;
	if (remember)
	{
		strncpy_s(m_saved1, 0x100, m_text1, 0x100);
		strncpy_s(m_saved2, 0x100, m_text2, 0x100);
		strncpy_s(m_saved3, 0x100, m_text3, 0x100);
		if (m_pGen1 != 0)
		{
			sprintf_s(m_pSavedGen1->m_pBuffer, 0x100, "%s", m_pGen1->m_pBuffer);
		}
		if (m_pGen2 != 0)
		{
			sprintf_s(m_pSavedGen2->m_pBuffer, 0x100, "%s", m_pGen2->m_pBuffer);
		}
		if (m_pGen3 != 0)
		{
			sprintf_s(m_pSavedGen3->m_pBuffer, 0x100, "%s", m_pGen3->m_pBuffer);
		}
		m_savedHelp = m_helpText;
		m_savedHelpScene = m_helpScene;
		m_savedParty = m_party;
	}
	m_party = party;
	m_helpScene = scene;
	m_helpText = helpText;
	m_text1[0] = '\0';
	m_text2[0] = '\0';
	m_text3[0] = '\0';

	va_list args;
	va_start(args, remember);
	int length = 0;
	for (int i = 0; i < count; ++i)
	{
		const char* const prefix = va_arg(args, const char*);
		const unsigned int hash = va_arg(args, unsigned int);
		if (hash == 0)
		{
			continue;
		}
		const char* const text = ToolSceneManager()->GetTextString(m_helpScene, hash);
		if (text == 0)
		{
			continue;
		}
		char piece[0x100];
		sprintf_s(piece, 0x100, "%s%s ", prefix, text);
		sprintf_s(m_text1 + length, 0x100 - length, "%s%s ", prefix, text);
		length += static_cast<int>(strlen(piece));
	}
	strncpy_s(m_text2, 0x100, m_text1, 0x100);
	const int count3 = va_arg(args, int);
	length = 0;
	for (int i = 0; i < count3; ++i)
	{
		const char* const prefix = va_arg(args, const char*);
		const unsigned int hash = va_arg(args, unsigned int);
		if (hash == 0)
		{
			continue;
		}
		const char* const text = ToolSceneManager()->GetTextString(m_helpScene, hash);
		if (text == 0)
		{
			continue;
		}
		char piece[0x100];
		sprintf_s(piece, 0x100, "%s%s ", prefix, text);
		sprintf_s(m_text3 + length, 0x100 - length, "%s%s ", prefix, text);
		length += static_cast<int>(strlen(piece));
	}
	va_end(args);

	ReplaceText(reinterpret_cast<unsigned char*>(m_pGen1->m_pBuffer), reinterpret_cast<const unsigned char*>(m_text1), 0xFF,
		m_pGamepad, m_gamepadIndex, false);
	ReplaceText(reinterpret_cast<unsigned char*>(m_pGen2->m_pBuffer), reinterpret_cast<const unsigned char*>(m_text2), 0,
		m_pGamepad, m_gamepadIndex, false);
	ReplaceText(reinterpret_cast<unsigned char*>(m_pGen3->m_pBuffer), reinterpret_cast<const unsigned char*>(m_text3), 1,
		m_pGamepad, m_gamepadIndex, false);
	SetHelpText(m_helpText, m_helpScene);
	m_extraButton = ::cFrontEndManager::Button_Cancel;
	m_extraPrompt = 0;
	if (g_pTouchScreenDevice == 0)
	{
		return;
	}
	for (unsigned int line = 0; line < 2; ++line)
	{
		for (unsigned int i = 0; i < g_ButtonBar_replacedCounts[line]; ++i)
		{
			if ((g_ButtonBar_replacedButtons[line][i] & ::cFrontEndManager::Button_Cancel) != 0)
			{
				m_extraPrompt = 1;
				return;
			}
		}
	}
}

void cButtonBar::TriggerOn(bool refreshOnly, bool full, bool showBack, unsigned int barMask, unsigned int renderList, ::cTouchAreaList* areas)
{
	if (areas == 0)
	{
		areas = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList;
	}
	for (int i = 0; i < 5; ++i)
	{
		m_memberIconOff[i] = 0;
	}
	m_partyPromptLoop = 0;
	m_barMask = barMask;
	if ((barMask & 1) != 0)
	{
		if (full)
		{
			if (!refreshOnly)
			{
				if (!ToolSceneManager()->IsSceneCreated(g_ButtonBarObjects[kBar_Scene]))
				{
					if (renderList == 0)
					{
						renderList = g_ButtonBar_defaultRenderList;
					}
					ToolSceneManager()->CreateScene(g_ButtonBarObjects[kBar_Scene], true, renderList);
				}
				if (cFrontEndManager::m_bIsDemo != 0)
				{
					ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_PartyMenu], true);
				}
				ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_IconsGroupWiiU], true);
			}
			ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_CentreText], true);
		}
		if (static_cast<char>(m_party) == '\0')
		{
			cPartyMenu::m_Disabled = true;
			ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_PartyMenu], true);
		}
		else
		{
			cPartyMenu::m_Disabled = false;
			ToolSceneManager()->ShowObject(g_ButtonBarObjects[kBar_PartyMenu], true);
			ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_IconsGroupWiiU], true);
			RemapTextObjButtons(g_ButtonBarObjects[kBar_OpenText], 0, m_pGamepad, m_gamepadIndex, false);
			RemapTextObjButtons(g_ButtonBarObjects[kBar_JoinText], 0, m_pGamepad, m_gamepadIndex, false);
		}
		ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_CountdownTimer], true);
		ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_WaitingGroup], true);
		if (m_helpText == 0)
		{
			ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_HelpText], true);
		}
		else
		{
			ToolSceneManager()->ShowObject(g_ButtonBarObjects[kBar_HelpText], true);
			ToolSceneManager()->ChangeTextObjectString(g_ButtonBarObjects[kBar_HelpText], m_helpText, m_helpScene);
		}
		if (showBack)
		{
			ToolSceneManager()->ShowObject(g_ButtonBarObjects[kBar_Divider], true);
		}
		else
		{
			ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_Divider], true);
		}
		if (m_extraPrompt != '\0')
		{
			ToolSceneManager()->ShowObject(g_ButtonBarObjects[kBar_BackButton], true);
		}
		else
		{
			ToolSceneManager()->HideObject(g_ButtonBarObjects[kBar_BackButton], true);
		}
		ToolSceneManager()->ChangeTextObjectString(g_ButtonBarObjects[kBar_LeftText], m_pGen1);
		ToolSceneManager()->ShowObject(g_ButtonBarObjects[kBar_LeftText], true);
		ToolSceneManager()->ChangeTextObjectString(g_ButtonBarObjects[kBar_RightText], m_pGen3);
		ToolSceneManager()->ShowObject(g_ButtonBarObjects[kBar_RightText], true);
		if (full)
		{
			if (refreshOnly)
			{
				ToolSceneManager()->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_PartyMenu], Hash("OFF"), Hash("OFF"), PLAYBACK_LINEAR, true);
			}
			else if (cFrontEndManager::m_bIsDemo != 0)
			{
				ToolSceneManager()->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_PartyMenu], Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
			}
			else
			{
				ToolSceneManager()->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_PartyMenu], Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
			}
			if (cFrontEndManager::m_bIsDemo != 0)
			{
				ToolSceneManager()->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_ButtonGroup], Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
			}
			else
			{
				ToolSceneManager()->PlayObjectAnimByHash(g_ButtonBarObjects[kBar_ButtonGroup], Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
			}
		}
	}
	UpdatePartyMemberGfx(false);
	SetupTouchAreas(areas, 0);
	SetupTouchAreas(areas, 1);
}
