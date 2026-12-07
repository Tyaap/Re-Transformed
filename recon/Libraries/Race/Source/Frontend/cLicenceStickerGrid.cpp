// The sticker album behind the licence: pages of fifty stickers (ten by five; with the Metal Sonic /
// OutRun DLC a third page of the twenty DLC stickers), the highlighted one shown large with its name, how
// to earn it and the progress towards it. {A} on an earned sticker goes on to cLicenceStickerAssign (put
// it on the licence), {B} back to the licence. The statics m_uiSelectedPos (the cell, 0..49) and
// m_uiSelectedPage keep the place between visits.
// Members: go back, the mouse menu helper, the touch menu helper, the area list, the single-touch
// tracker, the page number, progress and help texts. The helpers are built as in cFriendsMenu.
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/SoftResetManager.h"

#include "Libraries/Race/Source/UserManager.h"
#include "cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cLicence.h"
#include "cLicenceStickerAssign.h"
#include "cLicenceStickerGrid.h"
#include "cMouseMenuHelper.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "AnnouncerShoutHashes.h"

#include "Libraries/Race/Source/GameDatabase.h"
#include <new>
#include <stdio.h>
#include <string.h>
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

unsigned int cLicenceStickerGrid::m_uiSelectedPos;                          // 0x00C52B38
unsigned int cLicenceStickerGrid::m_uiSelectedPage;                         // 0x00C52B3C

namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: its parts triggered on, waiting for them.
	enum
	{
		kPreStep_Open = 0,
		kPreStep_Opening = 1
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: its parts triggered off, waiting for them.
	enum
	{
		kPostStep_Close = 0,
		kPostStep_Closing = 1
	};

	const unsigned int kPerRow = 10;
	const unsigned int kDlcPage = 2;
	const unsigned int kDlcStickers = 20;
}

// the page arrows: only right on the first page, both on the middle one (with the DLC), only left
// on the last
void cLicenceStickerGrid::UpdateArrows()
{
	if (m_uiSelectedPage == 0)
	{
		ToolSceneManager()->HideObject(Hash("STICKER_GRID\\ARROW_LEFT"), true);
		ToolSceneManager()->ShowObject(Hash("STICKER_GRID\\ARROW_RIGHT"), true);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("STICKER_GRID\\ARROW_RIGHT"), Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
		return;
	}
	if (m_uiSelectedPage == 1 && GameDatabase::m_bMetalSonicAndOutrunDLCAvailable != 0)
	{
		ToolSceneManager()->ShowObject(Hash("STICKER_GRID\\ARROW_LEFT"), true);
		ToolSceneManager()->ShowObject(Hash("STICKER_GRID\\ARROW_RIGHT"), true);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("STICKER_GRID\\ARROW_LEFT"), Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("STICKER_GRID\\ARROW_RIGHT"), Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
		return;
	}
	ToolSceneManager()->ShowObject(Hash("STICKER_GRID\\ARROW_LEFT"), true);
	ToolSceneManager()->HideObject(Hash("STICKER_GRID\\ARROW_RIGHT"), true);
	ToolSceneManager()->PlayObjectAnimByHash(Hash("STICKER_GRID\\ARROW_LEFT"), Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
}

void cLicenceStickerGrid::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("STICKER_GRID\\STICKER_GRID"), Hash("ANIM_ON_END"), Hash("ANIM_ON_START"), PLAYBACK_LINEAR, true);
		ToolSceneManager()->HideObject(Hash("STICKER_GRID\\SELECTOR_GROUP"), true);
		m_touchHelper.Stop(false);
		m_mouseHelper.Stop();
		m_areas.ResetAreaStates();
		m_postUpdateStep = kPostStep_Closing;
	}
	if (ToolSceneManager()->IsObjectAnimFinished(Hash("STICKER_GRID\\STICKER_GRID")))
	{
		NextState();
	}
}

// copies 'text' into 'out' (100 characters) with "{n}" replaced by 'number'
void cLicenceStickerGrid::ParseStickerString(char* text, char* out, unsigned int number)
{
	char digits[20];
	unsigned int written = 0;
	const unsigned int length = static_cast<unsigned int>(strlen(text));
	for (unsigned int i = 0; i < length; ++i)
	{
		if (i < length - 2 && text[i] == '{' && text[i + 1] == 'n' && text[i + 2] == '}')
		{
			sprintf_s(digits, 0x14, "%d", number);
			sprintf_s(out + written, 100 - written, "%s", digits);
			written += static_cast<unsigned int>(strlen(digits));
			i += 2;
		}
		else
		{
			out[written] = text[i];
			++written;
		}
	}
	out[written] = 0;
}

void cLicenceStickerGrid::ClearData()
{
	ToolSceneManager()->KillScene(Hash("STICKER_GRID"));
	if (SoftResetManager::ms_pSE_RTTI_SINGLETON->IsResetInProgress())
	{
		ToolSceneManager()->KillScene(Hash("LICENCEBKG"));
	}
}

// on to the sticker's placement, or back to the licence
void cLicenceStickerGrid::Finish()
{
	if (!m_goBack)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicenceStickerAssign", new ::cLicenceStickerAssign(), 3);
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", new ::cLicence(), 3);
}

cLicenceStickerGrid::~cLicenceStickerGrid()
{
	delete m_pPageText;
	delete m_pProgressText;
	delete m_pHelpText;
	// then the area list, the touch helper and the mouse helper (empty)
}

// the large picture, name, how-to and progress of the highlighted sticker
void cLicenceStickerGrid::OverrideHighlighterTexture()
{
	char texture[50];
	const unsigned int sticker = m_uiSelectedPage * kPerPage + m_uiSelectedPos;
	SceneManager* scenes;
	unsigned int scene;
	const char* name;
	GameManager* const manager = GameManager::ms_pSE_RTTI_SINGLETON;
	if (m_uiSelectedPage != kDlcPage && manager->IsStickerAwardedByIndex(manager->m_pUserManager->GetOrAddUser(cFrontEndManager::m_MasterPlayerDevice), sticker) == 0)
	{
		scenes = ToolSceneManager();
		scene = Hash("LICENCE");
		name = "PH_Large_Empty.tga";
	}
	else
	{
		sprintf_s(texture, 0x32, "PH_Large_%d.tga", sticker + 1);
		scenes = ToolSceneManager();
		scene = Hash("LICENCE");
		name = texture;
	}
	const unsigned int textureHash = Hash(name);
	scenes->SetNewTexture(Hash("STICKER_GRID\\SELECT"), textureHash, scene);

	const StickerInfo* const info = &GameDatabase::m_pStickerInfo[m_uiSelectedPage * kPerPage + m_uiSelectedPos];
	{
		SceneManager* const textScenes = ToolSceneManager();
		const unsigned int table = Hash("STICKERS");
		textScenes->ChangeTextObjectString(Hash("STICKER_GRID\\HEADER"), info->m_nameHash, table);
	}
	// the "{n}" of the how-to text
	unsigned int target = static_cast<unsigned int>(info->m_useCriteria != 0 ? info->m_criteria : info->m_threshold);
	if (m_uiSelectedPage == kDlcPage)
	{
		SceneManager* const textScenes = ToolSceneManager();
		const unsigned int table = Hash("STICKERS");
		const unsigned int text = Hash("DLCSTICKERDESC");
		textScenes->ChangeTextObjectString(Hash("STICKER_GRID\\HELP_TEXT"), text, table);
	}
	else
	{
		SceneManager* const textScenes = ToolSceneManager();
		const unsigned int howTo = info->m_descHash;
		char* const text = textScenes->GetTextString(Hash("STICKERS"), howTo);
		if (text != 0)
		{
			ParseStickerString(text, m_pHelpText->m_pBuffer, target);
			ToolSceneManager()->ChangeTextObjectString(Hash("STICKER_GRID\\HELP_TEXT"), m_pHelpText);
		}
	}
	unsigned int value = GameManager::ms_pSE_RTTI_SINGLETON->GetStickerValue(GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetOrAddUser(cFrontEndManager::m_MasterPlayerDevice), m_uiSelectedPage * kPerPage + m_uiSelectedPos);
	if (target == 0)
	{
		target = 1;
	}
	if (static_cast<int>(target) < static_cast<int>(value))
	{
		value = target;
	}
	if (m_uiSelectedPage == kDlcPage || info->m_showProgression == 0)
	{
		ToolSceneManager()->HideObject(Hash("STICKER_GRID\\UNLOCKED_STICKERS"), true);
	}
	else
	{
		sprintf_s(m_pProgressText->m_pBuffer, 0x1E, "%d/%d", value, target);
		ToolSceneManager()->ChangeTextObjectString(Hash("STICKER_GRID\\UNLOCKED_STICKERS"), m_pProgressText);
		ToolSceneManager()->ShowObject(Hash("STICKER_GRID\\UNLOCKED_STICKERS"), true);
	}
	if (GameManager::ms_pSE_RTTI_SINGLETON->IsStickerNewByIndex(GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetOrAddUser(cFrontEndManager::m_MasterPlayerDevice), m_uiSelectedPage * kPerPage + m_uiSelectedPos) != 0)
	{
		GameManager::ms_pSE_RTTI_SINGLETON->SetStickerNotToBeNewAnyMoreByIndex(GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetOrAddUser(cFrontEndManager::m_MasterPlayerDevice), m_uiSelectedPage * kPerPage + m_uiSelectedPos);
		sprintf_s(texture, 0x32, "STICKER_GRID\\EX_MARK_%d", m_uiSelectedPos + 1);
		ToolSceneManager()->HideObject(Hash(texture), true);
	}
}

cLicenceStickerGrid::cLicenceStickerGrid()
{
	m_pPageText = new CSizedStringGen(0x14);
	m_pProgressText = new CSizedStringGen(0x1E);
	m_pHelpText = new CSizedStringGen(200);
	m_goBack = 0;
}

// moves the selector to the highlighted cell
void cLicenceStickerGrid::OverrideHighlight()
{
	char key[50];
	OverrideHighlighterTexture();
	sprintf_s(key, 0x32, "%d", m_uiSelectedPos + 1);
	ToolSceneManager()->PlayObjectAnimByHash(Hash("STICKER_GRID\\SELECTOR_GROUP"), Hash(key), Hash(key), PLAYBACK_LINEAR, true);
	PlaySound(kSound_Navigate, OutputRouting_Main);
}

// the page's stickers (earned ones in colour, the rest locked; the DLC page always in colour)
void cLicenceStickerGrid::OverrideStickers()
{
	char object[100];
	char texture[30];
	unsigned int count = kPerPage;
	if (GameDatabase::m_bMetalSonicAndOutrunDLCAvailable != 0 && m_uiSelectedPage == kDlcPage)
	{
		count = kDlcStickers;
	}
	for (unsigned int i = 0; i < count; ++i)
	{
		if (m_uiSelectedPage == kDlcPage || GameManager::ms_pSE_RTTI_SINGLETON->IsStickerAwardedByIndex(GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetOrAddUser(cFrontEndManager::m_MasterPlayerDevice), m_uiSelectedPage * kPerPage + i) != 0)
		{
			sprintf_s(object, 100, "STICKER_GRID\\STICKER_%d", i + 1);
			sprintf_s(texture, 0x1E, "PH_%d.tga", m_uiSelectedPage * kPerPage + i + 1);
			ToolSceneManager()->SetNewTexture(Hash(object), Hash(texture), Hash("STICKERSIMAGES"));
		}
		else
		{
			sprintf_s(object, 100, "STICKER_GRID\\STICKER_%d", i + 1);
			ToolSceneManager()->SetNewTexture(Hash(object), Hash("locked.tga"), Hash("STICKERSIMAGES"));
		}
		ToolSceneManager()->ShowObject(Hash(object), true);
		const int isNew = GameManager::ms_pSE_RTTI_SINGLETON->IsStickerNewByIndex(GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetOrAddUser(cFrontEndManager::m_MasterPlayerDevice), m_uiSelectedPage * kPerPage + i);
		sprintf_s(object, 100, "STICKER_GRID\\EX_MARK_%d", i + 1);
		if (isNew == 0)
		{
			ToolSceneManager()->HideObject(Hash(object), true);
		}
		else
		{
			ToolSceneManager()->ShowObject(Hash(object), true);
		}
	}
	if (GameDatabase::m_bMetalSonicAndOutrunDLCAvailable != 0 && m_uiSelectedPage == kDlcPage)
	{
		for (int cell = kDlcStickers + 1; cell <= static_cast<int>(kPerPage); ++cell)
		{
			sprintf_s(object, 100, "STICKER_GRID\\STICKER_%d", cell);
			ToolSceneManager()->HideObject(Hash(object), true);
			sprintf_s(object, 100, "STICKER_GRID\\EX_MARK_%d", cell);
			ToolSceneManager()->HideObject(Hash(object), true);
		}
	}
	OverrideHighlighterTexture();
	if (m_uiSelectedPage == 0)
	{
		ToolSceneManager()->HideObject(Hash("STICKER_GRID\\ARROW_STICKER_LEFT"), true);
	}
	else
	{
		ToolSceneManager()->ShowObject(Hash("STICKER_GRID\\ARROW_STICKER_LEFT"), true);
	}
	if (m_uiSelectedPage == 3)
	{
		ToolSceneManager()->HideObject(Hash("STICKER_GRID\\ARROW_STICKER_RIGHT"), true);
	}
	else
	{
		ToolSceneManager()->ShowObject(Hash("STICKER_GRID\\ARROW_STICKER_RIGHT"), true);
	}
	sprintf_s(m_pPageText->m_pBuffer, 0x14, "%d/%d", m_uiSelectedPage + 1, GameDatabase::m_bMetalSonicAndOutrunDLCAvailable != 0 ? 3 : 2);
	ToolSceneManager()->ChangeTextObjectString(Hash("STICKER_GRID\\PAGE_NO"), m_pPageText);
}

// a sticker cell (id 0xFF00 + cell): the highlighted one is selected, another one highlighted
void cLicenceStickerGrid::TouchMenu_AreaPressed(unsigned int id)
{
	const unsigned int cell = id & 0xFF;
	if ((id >> 8) != 0xFF)
	{
		return;
	}
	if (cell == m_uiSelectedPos)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, ::cFrontEndManager::Button_Accept);
	}
	else if (m_uiSelectedPage < kDlcPage || cell < kDlcStickers)
	{
		m_uiSelectedPos = cell;
		OverrideHighlight();
	}
}

// moves the highlight: 0 none, 8 left, 0x10 right (both turn the page at the row's end), 2 up,
// 4 down
void cLicenceStickerGrid::Highlighter(unsigned int direction)
{
	if (direction != 0)
	{
		if (direction == 8)
		{
			if (m_uiSelectedPos % kPerRow == kPerRow)
			{
				// (never true)
				if (m_uiSelectedPage != 0)
				{
					--m_uiSelectedPage;
					OverrideStickers();
					UpdateArrows();
				}
			}
			else if (m_uiSelectedPos % kPerRow != 0)
			{
				--m_uiSelectedPos;
			}
			else if (m_uiSelectedPage != 0)
			{
				--m_uiSelectedPage;
				m_uiSelectedPos += 9;
				OverrideStickers();
				UpdateArrows();
			}
			OverrideHighlight();
			return;
		}
		if (direction == 0x10)
		{
			const unsigned int lastPage = GameDatabase::m_bMetalSonicAndOutrunDLCAvailable != 0 ? 2 : 1;
			if (m_uiSelectedPos % kPerRow != 9)
			{
				++m_uiSelectedPos;
			}
			else if (m_uiSelectedPage < lastPage)
			{
				++m_uiSelectedPage;
				m_uiSelectedPos -= 9;
				if (m_uiSelectedPage == kDlcPage && m_uiSelectedPos > 0x13)
				{
					m_uiSelectedPos = kPerRow;
				}
				OverrideStickers();
				UpdateArrows();
			}
			OverrideHighlight();
			return;
		}
		if (direction == 2)
		{
			if (GameDatabase::m_bMetalSonicAndOutrunDLCAvailable == 0 || m_uiSelectedPage != kDlcPage)
			{
				if (m_uiSelectedPos < kPerRow)
				{
					m_uiSelectedPos += 0x28;
				}
				else
				{
					m_uiSelectedPos -= kPerRow;
				}
			}
			else if (m_uiSelectedPos < kPerRow)
			{
				m_uiSelectedPos += kPerRow;
			}
			else
			{
				m_uiSelectedPos -= kPerRow;
			}
			OverrideHighlight();
			return;
		}
		if (GameDatabase::m_bMetalSonicAndOutrunDLCAvailable == 0 || m_uiSelectedPage != kDlcPage)
		{
			if (m_uiSelectedPos > 0x27)
			{
				m_uiSelectedPos -= 0x28;
			}
			else
			{
				m_uiSelectedPos += kPerRow;
			}
		}
		else if (m_uiSelectedPos < kPerRow)
		{
			m_uiSelectedPos += kPerRow;
		}
		else
		{
			m_uiSelectedPos -= kPerRow;
		}
		OverrideHighlight();
	}
	else
	{
		OverrideHighlight();
	}
}

void cLicenceStickerGrid::PreUpdate()
{
	if (m_preUpdateStep == kPreStep_Open)
	{
		ToolSceneManager()->CreateScene(Hash("STICKER_GRID"), true, 0);
		ToolSceneManager()->HideObject(Hash("STICKER_GRID\\STICKER_UNLOCK"), true);
		ToolSceneManager()->HideObject(Hash("STICKER_GRID\\STICKERS_PREVIEW"), true);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("STICKER_GRID\\STICKER_GRID"), Hash("ANIM_ON_START"), Hash("ANIM_ON_END"), PLAYBACK_LINEAR, true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->RemapTextObjButtons(Hash("STICKER_GRID\\SELECTTEXT_0"), 0, 0, 0, false);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->RemapTextObjButtons(Hash("STICKER_GRID\\BACKTEXT_0"), 0, 0, 0, false);
		UpdateArrows();
		::cTouchAreaList* const areas = &m_areas;
		areas->Clear();
		areas->AddAreas(const_cast<char*>("STICKER_GRID\\STICKER_POINTER_%d"), 0xFF00, 1,
			::cTouchMenuArea::AreaType_Touch, kPerPage, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		areas->AddArea(Hash("STICKER_GRID\\ARROW_POINTER_LEFT"), ::cFrontEndManager::Button_LeftShoulder, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		areas->AddArea(Hash("STICKER_GRID\\ARROW_POINTER_RIGHT"), ::cFrontEndManager::Button_RightShoulder, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		areas->AddArea(Hash("STICKER_GRID\\POINTER_SELECT"), ::cFrontEndManager::Button_Accept, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		areas->AddArea(Hash("STICKER_GRID\\POINTER_BACK"), ::cFrontEndManager::Button_Cancel, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		m_mouseHelper.m_pListener = this;
		m_mouseHelper.m_pAreas = areas;
		m_mouseHelper.SetDefaultMouse();
		::cTouchMenuHelper* const touch = &m_touchHelper;
		touch->m_pListener = this;
		touch->SetDefaultPadAndTracker();
		touch->m_pAreas = areas;
		touch->m_pTracker = &m_tracker;
		touch->Start();
		OverrideStickers();
		OverrideHighlight();
		m_preUpdateStep = kPreStep_Opening;
	}
	if (ToolSceneManager()->IsObjectAnimFinished(Hash("STICKER_GRID\\STICKER_GRID")))
	{
		Announcer::PlayAnnouncerShout(HASH_StickerBook, 0, 0, 2000);
		NextState();
	}
}

void cLicenceStickerGrid::Update()
{
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->HandleNetworkFlow(::cFrontEndManager::kNetMode_Lobby, true) != ::cFrontEndManager::kNetFlow_Continue)
	{
		m_goBack = 1;
		NextState();
		return;
	}
	// (the integer 1 means "update even with a popup up")
	m_mouseHelper.Update(1);
	m_touchHelper.Update(true);
	if (m_state != kSceneState_Update)
	{
		return;
	}
	const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
	if (buttons & ::cFrontEndManager::Button_Accept)
	{
		// only an earned sticker (or a DLC one) can go on the licence (the game manager read once, before the user)
		GameManager* const game = GameManager::ms_pSE_RTTI_SINGLETON;
		if (game->IsStickerAwardedByIndex(game->m_pUserManager->GetOrAddUser(cFrontEndManager::m_MasterPlayerDevice), m_uiSelectedPage * kPerPage + m_uiSelectedPos) != 0 || m_uiSelectedPage * kPerPage + m_uiSelectedPos > kNumStickers - 1)
		{
			PlaySound(kSound_Select, OutputRouting_Main);
			NextState();
		}
		return;
	}
	if (buttons & ::cFrontEndManager::Button_Cancel)
	{
		PlaySound(kSound_Back, OutputRouting_Main);
		m_goBack = 1;
		NextState();
		return;
	}
	if (buttons & ::cFrontEndManager::Button_Left)
	{
		Highlighter(8);
		return;
	}
	if (buttons & ::cFrontEndManager::Button_Right)
	{
		Highlighter(0x10);
		return;
	}
	if (buttons & ::cFrontEndManager::Button_Up)
	{
		if (GameDatabase::m_bMetalSonicAndOutrunDLCAvailable == 0 || m_uiSelectedPage != kDlcPage)
		{
			if (m_uiSelectedPos < kPerRow)
			{
				m_uiSelectedPos += 0x28;
			}
			else
			{
				m_uiSelectedPos -= kPerRow;
			}
		}
		else if (m_uiSelectedPos < kPerRow)
		{
			m_uiSelectedPos += kPerRow;
		}
		else
		{
			m_uiSelectedPos -= kPerRow;
		}
		OverrideHighlight();
		return;
	}
	if (buttons & ::cFrontEndManager::Button_Down)
	{
		unsigned int rows;
		if (GameDatabase::m_bMetalSonicAndOutrunDLCAvailable == 0 || m_uiSelectedPage != kDlcPage)
		{
			rows = 0x28;
			if (m_uiSelectedPos < 0x28)
			{
				m_uiSelectedPos += kPerRow;
				OverrideHighlight();
				return;
			}
		}
		else
		{
			rows = kPerRow;
			if (m_uiSelectedPos < kPerRow)
			{
				m_uiSelectedPos += kPerRow;
				OverrideHighlight();
				return;
			}
		}
		m_uiSelectedPos -= rows;
		OverrideHighlight();
		return;
	}
	if (buttons & ::cFrontEndManager::Button_RightShoulder)
	{
		const unsigned int lastPage = GameDatabase::m_bMetalSonicAndOutrunDLCAvailable != 0 ? 2 : 1;
		if (m_uiSelectedPage < lastPage)
		{
			++m_uiSelectedPage;
			if (m_uiSelectedPage == kDlcPage && m_uiSelectedPos > 0x13)
			{
				m_uiSelectedPos = m_uiSelectedPos % kPerRow + kPerRow;
			}
			OverrideStickers();
			UpdateArrows();
			OverrideHighlight();
		}
		return;
	}
	if ((buttons & ::cFrontEndManager::Button_LeftShoulder) && m_uiSelectedPage != 0)
	{
		--m_uiSelectedPage;
		OverrideStickers();
		UpdateArrows();
	}
}
