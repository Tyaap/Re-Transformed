#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/Frontend/cGameDatabaseHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cHeaderHelper.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/SecondaryScreenManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The screen header of the front end (title text, the back/forward arrows and a star that lights up
// when every star of the game has been earned). There are two header layouts, selected by the bits of
// m_uHeaderMask; a table gives the scene and object hashes of each. TriggerOn and TriggerOff play the
// arrows in or out in the direction of travel (m_bForward) and, when every star is earned, the star's
// animation.
// Table entry (0x1C bytes): the default layer, the header scene, the first and second text objects,
// the arrow object, the scene with the star, and the star object.
// Identifiers that are not from the matched symbols are
// descriptive guesses: m_bForward and m_uHeaderMask (named in w31.overrides.csv), HeaderEntry and
// its members, Hashes, kHeaderCount, GetSceneManager, ShowStar, the animation name hashes'
// names are the strings the code hashes (they are original).

const int kHeaderCount = 2;

struct HeaderEntry
{
	unsigned int m_defaultLayer;    // +0x00 (0x00BDF7F4)
	unsigned int m_scene;           // +0x04
	unsigned int m_textObject1;     // +0x08
	unsigned int m_textObject2;     // +0x0C
	unsigned int m_arrowObject;     // +0x10
	unsigned int m_starScene;       // +0x14
	unsigned int m_starObject;      // +0x18
};

// the PC header and the original pad screen's (drawn on the secondary screen's layer)
static HeaderEntry Hashes[kHeaderCount] =
{
	{ 0, Hash("HEADER"), Hash("HEADER\\TITLE_TEXT"), Hash("HEADER\\SUB_TITLE_TEXT"), Hash("HEADER\\MAINGROUP"), Hash("COMPLETED_STAR"), Hash("COMPLETED_STAR\\COMPLETED_STAR_GROUP") },
	{ g_SecondaryScreen_Viewport, Hash("HEADER_WIIU"), Hash("HEADER_WIIU\\TITLE_TEXT"), Hash("HEADER_WIIU\\SUB_TITLE_TEXT"), Hash("HEADER_WIIU\\MAINGROUP"), Hash("COMPLETED_STAR_WIIU"), Hash("COMPLETED_STAR_WIIU\\COMPLETED_STAR_GROUP") }
};                                                                      // 0x00BDF7F4

// Going forward, with a text buffer of 0x100.

cHeaderHelper::cHeaderHelper()
{
	m_bForward = 1;
	m_pText = new CSizedStringGen(0x100);
}

// the header's text generator freed
cHeaderHelper::~cHeaderHelper()
{
	delete m_pText;
}

void cHeaderHelper::SetDetails(unsigned int textArgument, unsigned int text1, unsigned int text2,
	unsigned int headerMask, unsigned int layer)
{
	m_uHeaderMask = headerMask;

	for (unsigned int i = 0; i < kHeaderCount; ++i)
	{
		if ((m_uHeaderMask & (1u << i)) == 0)
		{
			continue;
		}
		if (!EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsSceneCreated(Hashes[i].m_scene))
		{
			if (layer == 0)
			{
				layer = Hashes[i].m_defaultLayer;
			}
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->CreateScene(Hashes[i].m_scene, true, layer);

			if (static_cast<unsigned int>(FeGameDatabaseHelpers::GetMaxStarsPossible()) <=
				static_cast<unsigned int>(FeGameDatabaseHelpers::GetStarsEarned()))
			{
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->CreateScene(Hashes[i].m_starScene, true, layer);
			}
		}

		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ShowObject(Hashes[i].m_arrowObject, true);

		SceneManager* const textScenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
		if (text1 != 0)
		{
			textScenes->ChangeTextObjectString(Hashes[i].m_textObject1, text1, textArgument);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ShowObject(Hashes[i].m_textObject1, true);
		}
		else
		{
			textScenes->HideObject(Hashes[i].m_textObject1, true);
		}

		SceneManager* const textScenes2 = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
		if (text2 != 0)
		{
			textScenes2->ChangeTextObjectString(Hashes[i].m_textObject2, text2, textArgument);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ShowObject(Hashes[i].m_textObject2, true);
		}
		else
		{
			textScenes2->HideObject(Hashes[i].m_textObject2, true);
		}
	}
}

void cHeaderHelper::TriggerOnForward()
{
	for (unsigned int i = 0; i < kHeaderCount; ++i)
	{
		if ((m_uHeaderMask & (1u << i)) != 0)
		{
			if (static_cast<unsigned int>(FeGameDatabaseHelpers::GetMaxStarsPossible()) <=
				static_cast<unsigned int>(FeGameDatabaseHelpers::GetStarsEarned()))
			{
				if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->IsInFrontEnd())
				{
					EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ShowObject(Hashes[i].m_starObject, true);
					EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hashes[i].m_starObject, Hash("ANIM_START"), Hash("ANIM_END"), PLAYBACK_LINEAR, true);
				}
			}
			else if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->IsInFrontEnd())
			{
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(Hashes[i].m_starObject, true);
			}
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hashes[i].m_arrowObject, Hash("BACK_OFF"), Hash("BACK_ON"), PLAYBACK_LINEAR, true);
		}
	}
}

void cHeaderHelper::TriggerOnBack()
{
	for (unsigned int i = 0; i < kHeaderCount; ++i)
	{
		if ((m_uHeaderMask & (1u << i)) != 0)
		{
			if (static_cast<unsigned int>(FeGameDatabaseHelpers::GetMaxStarsPossible()) <=
				static_cast<unsigned int>(FeGameDatabaseHelpers::GetStarsEarned()))
			{
				if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->IsInFrontEnd())
				{
					EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ShowObject(Hashes[i].m_starObject, true);
					EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hashes[i].m_starObject, Hash("ANIM_START"), Hash("ANIM_END"), PLAYBACK_LINEAR, true);
				}
			}
			else if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->IsInFrontEnd())
			{
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(Hashes[i].m_starObject, true);
			}
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hashes[i].m_arrowObject, Hash("FORWARD_OFF"), Hash("FORWARD_ON"), PLAYBACK_LINEAR, true);
		}
	}
}

bool cHeaderHelper::HasHeaderHelperAnimFinished()
{
	for (unsigned int i = 0; i < kHeaderCount; ++i)
	{
		if ((m_uHeaderMask & (1u << i)) != 0)
		{
			if (!EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsObjectAnimFinished(Hashes[i].m_arrowObject))
			{
				return false;
			}
		}
	}
	return true;
}

void cHeaderHelper::TriggerOffBack()
{
	for (unsigned int i = 0; i < kHeaderCount; ++i)
	{
		if ((m_uHeaderMask & (1u << i)) != 0)
		{
			if (static_cast<unsigned int>(FeGameDatabaseHelpers::GetMaxStarsPossible()) <=
				static_cast<unsigned int>(FeGameDatabaseHelpers::GetStarsEarned()))
			{
				if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->IsInFrontEnd())
				{
					EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ShowObject(Hashes[i].m_starObject, true);
					EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hashes[i].m_starObject, Hash("ANIM_END"), Hash("ANIM_START"), PLAYBACK_LINEAR, true);
				}
			}
			else if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->IsInFrontEnd())
			{
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(Hashes[i].m_starObject, true);
			}
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hashes[i].m_arrowObject, Hash("FORWARD_OFF_START"), Hash("FORWARD_OFF_END"), PLAYBACK_LINEAR, true);
		}
	}
}

void cHeaderHelper::TriggerOffForward()
{
	for (unsigned int i = 0; i < kHeaderCount; ++i)
	{
		if ((m_uHeaderMask & (1u << i)) != 0)
		{
			if (static_cast<unsigned int>(FeGameDatabaseHelpers::GetMaxStarsPossible()) <=
				static_cast<unsigned int>(FeGameDatabaseHelpers::GetStarsEarned()))
			{
				if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->IsInFrontEnd())
				{
					EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ShowObject(Hashes[i].m_starObject, true);
					EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hashes[i].m_starObject, Hash("ANIM_END"), Hash("ANIM_START"), PLAYBACK_LINEAR, true);
				}
			}
			else if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->IsInFrontEnd())
			{
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(Hashes[i].m_starObject, true);
			}
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hashes[i].m_arrowObject, Hash("BACK_OFF_START"), Hash("BACK_OFF_END"), PLAYBACK_LINEAR, true);
		}
	}
}

void cHeaderHelper::Kill()
{
	for (unsigned int i = 0; i < kHeaderCount; ++i)
	{
		if ((m_uHeaderMask & (1u << i)) != 0)
		{
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->KillScene(Hashes[i].m_scene);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->KillScene(Hashes[i].m_starScene);
		}
	}
}

void cHeaderHelper::TriggerOn()
{
	if (m_bForward != 0)
	{
		TriggerOnForward();
	}
	else
	{
		TriggerOnBack();
	}
}

void cHeaderHelper::TriggerOff(bool back)
{
	m_bForward = !back;
	if (m_bForward)
	{
		TriggerOffForward();
	}
	else
	{
		TriggerOffBack();
	}
}
