#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/EmSumoToolNode.h"

#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/GrandPrixTournament.h"
#include "Libraries/Race/Source/MessageManager.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/Race/Source/PauseHandler.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/Race/Source/RaceAppFrontEnd.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/ResourceList.h"
#include "Libraries/Race/Source/ResourceManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Race/Source/SaveLoadBridge.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/MemoryCard/Common/SeMemoryCardManager.h"
#include "SeCore/Common/SeMessageManager.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "Libraries/Race/Source/SecondaryScreenManager.h"
#include "SlInput/Common/SlInput.h"
#include "Libraries/Race/Source/SoftResetManager.h"
#include "Libraries/StatManager/Common/Source/StatManager.h"
#include "Libraries/StatManager/Common/Source/StatSimple.h"
#include "Libraries/SumoPlatform/Common/SumoAchievementData.h"
#include "Libraries/SumoPlatform/Common/SumoDLCObject_Platform_Base.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoUser.h"
#include "Libraries/SumoPlatform/Common/SumoUserManager.h"
#include "Libraries/SumoPlatform/Common/SumoUser_Platform.h"

#include "Libraries/Race/Source/User.h"
#include "Libraries/Race/Source/UserManager.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "SeAudio_Wwise/Common/SeGameResult.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/RacingGame/SmsMsgParam.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include <new>
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <math.h>
#include <emmintrin.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "Libraries/Race/Source/RacingGame/SumoDLCCallback.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "Libraries/Race/Source/SumoUserEvent.h"
#include "Libraries/SumoPlatform/Common/AchievementSystem.h"
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "Libraries/Race/Source/Frontend/cASNProfile.h"

#include "Libraries/Movie/Source/MoviePlayer2.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include "SlInput/Common/SlGamepadVirtual_Platform.h"
#include "Libraries/Navigation/Common/Source/NavUtils.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeLocatorManager.h"
#include "Libraries/SumoPlatform/Common/SumoUserInfoCache.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeDebugRenderManager.h"
#include "SlInput/Common/SlKeyboard.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"

#include "SlGI/Common/SlGIDeferredShadingTask.h"
#include "SePostFx/Common/SeToneMappingRefNode_Attributes.h"
#include "SlRender/Common/SlRenderer.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeRender/Common/SeWindowManager.inl"
#include "Libraries/Race/Source/RacingGame/SumoPlatformInitData.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "SlInput/Common/SlInputDevice.h"
#include "SeRender/Common/SeEntity.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeManagerBaseTypes.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "SeWorkspace/Common/SeWorkspaceManager.h"
#include "SeRender/Common/SeAreaManager.h"
#include "SlFile/Common/SlFile.h"
#include "SlFile/Common/SlFileSystemPackFile.h"
#include "ATG/SumoLibraries/Sdk/SlFile/Common/SlFileBanks.h"
#include "Libraries/Race/Source/Frontend/cNetwork.h"
#include "Libraries/Race/Source/AnimSequenceManager.h"
#include "SeParticle/Common/SeParticleManager.h"
#include "Libraries/Water/Common/WaterManager.h"
#include "SeRender/Common/SeWindow.h"
#include "Libraries/Race/Source/GameDataLoader.h"
#include "Libraries/SumoNet/SumoNet/NetManager.h"
#include "Libraries/SumoNet/SumoNet/SumoNetVoiceManager.h"

#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/SumoPlatform/Common/SumoPlatformLanguage.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlCore/Common/SlDebug.h"
#include "SlCore/Common/SlString.h"
#include "Libraries/Race/Source/RacingGame/eFrontEndMode.h"
#include "SlRender/Common/SlThreadScratch.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include "SeCore/Common/SeBuildStamp.h"

class SeMenu;

// The run-time class information accessors of the node classes above: GetManager returns the manager
// the class' SE_RTTI block points at, when set, GetManagerListVisible and
// Get/SetMetaFileSerialise read or write words of the block and GetSE_RTTI returns
// the block itself. The blocks are statics; each is declared extern below.
// The g_<Class>_RTTI names are descriptive.

const char* g_GameManager_configFile = "config\\config.txt";  // 0x00B63C18
unsigned int GameManager::m_sThreshHit = 0x80000000;                 // 0x00B63C1C  GameManager::m_sThreshHit
unsigned int GameManager::m_sNoRepeat = 0x40000000;                  // 0x00B63C20  GameManager::m_sNoRepeat
unsigned int GameManager::m_sNewAward = 0x20000000;                  // 0x00B63C24  GameManager::m_sNewAward
unsigned int GameManager::m_sAnyAward = 0x10000000;                  // 0x00B63C28  GameManager::m_sAnyAward
extern const char* g_GameManager_soundPackages[7] = {
	"StreamsMulti.pck", "SoundBanks.pck", "StreamsEng.pck", "StreamsFra.pck",
	"StreamsIta.pck", "StreamsGer.pck", "StreamsSpa.pck"
};          // 0x00B63C2C
SumoPlatformTitleId g_GameManager_titleIds[7] =
{
	{ "BLES01646", "BLES01646", 7 },
	{ "BLUS30839", "BLUS30839", 10 },
	{ "BLAS50540", "BLAS50540", 10 },
	{ "NPEB01232", "BLES01646", 7 },
	{ "NPUB31090", "BLUS30839", 10 },
	{ "NPHB00519", "BLAS50540", 10 },
	{ 0, 0, 0 }
};    // 0x00B63C48
// the game's title ids (the console releases'; handed on unused on PC)
int g_bDLCCorrupt;                                                           // 0x00BC7390
int g_bDLCCorruptWarningDisplayed;                                           // 0x00BC7394
int GameManager::m_bPastTitleScreen;                                             // 0x00BC73C0
int g_tDLCState;                                                             // 0x00BC73CC
int g_bResetDLC;                                                             // 0x00BC73D0
int g_bDLCProcessComplete;                                       // 0x00BC73D4
ResourceList g_ResourceList_Static;                // 0x00BC7428
// the dynamic initializer of the game's configuration (no destructor is registered)
GameConfig g_GameConfig;                                           // 0x00BC7430
static ResourceList m_GlobalAudioData;                  // 0x00BC742C
SlStringT<char> g_StatdataTxtName("statdata.txt");                                 // 0x00BC7548  only constructed and destroyed

namespace
{
	// GameManager members past the bases (it has three, so nothing is generated for them)

	const unsigned int kStatValueMask = 0xFFFFFF;
	const unsigned int kStatFlagsMask = 0xFF000000;

	const unsigned int kTagLineSize = 0x96;

	const float kQuitFadeTime = 0.2f;

	enum
	{
		kDLCState_Check,
		kDLCState_Pending,
		kDLCState_Received,
		kDLCState_Done
	};

	// steam application ids of the downloadable content
	// Guessed: the names.
	enum
	{
		kAppId_MetalSonicAndOutrun = 0x3811C,
		kAppId_DLC2 = 0x40998,
		kAppId_DLC3 = 0x422B6
	};

	const unsigned int kTagLineBufferSize = 0x96;

	enum
	{
		kUserEvent_ConnectionChanged = 0,
		kUserEvent_SignInChanged = 1
	};

	const char* const kResidentResources[] = {
		"ui\\frontend\\SmallLoading\\SmallLoading",
		"ui\\frontend\\Pop_Ups\\Pop_Ups",
		"ui\\frontend\\CommonProjects\\CommonProjects",
		"ui\\frontend\\goaltext\\goaltext",
		"ui\\frontend\\worldtoureventstext\\worldtoureventstext",
		"ui\\frontend\\StickersText\\StickersText",
	};

	enum
	{
		kPackage_StreamsMulti = 0,
		kPackage_SoundBanks = 1,
		kPackage_English = 2,
		kPackage_French = 3,
		kPackage_Italian = 4,
		kPackage_German = 5,
		kPackage_Spanish = 6
	};

	const float kVoiceIconOffDelay = 0.5f;
	const float kSoundWait = 0.01f;

	// kept: the DLC callback, its address passed to AddDLCCallbackFunc
	void OnDLCCallback(SumoDLCCallbackData* data)                    // 0x006755D0
	{
		if (data->m_status == 0)
		{
			g_tDLCState = kDLCState_Done;
		}
		if (data->m_status == 1)
		{
			g_tDLCState = 1;
			g_bDLCProcessComplete = 1;
		}
	}
}

char g_GameManager_StickerName[0x40];                                // 0x00BC75D0

// debug toggles, also exposed by RaceHandler (the original's names)
int g_PresenceDebugDrawEnabled;                                             // 0x00BC7384
int g_SignInDebugDrawEnabled;                                               // 0x00BC7388

void SeThreadResumeRenderTask(SlRenderContext&, void*);                                            // 0x00675080

int g_GameManager_debugResetNetwork;                 // 0x00BC739C
int g_GameManager_debugShowSignIn;                   // 0x00BC7378
int g_GameManager_debugShowOnlineSignIn;             // 0x00BC737C
int g_GameManager_debugIssueAchievements;            // 0x00BC7380
int g_GameManager_gameDatabaseLoaded;                // 0x00BC738C
// the Wwise file packages: StreamsMulti, SoundBanks, then the streams of English, French, Italian,
// German and Spanish; their ids beside them
unsigned int g_GameManager_soundPackageIds[7];       // 0x00BC73A0
// OnUpdate's pack_file: the gameassets, frontend and gamedata pack file systems
SlFileSystemPackFile* g_GameManager_OnUpdate_packFile[3];   // 0x00BC7610
void ResourceManager_FlushGlobalResources();                // 0x0072BB80

int GameManager::m_bSoftResetToTitle;                                             // 0x00BC73C8

GameManager* GameManager::ms_pSE_RTTI_SINGLETON;                           // 0x00E9A408
int GameManager::m_bPassingTitleScreen;                                     // 0x00BC73C4

// the game data load is running (a folded getter, 0x004F3BE0)
bool GameManager::IsGameDataLoading() const
{
	return m_state == kState_GameDataLoading;
}

// StateTimer has no file of its own; its one out-of-line member sits next to the HUD overlay
// code. True once the elapsed time reaches the limit.
bool StateTimer::HasExpired() const
{
	return m_fElapsed >= m_fLimit;                                      // true once the limit is reached
}

// 0x0066F540 folded on PC with CameoObjectManager::OnReset
int GameManager::OnReset()
{
	return this->::SeManagerBase::OnReset();
}

// the pop-up close callback of OnSumoUserEvent: soft resets to the title screen
void OnSignInPopUpClosed(void*, int)                                   // 0x00674B10
{
	SoftResetManager::ms_pSE_RTTI_SINGLETON->Reset(SoftResetType_SignIn);
	if (static_cast<unsigned char>(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_listenerOnCamera) != 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_resetPending = 1;
	}
}

void GameManager_OnPlatformEvent(int event, void*, void*)
{
	if (event == 0)
	{
		if (Network_IsNetworkGame() && Network_AmIHost() && Network_GetNumPlayingPeers() > 1)
		{
			Network_FindNewHost();
		}
		SeApp::ms_pSingleton->SetAppState(SeApp::SeAppState_Quit);
		return;
	}
	if (event == 6)
	{
		if ((RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing || RaceHandler::m_eRaceSituation == ::eRaceSituation_Countdown) &&
			!GameManager::ms_pSE_RTTI_SINGLETON->m_pauseHandler.IsPaused())
		{
			for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
			{
				const Racer* const racer = (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace) ? RaceHandler::m_ppCar[i] : 0;
				if (racer->m_control == cFrontEndManager::m_MasterPlayerDevice)
				{
					GameManager::ms_pSE_RTTI_SINGLETON->m_pauseHandler.StartPausePlatformCallback(i, 8, 1, 1);
					return;
				}
			}
		}
	}
	else if (event == 5)
	{
		SumoPlatform::GetInstance();
		if (!MoviePlayer2::IsMovieRunning())
		{
			SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->m_enabled = 1;
			if (RaceHandler::m_pWorld != 0)
			{
				if (GameManager::ms_pSE_RTTI_SINGLETON->m_pauseHandler.IsPaused())
				{
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_Pause, OutputRouting_Main);
				}
				else
				{
					RaceHandler::m_pWorld->m_pAudioManager->PlayMusic();
				}
			}
			else
			{
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_TitleScreen, OutputRouting_Main);
			}
		}
	}
}

// The rotation matrix of three angles (x, y, z).
void TemporaryMathHelpers::SetRotationXYZ(const SlSimdMath::SlVector4& angles, SlSimdMath::SlMatrix4& matrix)
{
	const float sinX = sin(angles.X());
	const float sinY = sin(angles.Y());
	const float sinZ = sin(angles.Z());
	const float cosX = cos(angles.X());
	const float cosY = cos(angles.Y());
	const float cosZ = cos(angles.Z());
	__m128 row0 = SlSimdMath::SlVec(cosY * cosZ + sinX * sinY * sinZ, cosX * sinZ, cosY * sinX * sinZ - cosZ * sinY, 0.0f).m;
	__m128 row1 = SlSimdMath::SlVec(cosZ * sinX * sinY - cosY * sinZ, cosX * cosZ, sinZ * sinY + cosY * cosZ * sinX, 0.0f).m;
	__m128 row2 = SlSimdMath::SlVec(sinY * cosX, -sinX, cosY * cosX, 0.0f).m;
	__m128 row3 = SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f).m;
	_MM_TRANSPOSE4_PS(row0, row1, row2, row3);
	SlSimdMath::SlVec(row0).Store(matrix.row[0]);
	SlSimdMath::SlVec(row1).Store(matrix.row[1]);
	SlSimdMath::SlVec(row2).Store(matrix.row[2]);
	SlSimdMath::SlVec(row3).Store(matrix.row[3]);
}

SlSimdMath::SlVector4 TemporaryMathHelpers::GetClosestPointOnLineSegment(const SlSimdMath::SlVector4& point,
	const SlSimdMath::SlVector4& start,
	const SlSimdMath::SlVector4& end)
{
	const SlSimdMath::SlVec first(start);
	const SlSimdMath::SlVec last(end);
	const SlSimdMath::SlVec along = last - first;
	const float projection = SlSimdMath::Dot3(SlSimdMath::SlVec(point) - first, along).X();
	const float lengthSquared = SlSimdMath::Dot3(along, along).X();
	if (lengthSquared == 0.0f)
	{
		return first;
	}
	const float t = projection / lengthSquared;
	if (t <= 0.0f)
	{
		return first;
	}
	if (t >= 1.0f)
	{
		return last;
	}
	return along * t + first;
}

int GameManager::OnOpen()
{
	m_pUserManager = new UserManager();
	ResourceManager::Open();
	SeApp::ms_pSingleton->AddCallback(this, 0);
	SeApp::ms_pSingleton->AddCallback(this, 2);
	SeApp::ms_pSingleton->AddCallback(this, 1);
	SeApp::ms_pSingleton->AddCallback(this, 4);
	SeApp::ms_pSingleton->AddCallback(this, 5);
	SaveLoadBridge::Initialise();
	SlInput::SetEventHandler(static_cast<SlInputEventHandler*>(this));
	return SeManagerBase::OnOpen();
}

int GameManager::OnCreate()
{
	SumoPlatformPreInitData data;
	::MessageManager::Init();
	RaceHandler::OnCreate();
	data.m_titleIds = g_GameManager_titleIds;
	data.m_useSteam = SeApp::ms_pSingleton->FindCommandLineArg("nosteam") == 0;
	SumoPlatform::GetInstance()->PreInit(data);
	return 1;
}

void GameManager::OnDelete()
{
	SeNodeBase::OnDelete();
	RaceHandler::OnDelete();
}

// the render task OnTrigger queues
void FrontEndRenderTask(SlRenderContext&, void*)
{
	SlThreadScratch_BeginMove();
}

// the other render task GameManager::OnTrigger can queue
void SeThreadResumeRenderTask(SlRenderContext&, void*)
{
	SeThread_ResumeIfWaiting();
}

void GameManager::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszIcon = "Icons/Sonic.bmp";
}

void GameManager::OnPreUpdate()
{
	if (m_state <= kState_Racing)
	{
		const float dt = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		if (!m_pauseHandler.IsPaused() &&
			(m_nodeFlags & SeNodeBaseFlag_EnableUpdate) != 0)
		{
			RaceHandler::PreUpdate(dt);
		}
	}
}

unsigned int GameManager::IsE3Demo()
{
	return m_e3Demo;
}

void GameManager::SetE3Demo(unsigned int demo)
{
	m_e3Demo = demo;
}

int GameManager::CountAwardedStickers(::User* user)
{
	int count = 0;
	const int numStickers = m_numStickers;
	if (numStickers == 0 || m_pStickerSheet == 0 || user == 0)
	{
		return 0;
	}
	for (unsigned int i = 0; static_cast<int>(i) < m_numStickers; ++i)
	{
		Stat_Base* const stat = user->m_stats.GetByIndex(i);
		if (stat != 0)
		{
			unsigned int value;
			stat->m_pParams->GetValue(&value);
			if ((value & m_sThreshHit) != 0)
			{
				++count;
			}
		}
	}
	return count;
}

unsigned int GameManager::GetStickerValue(::User* user, unsigned int index)
{
	if (m_numStickers != 0 && user != 0)
	{
		Stat_Base* const stat = user->m_stats.GetByIndex(index);
		if (stat != 0)
		{
			unsigned int value;
			stat->m_pParams->GetValue(&value);
			return value & kStatValueMask;
		}
	}
	return 0;
}

int GameManager::IsStickerAwardedByIndex(::User* user, unsigned int index)
{
	if (m_numStickers != 0 && user != 0)
	{
		Stat_Base* const stat = user->m_stats.GetByIndex(index);
		if (stat != 0)
		{
			unsigned int value;
			stat->m_pParams->GetValue(&value);
			if ((value & m_sThreshHit) != 0)
			{
				return 1;
			}
		}
	}
	return 0;
}

Column* GameManager::GetStickerSpreadsheetInfo(int index)
{
	if (m_numStickers != 0 && m_pStickerSheet != 0)
	{
		return m_pStickerSheet->GetColumnByIndex(index);
	}
	return 0;
}

unsigned int GameManager::GetJustAwardedStickerValueByIndex(::User* user, unsigned int index)
{
	if (m_numStickers == 0 || m_pStickerSheet == 0 || user == 0)
	{
		return 0;
	}
	Stat_Base* const stat = user->m_stats.GetByIndex(index);
	if (stat == 0)
	{
		return 0;
	}
	Column* const info = m_pStickerSheet->GetColumnByIndex(index);
	if (info == 0)
	{
		return 0;
	}
	const int include = info->GetInt("Include", 0);
	if (include == 0)
	{
		return 0;
	}
	unsigned int value;
	stat->m_pParams->GetValue(&value);
	if ((m_sAnyAward & value) == 0 || static_cast<int>(value & kStatValueMask) < include)
	{
		return 0;
	}
	return value & kStatValueMask;
}

int GameManager::IsStickerNewByIndex(::User* user, unsigned int index)
{
	if (m_numStickers != 0 && m_pStickerSheet != 0 && user != 0)
	{
		Stat_Base* const stat = user->m_stats.GetByIndex(index);
		if (stat != 0)
		{
			unsigned int value;
			stat->m_pParams->GetValue(&value);
			if ((value & m_sNewAward) != 0)
			{
				return 1;
			}
		}
	}
	return 0;
}

void GameManager::SetStickerNotToBeNewAnyMoreByIndex(::User* user, unsigned int index)
{
	if (m_numStickers != 0 && m_pStickerSheet != 0 && user != 0)
	{
		Stat_Base* const stat = user->m_stats.GetByIndex(index);
		if (stat != 0)
		{
			unsigned int value;
			stat->m_pParams->GetValue(&value);
			static_cast<StatSimple*>(stat)->m_params.m_value = ~m_sNewAward & value;
		}
	}
}

// AwardAchievement: the master user's achievement (by id) issued through the platform's achievement
// system; the PC body takes the sticker name (for the error message) and the id -- two arguments where the
// matched symbol has one. ModifySticker: a user's sticker stat (by the FNV-1a hash of its name) gains an
// amount (or the bits, when asked); reaching its threshold awards it: the first award (m_sAnyAward) of the
// master pad user is remembered (the last eight, and the profile's three slots, sent to the party when
// online), the racer of that user is told (scoring message HASH_Score_SpecialStickerAwarded with the name), a non-repeatable
// sticker is closed (m_sNoRepeat), the award flagged new and the achievement issued for the master
// device's user. The FNV-1a string hash (with a seed) is HashName (SlCore FnvHashLiteral.h).
void GameManager::AwardAchievement(const char* name, int id)
{
	if (m_configuredDemo != 0)
	{
		return;
	}
	SumoPlatform* const platform = SumoPlatform::GetInstance();
	SumoUser* const user = SumoPlatform::GetInstance()->m_userManager.GetMasterUser();
	const unsigned int count = user->m_achievementCount;
	SumoAchievement** const list = user->m_ppAchievements;
	if (count == 0 || list == 0)
	{
		return;
	}
	SumoAchievement* achievement = 0;
	for (unsigned int i = 0; i < count; ++i)
	{
		if (list[i]->m_id == id)
		{
			achievement = list[i];
			break;
		}
	}
	if (achievement == 0)
	{
		SlDebugPrintfNoLevel("ERROR: Tried to issue achievement %s but couldn't find it!\n", name);
		return;
	}
	platform->m_achievements.Issue(user, achievement);
}

int GameManager::GetStickerCriteria(const char* name)
{
	if (m_numStickers != 0 && m_pStickerSheet != 0)
	{
		Column* const info = m_pStickerSheet->GetColumnByName(name);
		if (info != 0)
		{
			return info->GetInt("Criteria", 0);
		}
	}
	return 0;
}

void GameManager::StickersReset()
{
	m_numJustAwarded = 0;
	if (static_cast<unsigned int>(m_numStickers) != 0 && m_pStickerSheet != 0)
	{
		m_pUserManager->ResetStats(static_cast<unsigned int>(m_numStickers),
			m_pStickerSheet);
	}
	memset(m_justAwarded, 0, sizeof(m_justAwarded));
}

void GameManager::TutorialInit()
{
	m_pTutorialSheet = 0;
	m_numTutorials = 0;
	Worksheet* const sheet = GameDatabase::m_TutorialExcelData.GetWorksheet("Sheet1");
	m_pTutorialSheet = sheet;
	if (sheet != 0)
	{
		m_numTutorials = sheet->m_columnCount;
	}
}

char* GameManager::GetTutorialString(unsigned char index, unsigned char)
{
	if (index < m_numTutorials && m_pTutorialSheet != 0)
	{
		const int text = m_pTutorialSheet->GetColumnByIndex(index)->GetInt("TutTextHash", 0);
		return static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())
			->GetTextString(Hash("HUD_1PLAYER_P1"), text);
	}
	return 0;
}

void GameManager::StatsInit()
{
	m_numStickers = 0;
	m_pStickerSheet = 0;
	m_numStickers =
		m_pUserManager->InitStats(&m_pStickerSheet);
}

void ResetDLC()
{
	g_bDLCCorrupt = 0;
	g_bDLCCorruptWarningDisplayed = 0;
	SumoPlatform::GetInstance()->m_userManager.GetMasterUser()->m_dlc.ClearDLCCallbacks();
	g_tDLCState = kDLCState_Check;
	g_bDLCProcessComplete = 0;
	GameDatabase::m_bMetalSonicAndOutrunDLCAvailable = 0;
	GameDatabase::m_bDLC3Available = 0;
	GameDatabase::m_bDLC4Available = 0;
}

void CheckDLC()
{
	SumoPlatform* const platform = SumoPlatform::GetInstance();
	switch (g_tDLCState)
	{
	case kDLCState_Check:
		platform->m_userManager.GetMasterUser()->m_dlc.AddDLCCallbackFunc(OnDLCCallback);
		if (SteamApps() != 0 && SteamApps()->BIsSubscribedApp(kAppId_MetalSonicAndOutrun))
		{
			GameDatabase::m_bMetalSonicAndOutrunDLCAvailable = 1;
		}
		if (SteamApps() != 0 && SteamApps()->BIsSubscribedApp(kAppId_DLC2))
		{
			GameDatabase::m_bDLC3Available = 1;
		}
		if (SteamApps() != 0 && SteamApps()->BIsSubscribedApp(kAppId_DLC3))
		{
			GameDatabase::m_bDLC4Available = 1;
		}
		g_tDLCState = kDLCState_Done;
		break;
	case kDLCState_Pending:
		g_tDLCState = kDLCState_Received;
		break;
	}
}

void GameManager::DLCUpdate()
{
	if (g_bResetDLC != 0)
	{
		ResetDLC();
		g_bResetDLC = 0;
	}
	if (SumoPlatform::GetInstance()->m_userManager.GetMasterUser()->GetStatus() != SumoUser::kStatus_NotSignedIn)
	{
		if (m_bPastTitleScreen == 0)
		{
			ResetDLC();
			return;
		}
		CheckDLC();
	}
	if (m_bPastTitleScreen == 0)
	{
		ResetDLC();
	}
}

int GameManager::IsPreLoadComplete()
{
	return m_state == kState_PreLoaded || m_state == kState_Racing;
}

void GameManager::StartLoadResidentData()
{
	m_state = kState_LoadResident;
}

bool GameManager::IsResidentDataLoaded()
{
	return m_state >= kState_Racing;
}

void GameManager::ReturnToFrontEnd()
{
	SoftResetManager::ms_pSE_RTTI_SINGLETON->RemoveListener(static_cast<SoftResetInterface*>(this));
	RaceApp_FrontEndManager::ms_pSE_RTTI_SINGLETON->OnTrigger();
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_returnToFrontEnd = 1;
}

void GameManager::OnPostUpdate()
{
	if (m_state <= kState_Racing)
	{
		const float dt = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		if (!m_pauseHandler.IsPaused() &&
			(m_nodeFlags & SeNodeBaseFlag_EnableUpdate) != 0)
		{
			RaceHandler::PostUpdate(dt);
		}
	}
}

void GameManager::OnSynchronisedUpdate()
{
	if (m_state <= kState_Racing)
	{
		RaceHandler::SynchronisedUpdate();
	}
}

void GameManager::OnRender()
{
	if (m_state == kState_Racing)
	{
		m_pauseHandler.Render();
		RaceHandler::Render();
	}
}

void GameManager::ChangeTagString(const char* text)
{
	CSizedStringGen* const tagLine = m_pTagLine;
	sprintf_s(tagLine->m_pBuffer, kTagLineSize, "%s", text);
	const unsigned int object = Hash("TAGLINE\\TAGLINE");
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ChangeTextObjectString(object, m_pTagLine);
}

int GameManager::IsGameTournament()
{
	const EventInfo* const event = g_GameConfig.m_pEvent;
	return event != 0 && event->m_numRounds > 1;
}

void GameManager::InitTournamentRound(unsigned int round)
{
	const EventInfo* const event = g_GameConfig.m_pEvent;
	g_GameConfig.AddTrack(event->m_tracks[round], event->m_mirrored[round] != 0);
}

void GameManager::InitNextTournamentRound()
{
	const EventInfo* const event = g_GameConfig.m_pEvent;
	const unsigned int round = GrandPrixTournament::m_CurrentRound;
	g_GameConfig.AddTrack(event->m_tracks[round], event->m_mirrored[round] != 0);
}

// the user callback registered in OnPostManagersInitialised (SumoUserManager::AddUserCallbackFunc):
// a sign-in change of the master user resets the DLC state and, when it matters (profile loaded,
// online menus or a network game), opens the "signed in user changed" pop-up; a lost connection
// during an online session opens the "network connection lost" one
void OnSumoUserEvent(SumoUserEvent* event)                              // 0x00675940
{
	if (event == 0)
	{
		return;
	}
	switch (event->m_kind)
	{
	case kUserEvent_ConnectionChanged:
	{
		if (event->m_user == 0)
		{
			return;
		}
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode != eFrontEndMode_Online &&
			!Network_IsNetworkGame())
		{
			return;
		}
		if (event->m_user->m_pImpl->m_isMaster &&
			event->m_user->IsConnectionLost())
		{
			PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kDIALOG_NETWORK_LOST_CONNECTION"),
				OnSignInPopUpClosed, 0, 0xFFFFFFFF, 1, 0, 0xFFFFFFFF, 0);
			PopUpManager::ms_pSE_RTTI_SINGLETON->SetReturnFocus(1);
		}
		break;
	}
	case kUserEvent_SignInChanged:
	{
		if (event->m_user == 0)
		{
			return;
		}
		if (event->m_user->m_pImpl->m_isMaster)
		{
			ResetDLC();
		}
		if (GameManager::m_bPastTitleScreen == 0 &&
			SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->m_state == SeMemoryCardManager::kState_Idle)
		{
			return;
		}
		bool online = false;
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_Online ||
			Network_IsNetworkGame())
		{
			online = true;
		}
		const SumoUser_Platform* const impl = event->m_user->m_pImpl;
		if (impl->m_isMaster || online)
		{
			if (PartyManager::IsMemberEnabled(impl->m_pad))
			{
				PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kSIGNIN_CHANGE"), OnSignInPopUpClosed, 0,
					0xFFFFFFFF, 1, 0, 0xFFFFFFFF, 0);
				PopUpManager::ms_pSE_RTTI_SINGLETON->SetReturnFocus(1);
			}
		}
		break;
	}
	}
}

SE_RTTI* GameManager::GetSE_RTTI() const
{
	return &GameManager::m_SE_RTTI;
}

SE_RTTI* GameManager::GetSE_RTTIPtr() const
{
	return &GameManager::m_SE_RTTI;
}

SeManagerBase* GameManager::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int GameManager::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int GameManager::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void GameManager::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void GameManager::OnClose()
{
	ResourceManager::Close();
	UserManager* const users = m_pUserManager;
	if (users != 0)
	{
		delete users;
	}
	m_pUserManager = 0;
	SeManagerBase::OnClose();
}

int GameManager::WasJustAwarded(::User* user, const char* name)
{
	if (m_numStickers != 0 && user != 0)
	{
		Stat_Base* const stat = user->m_stats.Get(HashName(name, kFnvOffsetBasis), 0);
		if (stat != 0)
		{
			unsigned int value;
			stat->m_pParams->GetValue(&value);
			if ((value & m_sAnyAward) != 0)
			{
				return 1;
			}
		}
	}
	return 0;
}

void GameManager::ZeroSticker(::User* user, const char* name)
{
	if (m_numStickers != 0 && m_pStickerSheet != 0 && user != 0)
	{
		Stat_Base* const stat = user->m_stats.Get(HashName(name, kFnvOffsetBasis), 0);
		if (stat != 0)
		{
			unsigned int value;
			stat->m_pParams->GetValue(&value);
			static_cast<StatSimple*>(stat)->m_params.m_value = value & kStatFlagsMask;
		}
	}
}

void GameManager::ModifySticker(::User* user, const char* name, int amount, unsigned int setBits)
{
	if (m_configuredDemo != 0 || m_numStickers == 0 || m_pStickerSheet == 0 || user == 0)
	{
		return;
	}
	const unsigned int hash = HashName(name, kFnvOffsetBasis);
	int index = 0;
	Stat_Base* const stat = user->m_stats.Get(hash, &index);
	Column* const column = m_pStickerSheet->GetColumnByIndex(static_cast<unsigned int>(index));
	if (stat == 0 || column == 0)
	{
		return;
	}
	const int order = column->GetInt("Order", 0);
	unsigned int value;
	stat->m_pParams->GetValue(&value);
	const int closed = (m_sNoRepeat & value) != 0;
	const int thresholdHit = (m_sThreshHit & value) != 0;
	const int achievement = column->GetInt("Achievement", 0);
	if (closed)
	{
		return;
	}
	const unsigned int high = value & 0xFF000000;
	unsigned int count = value & 0xFFFFFF;
	if (setBits == 0)
	{
		count = count + static_cast<unsigned int>(amount);
	}
	else
	{
		count = count | static_cast<unsigned int>(amount);
	}
	const int threshold = column->GetInt("Threshold", 0);
	if (threshold == 0 || static_cast<int>(count) >= threshold)
	{
		count |= m_sAnyAward;
		if (!thresholdHit)
		{
			if ((high & m_sAnyAward) == 0)
			{
				if (static_cast<::User*>(m_pUserManager->GetMasterPadUser()) == user)
				{
					const int recent = m_numJustAwarded;
					if (recent < 8)
					{
						m_justAwarded[recent] = static_cast<char>(index);
						::cASNProfile* const profile = g_ASNProfile;
						if (profile != 0)
						{
							for (unsigned int slot = 0; slot < 3; ++slot)
							{
								if (profile->m_stickers[slot] == 999)
								{
									profile->m_stickers[slot] = index;
									if (Network_IsJoinedGame())
									{
										const ::cASNProfile* const p = g_ASNProfile;
										Network_SetLocalStickers(PartyManager::GetMasterMember(), p->m_stickers[0],
											p->m_stickers[1], p->m_stickers[2]);
									}
									break;
								}
							}
						}
					}
					++m_numJustAwarded;
				}
			}
			const int racers = RaceHandler::m_iNumActiveRacers;
			for (int i = 0; i < racers; ++i)
			{
				Racer* const racer = RaceHandler::GetCar(i);
				if (racer != 0 && racer->m_pUser != 0 && racer->m_pUser == user)
				{
					strcpy_s(g_GameManager_StickerName, 0x40, name);
					SMS::MsgParam param;
					param.m_string = g_GameManager_StickerName;
					racer->HandleScoringMessage(HASH_Score_SpecialStickerAwarded, &param, 1);
					break;
				}
			}
			if (column->GetInt("Repeatable", 0) == 0)
			{
				count |= m_sNoRepeat;
			}
			count |= m_sNewAward;
			if (user->m_device == cFrontEndManager::m_MasterPlayerDevice && achievement != 0)
			{
				AwardAchievement(name, order);
			}
			count |= m_sThreshHit;
		}
	}
	static_cast<StatSimple*>(stat)->m_params.m_value = high | count;
}

// OnMessage logs the trigger message (its id, the trigger's name and tag, the car's name) and calls two
// empty hooks (the shared empty body, file-local here).
void GameManager::OnMessage(SeMessageBase* message)
{
	SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\GameManager.cpp", 0xE8F);
	const SeNodeBase* const trigger = message->m_pTarget.Get();
	const char* tag = trigger->m_pTag;
	if (tag == 0)
	{
		tag = "NoTag";
	}
	const char* name = trigger->GetName();
	const char* const car = message->m_name.AsChar();
	SlDebugPrintf(SlDebugLevel_Info, "Race Manager got Message Id:%d from Trigger:%s Caused by Car:%s With Tag:%s", message->m_value, car, name, tag);
	// Then an empty function is called twice, the second time with the message:
	// empty calls are left out of the source (USER 2026-11-15)
}

void GameManager::QuitGame()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace)
		{
			continue;
		}
		const Racer* const racer = RaceHandler::m_ppCar[i];
		if (racer == 0 || racer->m_pUser == 0)
		{
			continue;
		}
		racer->m_pUser->DestroyTutIcon();
		racer->m_pUser->m_fruitMachineItem = 0;
		racer->m_pUser->m_fruitMachineIndex = 0;
		racer->m_pUser->m_fruitMachineChallenge = 0;
		racer->m_pUser->m_fruitMachineMode = ::User::kFruitMachineMode_None;
	}
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetClone(1);
	if (ToolSceneManager()->IsSceneCreated(Hash("GRADS")))
	{
		ToolSceneManager()->KillScene(Hash("GRADS"));
	}
	if (m_state == kState_Racing)
	{
		m_quitting = 1;
		m_state = kState_Quitting;
		if (RaceHandler::m_pWorld != 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->QuitFromRace();
		}
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_singleStep = 1;
		if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0)
		{
			EmSumoToolNode::FadeScreen(0, 0, 0, 0xFF, kQuitFadeTime, ::eFaderOptions_OverEverything);
		}
	}
}

void SumoPlatform_RenderDebugInformation()
{
	if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
	{
		return;
	}
	const SlInputDeviceVector& keyboards = *g_pKeyboardDevices;
	if (keyboards.size() > 0)
	{
		const SlKeyboard* const keyboard = static_cast<const SlKeyboard*>(keyboards[0]);
		if (keyboard != 0)
		{
			if (keyboard->GetKeyPressed(0, ::kSlKey_8) != 0)
			{
				g_SignInDebugDrawEnabled = g_SignInDebugDrawEnabled == 0;
			}
			if (keyboard->GetKeyPressed(0, ::kSlKey_9) != 0)
			{
				g_PresenceDebugDrawEnabled = g_PresenceDebugDrawEnabled == 0;
			}
		}
	}
	SumoUserManager& users = SumoPlatform::GetInstance()->m_userManager;
	if (g_SignInDebugDrawEnabled != 0)
	{
		const int count = users.m_count;
		const SlColourRGBA colour = SlColourStatic<SlColourRGBA>::MAGENTA;
		float y = 60.0f;
		for (int i = 0; i < count; ++i)
		{
			SumoUser* const user = users.GetUser(i);
			if (user == 0)
			{
				continue;
			}
			SlStringT<char> text("INVALID");
			if (user->IsOnline() != 0)
			{
				user->GetPlatformName(text);
			}
			else
			{
				user->GetOnlineName(text);
			}
			switch (user->GetStatus())
			{
			case SumoUser::kStatus_NotSignedIn:
				text += ": NOT_SIGNED_IN.";
				break;
			case SumoUser::kStatus_Local:
				text += ": LOCAL.";
				break;
			case SumoUser::kStatus_Online:
				text += ": ONLINE.";
				break;
			default:
				text += ": UNKNOWN.";
				break;
			}
			const SlSimdMath::SlVector4 position = SlSimdMath::SlVec(500.0f, y, 0.0f, 1.0f);
			SeDebugRenderManager::ms_pSE_RTTI_SINGLETON->Text2D(position, text.AsChar(), colour, 0x10, -1.0f, -1.0f);
			y += 20.0f;
		}
	}
	if (g_PresenceDebugDrawEnabled != 0)
	{
		const int count = users.m_count;
		const SlColourRGBA colour = SlColourStatic<SlColourRGBA>::MAGENTA;
		float y = 60.0f;
		for (int i = 0; i < count; ++i)
		{
			SumoUser* const user = users.GetUser(i);
			if (user == 0)
			{
				continue;
			}
			SlStringT<char> text("INVALID");
			if (user->IsOnline() != 0)
			{
				user->GetPlatformName(text);
				SlStringT<char> line(static_cast<const char*>(0), 0);
				line += " presence: ";
				line += user->m_presence.m_info.m_id;
				const SlSimdMath::SlVector4 position = SlSimdMath::SlVec(500.0f, y, 0.0f, 1.0f);
				SeDebugRenderManager::ms_pSE_RTTI_SINGLETON->Text2D(position, line.AsChar(), colour, 0x10, -1.0f, -1.0f);
			}
			else
			{
				user->GetOnlineName(text);
				text += " presence: NOT ONLINE - NO PRESENCE SET.";
				const SlSimdMath::SlVector4 position = SlSimdMath::SlVec(500.0f, y, 0.0f, 1.0f);
				SeDebugRenderManager::ms_pSE_RTTI_SINGLETON->Text2D(position, text.AsChar(), colour, 0x10, -1.0f, -1.0f);
			}
			y += 20.0f;
		}
	}
}

GameManager::GameManager() : m_pauseHandler()
{
	m_pUserManager = 0;
	m_soundWaitDelay = 0;
	m_soundWaitTimer = 0;
	m_soundWaitDuration = 0;
	SetUidName("GameManager", 1);
	m_iPriority = 0xFFFFFE;
	g_GameConfig.Reset();
	GameDatabase::CleanUp();
	m_hideNetwork = 0;
	m_startModelViewer = 0;
	m_unknown1DFC = 0;
	m_audioDebug = 0;
	m_online = 0;
	m_showTagLine = 0;
	m_hudHidden = 0;
	m_quitting = 1;
	m_round = -1;
	m_carListFiltered = 0;
	m_demoByFrontEndState = 0;
	m_debug = 0;
	m_transformsLocked = 0;
	m_unknown1E10 = 0;
	m_ssaoEnabled = 1;
	m_giEnabled = 1;
	m_noControllerScreen = 0;
	m_networkAltStart = 0;
	m_takeover = 0;
	m_noMusic = 0;
	m_state = kState_None;
	m_racingFlags = 0;
	m_unknown1E30 = 0;
	m_fewerCars = 0;
	m_dynamicLods = 1;
	m_noReactions = 0;
	m_battleArena = 0;
	m_unknown1E40 = 0;
	m_tutorialsOff = 0;
	m_rightStickSteering = 0;
	m_pTagLine = new CSizedStringGen(kTagLineBufferSize);
	m_configuredDemo = 0;
	m_e3Demo = 0;
	m_manualCameraMode = 0;
	m_numStickers = 0;
	m_numTutorials = 0;
	m_pStickerSheet = 0;
	m_numJustAwarded = 0;
	m_residentLoaded = 0;

	RandGame.Seed(GetTickCount());
	RandDraw.Seed(RandGame.genrand_u32());
	m_unknown1E78 = 0;
	m_voiceIconTimer = 0;
	m_tournamentRound = 0xFFFFFFFF;
	m_voiceIconState = 0;
}

GameManager::~GameManager()
{
	delete m_pTagLine;
}

// SoftReset (of SoftResetInterface, with this at the base): flags the reset, quits the
// game and, when the game state was 0x17, moves it to 0x11; true in that case.
int GameManager::SoftReset()
{
	m_bSoftResetToTitle = 1;
	const bool racing = m_state == kState_SoftReset;
	QuitGame();
	if (racing)
	{
		m_state = kState_Racing;
	}
	return racing;
}

// the destructor body: it only resets the vtable pointer (inlined in its deleting destructor 0x00675900)
SlInputEventHandler::~SlInputEventHandler()
{
}

void GameManager::OnDeleteObjects()
{
	GameDatabase::CleanUp();
	m_GlobalAudioData.UnloadResources();
	for (unsigned int i = 0; i < sizeof(kResidentResources) / sizeof(kResidentResources[0]); ++i)
	{
		g_pResourceManager->UnloadResource(SlStringT<char>(kResidentResources[i]));
	}
	SlAudio_Wwise::UnloadAllFilePackages();
}

SeOnGameResult GameManager::OnGameStop(unsigned int stopType)
{
	SeOnGameResult result = SeManagerBase::OnGameStop(stopType);
	if (m_state >= kState_Racing && m_state < kState_SoftReset)
	{
		QuitGame();
		result.m_flags |= SeOnGameResult::Wait;
	}
	m_racingFlags = 0;
	return result;
}

// ConfigParse reads "config\config.txt" (when present) for the demo switches: E3DEMO=1,
// GAMESCOM_DEMO=1 and CONFIGUREDDEMO=1.
// NOTAGLINE=1 is looked for but ignored: the tag line flag is always set.

void GameManager::ConfigParse()
{
	char path[0x32];
	sprintf_s(path, 0x32, "config\\config.txt");
	ResourceData* const resource = g_pResourceManager->GetResource(SlStringT<char>(path));
	const int exists = ResourceManager::FileExists(SlStringT<char>(path));
	const char* const text = exists != 0 ? static_cast<const char*>(resource->m_data) : 0;
	if (text != 0)
	{
		if (strstr(text, "E3DEMO=1") != 0)
		{
			m_e3Demo = 1;
		}
		if (strstr(text, "GAMESCOM_DEMO=1") != 0)
		{
			RaceApp_FrontEndManager::ms_pSE_RTTI_SINGLETON->m_playtestDemo = 1;
		}
		if (strstr(text, "CONFIGUREDDEMO=1") != 0)
		{
			RaceApp_FrontEndManager::ms_pSE_RTTI_SINGLETON->m_configuredDemo = 1;
			m_configuredDemo = 1;
		}
		strstr(text, "NOTAGLINE=1");
	}
	m_showTagLine = 1;
}

void GameManager::TournamentSetRound(unsigned int round)
{
	if (ToolSceneManager()->IsSceneCreated(Hash("GRADS")))
	{
		ToolSceneManager()->KillScene(Hash("GRADS"));
	}
	if (m_state != kState_Racing)
	{
		return;
	}
	if (!ToolSceneManager()->IsSceneCreated(Hash("FRUIT_MACHINE")))
	{
		g_pResourceManager->LoadResource(SlStringT<char>("ui\\frontend\\fruitmachine\\fruitmachine"),
			::eResourceType_SumoTool, true);
	}
	const TrackInfo* const track = GameDatabase::GetTrack(g_GameConfig.m_pEvent->m_tracks[round]);
	const char* loadingScreen = track->m_pLoadingScreen;
	if (strcmp(loadingScreen, "(unknown)") == 0)
	{
		loadingScreen = "Loading_Afterburner";
	}
	char resource[100];
	sprintf_s(resource, sizeof(resource), "ui\\frontend\\Loading_WorldTour\\%s", loadingScreen);
	g_pResourceManager->LoadResource(SlStringT<char>(resource), ::eResourceType_SumoTool, true);
	m_quitting = 0;
	m_round = round;
	GrandPrixTournament::SetRound(round);
	m_state = kState_ResidentLoaded;
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_singleStep = 1;
	EmSumoToolNode::FadeScreen(0, 0, 0, 0xFF, kQuitFadeTime, ::eFaderOptions_OverEverything);
}

void GameManager::TournamentProgressRound()
{
	TournamentSetRound(GrandPrixTournament::m_CurrentRound);
	m_round = -1;
}

static void ControllerRemovedClosed(void*, int)
{
}

void GameManager::OnEvent(const SlInputDevice& device, SlInputEvent::SlEventType event, const SlStringT<char>&)
{
	if (const_cast<SlInputDevice&>(device).GetType() == SlInputDeviceType_Keyboard)
	{
		return;
	}
	if (m_bPastTitleScreen == 0 && m_bPassingTitleScreen == 0)
	{
		return;
	}
	int pad = 0;
	unsigned int count = 0;
	if (g_pInputDevices != 0)
	{
		count = g_pInputDevices->size();
	}
	for (unsigned int i = 0; i < count; ++i)
	{
		const unsigned int size = g_pInputDevices->size();
		if (size != 0 && i < size)
		{
			SlInputDevice* const candidate = (*g_pInputDevices)[i];
			if (candidate != 0)
			{
				if (candidate->m_deviceIndex == device.m_deviceIndex)
				{
					pad = static_cast<int>(i);
					break;
				}
				if (strcmp(candidate->GetClassName(), "SlGamepadVirtual_Platform") == 0 &&
					static_cast<SlGamepadVirtual_Platform*>(candidate)->UsesDevice(const_cast<SlInputDevice*>(&device)))
				{
					pad = static_cast<int>(i);
					break;
				}
			}
		}
	}
	if (event != SlInputEvent::SlEventType_Disconnected || pad < 0)
	{
		return;
	}
	const int racing = RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing || RaceHandler::m_eRaceSituation == ::eRaceSituation_Countdown;
	if (SumoPlatform::GetInstance()->m_userManager.GetMasterUser() == 0)
	{
		return;
	}
	const unsigned int master = SumoPlatform::GetInstance()->m_userManager.GetMasterUser()->m_pImpl->m_pad;
	const int isMaster = static_cast<unsigned int>(pad) == master;
	if (isMaster == 0 && PartyManager::IsMemberEnabled(static_cast<unsigned int>(pad)) == 0)
	{
		return;
	}
	int paused = 0;
	if (racing != 0)
	{
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace)
			{
				const Racer* const racer = RaceHandler::m_ppCar[i];
				if (racer != 0 && racer->m_control == pad)
				{
					if (m_pauseHandler.IsPaused() == 0)
					{
						paused = 1;
						ms_pSE_RTTI_SINGLETON->m_pauseHandler.StartPausePlatformCallback(i, SlInput::ms_uCurrentFocusChannel, 1, 1);
					}
					break;
				}
			}
		}
	}
	PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kCONTROLLER_REMOVED"), paused != 0 ? &ControllerRemovedClosed : 0, 0, pad, 0, 0, -1, 0);
}

// A level is valid when it has a name, an entity if one is asked for, and either nav data on disc or
// a locator tagged TestLoc1 in the scene. Whatever is wrong is printed.

int GameManager::ValidateGame(SePtr<SeInstanceEntityNode > entity, SlStringT<char>* level, unsigned int entityRequired)
{
	SlStringT<char> errors("");
	int valid = 1;
	if (entityRequired != 0 && entity.Get() == 0)
	{
		valid = 0;
		errors += "No Track Entity Node";
	}
	if (level == 0 || level->GetLength() == 0)
	{
		valid = 0;
		errors += "Invalid Track Name, or name not found";
	}
	else
	{
		const SlStringT<char> name(*level);
		SlStringT<char> path;
		path += "levels\\";
		path += name;
		path += "\\";
		path += name;
		path += ".";
		path += NavUtils::GetPlatformNavExtension();
		if (!ResourceManager::FileExists(path))
		{
			Se_TPointerArray<SeManagedNode > found;
			if (SeLocatorManager::ms_pSE_RTTI_SINGLETON->FindInstancesByTag("TestLoc1", found) == 0)
			{
				valid = 0;
				errors += "Track requires either NavData or an SeLocatorNode called TestLoc1 as a child of the Area node.";
			}
		}
	}
	if (valid != 0)
	{
		SlDebugPrintf(SlDebugLevel_Info, "Track Validated...");
	}
	else
	{
		SlDebugPrintf(SlDebugLevel_Error, errors.AsChar());
	}
	return valid;
}

SumoPresenceData PresenceCallBackFunc(SumoUser* user)
{
	SumoPresenceData presence;
	SlStringT<char> text(static_cast<const char*>(0));
	if (RaceHandler::GetRacerOfControlType(static_cast<EControlTypes>(user->m_pImpl->m_pad)) != 0)
	{
		switch (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode)
		{
		case eFrontEndMode_SingleRace:
			text = ToolSceneManager()->GetTextString(Hash("POP_UP_SAVINIG_ICON"), Hash("PRESENCE_RACE"));
			break;
		case eFrontEndMode_WorldTour:
			text = ToolSceneManager()->GetTextString(Hash("POP_UP_SAVINIG_ICON"), Hash("PRESENCE_WORLDTOUR"));
			break;
		case eFrontEndMode_GrandPrix:
			text = ToolSceneManager()->GetTextString(Hash("POP_UP_SAVINIG_ICON"), Hash("PRESENCE_GRANDPRIX"));
			break;
		case eFrontEndMode_TimeAttack:
			text = ToolSceneManager()->GetTextString(Hash("POP_UP_SAVINIG_ICON"), Hash("PRESENCE_TIMEATTACK"));
			break;
		case eFrontEndMode_Online:
			text = ToolSceneManager()->GetTextString(Hash("POP_UP_SAVINIG_ICON"), Hash("PRESENCE_ONLINE"));
			if (RaceHandler::m_eRaceType == ::eRaceType_Arena)
			{
				text = ToolSceneManager()->GetTextString(Hash("POP_UP_SAVINIG_ICON"), Hash("PRESENCE_ONLINE_ARENA"));
			}
			if (RaceHandler::m_eRaceType == ::eRaceType_Race)
			{
				text = ToolSceneManager()->GetTextString(Hash("POP_UP_SAVINIG_ICON"), Hash("PRESENCE_ONLINE_RACE"));
			}
			break;
		case eFrontEndMode_PartyPlay:
			text = ToolSceneManager()->GetTextString(Hash("POP_UP_SAVINIG_ICON"), Hash("PRESENCE_CUSTOMGAME"));
			break;
		}
	}
	else if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->IsInFrontEnd() != 0)
	{
		text = ToolSceneManager()->GetTextString(Hash("POP_UP_SAVINIG_ICON"), Hash("PRESENCE_FRONTEND"));
	}
	if (text == static_cast<const char*>(0))
	{
		text = ToolSceneManager()->GetTextString(Hash("POP_UP_SAVINIG_ICON"), Hash("PRESENCE_IDLE"));
	}
	if (text == static_cast<const char*>(0))
	{
		text = "IDLE";
	}
	presence.m_unknown20 = 0;
	presence.m_unknown24 = 0;
	presence.m_id = text;
	presence.m_text28 = text;
	presence.m_text48 = text;
	presence.m_unknown68 = 0;
	presence.m_unknown6C = 1;
	SlStringT<wchar_t> wide;
	SlStringtoSlString16(text, wide);
	presence.m_wideText70 = wide;
	presence.m_unknown90 = 0;
	presence.m_unknown94 = 0;
	presence.m_unknown98 = 0;
	return presence;
}

void GameManager::OnPostManagersInitialised()
{
	SumoPlatform* const platform = SumoPlatform::GetInstance();
	SumoPlatformInitData init = {
	{
		{
			{ { 'N', 'P', 'W', 'R', '0', '3', '4', '6', '4', 0 }, 0, 0 },
			{
				0xB9, 0xDD, 0xE1, 0x3B, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x70, 0xEA, 0x03, 0x53,
				0xEC, 0x4B, 0x2B, 0x83, 0xC0, 0x0A, 0x66, 0x5C, 0x1D, 0xFB, 0x2A, 0x3C, 0x49, 0xE6, 0x98, 0xC6,
				0xB4, 0x06, 0xCE, 0x36, 0x4F, 0x27, 0x91, 0xA4, 0xE8, 0x6D, 0x9F, 0x77, 0xCA, 0x9E, 0xFD, 0x55,
				0x44, 0xFF, 0xF0, 0xED, 0xB1, 0x06, 0x69, 0xA2, 0xE2, 0x10, 0x9B, 0x0A, 0x75, 0x6B, 0x0B, 0x5B,
				0xF3, 0xED, 0xFD, 0xD8, 0x49, 0x2F, 0x00, 0x10, 0x7A, 0xEA, 0xCA, 0x9A, 0x15, 0x00, 0x43, 0x59,
				0x10, 0xF8, 0xA0, 0x40, 0x06, 0xC6, 0x37, 0x1E, 0x0C, 0x0B, 0xC1, 0x81, 0xED, 0xD4, 0x95, 0x1C,
				0xCB, 0x93, 0x5E, 0xDB, 0x9C, 0x6A, 0xCC, 0x23, 0x40, 0x3F, 0x10, 0x54, 0xA8, 0x00, 0x61, 0x6C,
				0x79, 0x8D, 0xCB, 0x98, 0x53, 0x21, 0x4D, 0xCD, 0xEB, 0xBD, 0x55, 0x05, 0xFF, 0x73, 0x18, 0x42,
				0xAC, 0xBD, 0x00, 0x61, 0x10, 0xD1, 0x2F, 0x3D, 0x35, 0x28, 0x59, 0xBC, 0x8D, 0x93, 0x49, 0xD7,
				0x51, 0x49, 0x99, 0x54, 0xF8, 0xAC, 0xE1, 0x68, 0xBC, 0x13, 0x4E, 0x01, 0x57, 0x55, 0x22, 0xB2
			},
			{
				0x11, 0x3E, 0xEA, 0x22, 0xCB, 0xF9, 0xA0, 0xCD, 0xCD, 0x40, 0x51, 0xFE, 0x79, 0xF9, 0x8E, 0x68,
				0x4E, 0x48, 0xD8, 0x06, 0x39, 0x98, 0x22, 0x99, 0xA2, 0x49, 0x53, 0xFA, 0x09, 0x7D, 0x75, 0x2E,
				0x56, 0xBC, 0x17, 0x1E, 0x4F, 0x98, 0x4D, 0xE6, 0x91, 0x6F, 0x31, 0x64, 0xFD, 0xC7, 0xBC, 0xD0,
				0x35, 0x57, 0x58, 0x1E, 0xCA, 0x40, 0xB6, 0xA9, 0x6C, 0x0F, 0xFC, 0x4C, 0xC9, 0x8C, 0xA5, 0xFE,
				0x82, 0xC8, 0x9D, 0xB3, 0x70, 0x98, 0x44, 0x22, 0xBD, 0x99, 0x2E, 0x88, 0x34, 0x63, 0x48, 0x72,
				0xB5, 0xE3, 0x3E, 0xDC, 0x06, 0x54, 0x8E, 0xBC, 0xF0, 0xA6, 0x19, 0x0E, 0xD8, 0x61, 0x0A, 0xE6,
				0xF0, 0xC8, 0xE6, 0x68, 0x48, 0xBD, 0x63, 0xAA, 0xB1, 0x2F, 0x79, 0xDE, 0xC7, 0x99, 0x99, 0x88,
				0x6D, 0x80, 0x0B, 0xE5, 0x73, 0xC4, 0xA0, 0x53, 0x31, 0xFC, 0x99, 0x42, 0x5E, 0x0D, 0xC3, 0xC4
			}
		},
		{
			{ { 'N', 'P', 'W', 'R', '0', '3', '3', '4', '0', 0 }, 0, 0 },
			{
				0xB9, 0xDD, 0xE1, 0x3B, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x55, 0xE4, 0x95, 0xDD,
				0x84, 0xE5, 0x27, 0xDA, 0xB9, 0xEE, 0x4A, 0x3B, 0xC3, 0x01, 0xCE, 0x53, 0x06, 0xED, 0x13, 0x3C,
				0x41, 0x0D, 0x47, 0x77, 0x38, 0xE5, 0x1F, 0xE6, 0xD7, 0x9F, 0x3D, 0xA6, 0x09, 0xB5, 0x52, 0xBA,
				0x23, 0x2D, 0x20, 0xC9, 0xE2, 0xD2, 0x0D, 0x5F, 0x9C, 0xFF, 0x8B, 0x91, 0x6B, 0x1E, 0xCB, 0x90,
				0xA0, 0x46, 0xFA, 0x0F, 0x70, 0x04, 0x21, 0xBD, 0xE6, 0x75, 0x16, 0xD4, 0xD1, 0xAB, 0xA4, 0xDE,
				0x80, 0x4D, 0x39, 0x5A, 0x09, 0xDF, 0x1C, 0x90, 0x3B, 0x85, 0xE8, 0x4B, 0x46, 0x21, 0xE2, 0xE2,
				0x58, 0x67, 0x6E, 0x43, 0x3B, 0x58, 0x2C, 0xCF, 0x2B, 0xF6, 0xD1, 0x7B, 0x74, 0xC5, 0x06, 0xDF,
				0xD8, 0x56, 0xC0, 0x43, 0xDB, 0x15, 0xBA, 0x00, 0xDA, 0xF9, 0xC7, 0xA7, 0x02, 0xC8, 0x7F, 0xAC,
				0x92, 0xF6, 0x02, 0x07, 0xF4, 0x0E, 0x54, 0xA7, 0x11, 0xB5, 0x58, 0x1A, 0xF0, 0x8A, 0x4E, 0xFF,
				0xFF, 0xEB, 0xB2, 0xA5, 0xF2, 0xF7, 0x19, 0x2F, 0xCE, 0x46, 0xD1, 0x2E, 0x65, 0x03, 0xD5, 0xA1
			},
			{
				0x2E, 0x80, 0x45, 0xC7, 0xAC, 0xA4, 0xA5, 0x89, 0x11, 0xD8, 0x5F, 0xD2, 0xBE, 0xBD, 0x7F, 0xE7,
				0x0E, 0xE4, 0x84, 0x53, 0xBF, 0x8E, 0x38, 0x6B, 0x41, 0x15, 0x44, 0xD0, 0xA4, 0x1C, 0x03, 0xAD,
				0x42, 0xED, 0x29, 0xB2, 0xC7, 0x82, 0x0A, 0x3E, 0x47, 0x23, 0x2D, 0xB0, 0x76, 0xEB, 0xCB, 0xD6,
				0x41, 0x79, 0x49, 0x26, 0xEC, 0xF1, 0x85, 0x6F, 0x76, 0xC6, 0xDD, 0xC8, 0xF5, 0xC1, 0x59, 0x79,
				0x63, 0xE9, 0xFE, 0x36, 0x60, 0xBE, 0x67, 0xBA, 0xA6, 0x25, 0x35, 0xCB, 0x3D, 0x96, 0xE4, 0x58,
				0x13, 0xCE, 0x07, 0x85, 0xB2, 0xEB, 0x60, 0xF2, 0xA2, 0xEF, 0xB1, 0xD4, 0xE1, 0x6B, 0xC5, 0x24,
				0x6A, 0x07, 0xAD, 0x11, 0x7A, 0x7F, 0xB9, 0xB3, 0xCF, 0x75, 0xB1, 0x97, 0xD8, 0xA0, 0xEA, 0x6A,
				0xAD, 0x49, 0xE5, 0x53, 0x3A, 0xD5, 0x33, 0x63, 0xB8, 0x95, 0x5A, 0x19, 0x90, 0x00, 0x98, 0xF1
			}
		}
	} };
	init.m_unknown25C = 0x10111F00;
	memcpy(init.m_wideText260, L"b26a3421", sizeof(L"b26a3421"));
	if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
	{
		init.m_friendsEnabled = 0;
		init.m_achievementsEnabled = 0;
		init.m_userInfoEnabled = 0;
	}
	else
	{
		init.m_friendsEnabled = 1;
		init.m_achievementsEnabled = 1;
		init.m_userInfoEnabled = 1;
	}
	g_ASNProfile = new ::cASNProfile();
	init.m_freeSpaceRequiredKB = SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->GetFreeSpaceRequiredKB();
	platform->Init(init);
	platform->m_userManager.AddUserCallbackFunc(OnSumoUserEvent);
	platform->m_userManager.SetPresenceCallbackFunc(PresenceCallBackFunc);
	platform->AddEventListener(GameManager_OnPlatformEvent, 0);
	RaceNetworkManager::ms_pSE_RTTI_SINGLETON->Init();
	SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->m_enabled = 1;

	SlStringT<char> path(ResourceManager::m_szDataDirectory);
	path += "Sound\\";
	SlAudio_Wwise::SetBasePath(path);
	const char* language;
	switch (SumoPlatform::GetInstance()->m_language)
	{
	case SumoPlatformLanguage_French:
		path += "French(France)\\";
		language = "French(France)";
		break;
	case SumoPlatformLanguage_German:
		path += "German\\";
		language = "German";
		break;
	case SumoPlatformLanguage_Italian:
		path += "Italian\\";
		language = "Italian";
		break;
	case SumoPlatformLanguage_Spanish:
		path += "Spanish(Spain)\\";
		language = "Spanish(Spain)";
		break;
	default:
		path += "English(US)\\";
		language = "English(US)";
		break;
	}
	SlAudio_Wwise::SetStreamManagerLanguageDirectory(language);
	SlAudio_Wwise::SetLanuageDirectory(path);
	m_state = kState_LoadGameData;
	RaceHandler::ExposeVariables();
}

// Started from the tools with no game set up (m_racingFlags clear), the game sets one up itself:
// the track is the open workspace's name (its leaf, extension chopped; "SSH_Hard" without one),
// the level the area found by its UID, else the entity, else one tagged "Track" or "Arena", else
// "EmArea_Uid_Track_0", else the first area, else an entity tagged so in the track editor. The
// first enabled pad of four drives "amy" in "FreeDriveNoAI". Without a pad, a valid level or the
// game mode the start stops (flag 1); without a level the race starts as it is.

SeOnGameResult GameManager::OnGameStart(unsigned int type)
{
	static const char* k_AREA_UID = "genericlevel.SE_AREA_Terrain.Model[12. 4.2.3340.25. 3.2011.0.000145]";  // 0x00B63D04
	static const char* k_AREA_TAG = "Track";                               // 0x00B63D00
	static const char* k_AREA_TAG_ARENA = "Arena";                         // 0x00B63CFC
	static const char* k_AREA_UID_0 = "EmArea_Uid_Track_0";                // 0x00B63CF8
	if (m_racingFlags == 0)
	{
		SeManagerBase* const workspaces = SeWorkspaceManager::ms_pSE_RTTI_SINGLETON;
		SlStringT<char> workspace("");
		SlStringT<char> commandLineTrack("");
		if (workspaces != 0)
		{
			workspaces->m_definitionLock.Lock();
			++workspaces->m_definitionWalks;
			if (workspaces->m_pDefinitions->size() != 0)
			{
				workspace = workspaces->m_pDefinitions->begin()->second->GetShortName();
				workspace.SetChopExtension();
			}
			--workspaces->m_definitionWalks;
			workspaces->m_definitionLock.Unlock();
		}
		SlStringT<char> car("amy");
		SlStringT<char> track;
		if (!(workspace == ""))
		{
			track = workspace;
		}
		else if (!(commandLineTrack == ""))
		{
			track = commandLineTrack;
		}
		else
		{
			track = "SSH_Hard";
		}

		SePtr<SeInstanceEntityNode > level(static_cast<SeInstanceEntityNode*>(
			SeAreaManager::ms_pSE_RTTI_SINGLETON->FindInstance(k_AREA_UID).Get()));
		if (level == 0)
		{
			level = static_cast<SeInstanceEntityNode*>(
				SeEntityManager::ms_pSE_RTTI_SINGLETON->FindInstance(k_AREA_UID).Get());
			if (level == 0)
			{
				{
					Se_TPointerArray<SeManagedNode > found;
					if (SeAreaManager::ms_pSE_RTTI_SINGLETON->FindInstancesByTag(k_AREA_TAG, found) != 0 ||
						SeAreaManager::ms_pSE_RTTI_SINGLETON->FindInstancesByTag(k_AREA_TAG_ARENA, found) != 0)
					{
						level = static_cast<SeInstanceEntityNode*>(found[0]);
					}
				}
				if (level == 0)
				{
					level = static_cast<SeInstanceEntityNode*>(
						SeAreaManager::ms_pSE_RTTI_SINGLETON->FindInstance(k_AREA_UID_0).Get());
					if (level == 0)
					{
						SeManagerBase* const areas = SeAreaManager::ms_pSE_RTTI_SINGLETON;
						areas->m_instanceLock.Lock();
						++areas->m_instanceWalks;
						if (SeAreaManager::ms_pSE_RTTI_SINGLETON->m_pInstances->size() != 0)
						{
							level = static_cast<SeInstanceEntityNode*>(
								SeAreaManager::ms_pSE_RTTI_SINGLETON->m_pInstances->begin()->second);
						}
						else
						{
							SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\GameManager.cpp", 0x6E9);
							SlDebugPrintf(SlDebugLevel_Error, "There are no areas in the area manager, whoops");
						}
						--SeAreaManager::ms_pSE_RTTI_SINGLETON->m_instanceWalks;
						SeAreaManager::ms_pSE_RTTI_SINGLETON->m_instanceLock.Unlock();
					}
				}
			}
			SeManagerBase* const editor = SeApp::ms_pSingleton->FindManager("TrackEditorManager");
			if (editor != 0)
			{
				Se_TPointerArray<SeManagedNode > found;
				if ((editor->FindInstancesByTag(k_AREA_TAG, found) != 0 ||
					editor->FindInstancesByTag(k_AREA_TAG_ARENA, found) != 0) &&
					found[0]->DerivesFrom(SeInstanceEntityNode::m_SE_RTTI) != 0)
				{
					level = static_cast<SeInstanceEntityNode*>(found[0]);
				}
			}
		}

		const unsigned int count = static_cast<unsigned int>(g_pInputDevices->size());
		int pad = 0;
		for (;;)
		{
			SlInputDevice* const device = count != 0 && static_cast<unsigned int>(pad) < count ? (*g_pInputDevices)[pad] : 0;
			if (device == 0 || device->m_enabled != 0 || pad + 1 >= 4)
			{
				break;
			}
			++pad;
		}
		if (count == 0 || static_cast<unsigned int>(pad) >= count || (*g_pInputDevices)[pad] == 0)
		{
			SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\GameManager.cpp", 0x708);
			SlDebugPrintf(SlDebugLevel_Error, "No gamepad found. Attach a gamepad and restart.");
			SeOnGameResult stopped;
			stopped.m_flags = 1;
			return stopped;
		}
		if (!ValidateGame(level, &track, 1))
		{
			SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\GameManager.cpp", 0x710);
			SlDebugPrintf(SlDebugLevel_Error, "Game was stopped. Game is not valid!");
			SeOnGameResult stopped;
			stopped.m_flags = 1;
			return stopped;
		}
		if (level != 0)
		{
			SlStringT<char> mode("FreeDriveNoAI");
			g_GameConfig.Reset();
			if (g_GameConfig.SetEventInfo(mode) == 0)
			{
				SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\GameManager.cpp", 0x71C);
				SlDebugPrintf(SlDebugLevel_Error, "Game was stopped. GameMode data %s not loaded!", mode.AsChar());
				SeOnGameResult stopped;
				stopped.m_flags = 1;
				return stopped;
			}
			g_GameConfig.AddCar(car, static_cast<EControlTypes>(pad), 0);
			g_GameConfig.AddTrack(track, false);
			m_debug = 1;
			RaceApp_FrontEndManager::ms_pSE_RTTI_SINGLETON->OnTrigger();
		}
		m_racingFlags = 1;
	}
	return SeManagerBase::OnGameStart(type);
}

// A race starts (OnTrigger) or the next round does: the manager's update flags, then the options the race renders by.
void GameManager::OnTrigger()
{
	if (ms_pSE_RTTI_SINGLETON->m_battleArena != 0)
	{
		const SlStringT<char> event("BattleArena");
		g_GameConfig.SetEventInfo(event);
	}
	if (g_GameConfig.m_secondaryScreenUser >= 0)
	{
		SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_returnToFrontEnd = 0;
	}
	GrandPrixTournament::Init(&g_GameConfig);
	if (RaceHandler::StartGame(&g_GameConfig) == 0)
	{
		return;
	}
	SoftResetManager::ms_pSE_RTTI_SINGLETON->AddListener(this);
	ModifyNodeBaseFlags(SeNodeBaseFlag_EnableUpdate, 0);
	ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
	if (m_hideNetwork != 0)
	{
		ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRenderDebug, 0);
	}
	else
	{
		ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRenderDebug);
	}
	SeToneMappingRefInstanceNode::SetSSAOEnable(m_ssaoEnabled);
	if (SeWindowManager::GetDefaultWindow().Get() != 0 && SeWindowManager::GetDefaultWindow().Get()->GetDeferredGiTask() != SlSceneRef<SlSceneDeferredGIShadingTask>())
	{
		SeWindowManager::GetDefaultWindow().Get()->GetDeferredGiTask().Get()->m_enabled = m_giEnabled;
	}
	if (g_GameConfig.m_numLocal < 2 && g_GameConfig.m_splitScreenRender == 0)
	{
		SlRenderer::QueueFunctionTask(&SeThreadResumeRenderTask, 0, 0);
	}
	else
	{
		SlRenderer::QueueFunctionTask(&FrontEndRenderTask, 0, 0);
	}
}

void GameManager::TriggerNextRound()
{
	if (RaceHandler::StartGame(&g_GameConfig) == 0)
	{
		return;
	}
	EmSumoToolNode::ResetFade();
	ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, 0);
	if (m_hideNetwork != 0)
	{
		ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRenderDebug, 0);
	}
	else
	{
		ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRenderDebug);
	}
	SeToneMappingRefInstanceNode::SetSSAOEnable(m_ssaoEnabled);
	if (SeWindowManager::GetDefaultWindow().Get() != 0 && SeWindowManager::GetDefaultWindow().Get()->GetDeferredGiTask() != SlSceneRef<SlSceneDeferredGIShadingTask>())
	{
		SeWindowManager::GetDefaultWindow().Get()->GetDeferredGiTask().Get()->m_enabled = m_giEnabled;
	}
}

// Every frame: a quitting host of a network game with more than one peer hands the game on; the
// debug switches (network reset, the two sign in UIs, every achievement of the master user); the
// voice icon (on while the master pad talks, off half a second after it stops); then the boot and
// loading steps, one per state, and below the quitting states the pause handler, the users, and
// while the manager is active and the game not paused (or networked) the messages and the race.
void GameManager::OnUpdate()
{
	if (g_bExitGameRequestReceived != 0 && Network_IsNetworkGame() && Network_AmIHost() &&
		Network_GetNumPlayingPeers() > 1)
	{
		Network_FindNewHost();
	}
	if (g_GameManager_debugResetNetwork != 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pNetwork->Reset(true);
		g_GameManager_debugResetNetwork = 0;
	}
	if (g_GameManager_debugShowSignIn != 0)
	{
		SumoPlatform::GetInstance()->ShowSignInUI(4, 0);
		g_GameManager_debugShowSignIn = 0;
	}
	if (g_GameManager_debugShowOnlineSignIn != 0)
	{
		SumoPlatform::GetInstance()->ShowSignInUI(1, 8);
		g_GameManager_debugShowOnlineSignIn = 0;
	}
	if (g_GameManager_debugIssueAchievements != 0)
	{
		AchievementSystem* const achievements = &SumoPlatform::GetInstance()->m_achievements;
		SumoUser* const master = SumoPlatform::GetInstance()->m_userManager.GetMasterUser();
		const unsigned int count = master->m_achievementCount;
		SumoAchievement** const list = master->m_ppAchievements;
		for (unsigned int i = 0; i < count; ++i)
		{
			achievements->Issue(master, list[i]);
		}
		g_GameManager_debugIssueAchievements = 0;
	}

	SceneManager* const scenes = ToolSceneManager();
	if (scenes != 0 && scenes->IsSceneCreated(Hash("VOICE")))
	{
		if (SumoNet::g_NetManager.GetVoiceManager()->m_steamVoice.IsTalking(cFrontEndManager::m_MasterPlayerDevice))
		{
			if (m_voiceIconState == 0)
			{
				scenes->PlayObjectAnimByHash(Hash("VOICE\\TALKING"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
				m_voiceIconState = 1;
			}
			m_voiceIconTimer = 0.0f;
		}
		else if (scenes->IsObjectAnimFinished(Hash("VOICE\\TALKING")))
		{
			m_voiceIconTimer = m_voiceIconTimer + SeClockManager::ms_pSE_RTTI_SINGLETON->m_time;
			if (m_voiceIconState == 1 && m_voiceIconTimer > kVoiceIconOffDelay)
			{
				scenes->PlayObjectAnimByHash(Hash("VOICE\\TALKING"), Hash("ON"), Hash("OFF"), PLAYBACK_LINEAR, true);
				m_voiceIconTimer = 0.0f;
				m_voiceIconState = 0;
			}
		}
	}
	SumoPlatform_RenderDebugInformation();

	switch (m_state)
	{
	case kState_LoadGameData:
		if (SlFile_IsReady())
		{
			if (g_pResourceManager->LoadMemoryResidentPackFile("gamedata", SlStringT<char>("data/gamedata"), SlStringT<char>("data")) != 0)
			{
				m_state = kState_GameDataLoading;
				break;
			}
			GameDatabase::m_CurrentState = GameDatabase::kLoadState_Start;
			m_state = kState_DatabaseLoading;
		}
		break;
	case kState_GameDataLoading:
		if (SlFile_IsReady() && g_pResourceManager->IsLoadedMemoryResidentPackFile("gamedata") != 0 &&
			g_pResourceManager->RegisterMemoryResidentPackFile("gamedata") != 0)
		{
			GameDatabase::m_CurrentState = GameDatabase::kLoadState_Start;
			m_state = kState_DatabaseLoading;
		}
		break;
	case kState_DatabaseLoading:
		if (GameDatabase::UpdateLoading())
		{
			g_GameManager_gameDatabaseLoaded = 1;
			g_pResourceManager->UnloadMemoryResidentPackFile("gamedata");
			if (ResourceManager::FileExists(SlStringT<char>(g_GameManager_configFile)))
			{
				g_pResourceManager->LoadResource(SlStringT<char>(g_GameManager_configFile), ::eResourceType_Text, false);
			}
			m_state = kState_ConfigLoading;
		}
		break;
	case kState_ConfigLoading:
	{
		const bool ready = !ResourceManager::FileExists(SlStringT<char>(g_GameManager_configFile)) ||
			g_pResourceManager->GetResource(SlStringT<char>(g_GameManager_configFile)) != 0;
		if (ready)
		{
			ConfigParse();
			// a pack file system over each pack rooted at "data", made when its TOC is there
			SlFileDevice device = SlFileDevice_Disk;
			if (SlFile::DoesFileExist(SlStringT<char>("data/gameassets.toc"), device))
			{
				g_GameManager_OnUpdate_packFile[0] =
					new SlFileSystemPackFile(SlStringT<char>("data/gameassets"), SlStringT<char>("data"), false);
				SlFile_AddFileSystem(1, g_GameManager_OnUpdate_packFile[0]);
			}
			if (SlFile::DoesFileExist(SlStringT<char>("data/frontend.toc"), device))
			{
				g_GameManager_OnUpdate_packFile[1] =
					new SlFileSystemPackFile(SlStringT<char>("data/frontend"), SlStringT<char>("data"), false);
				SlFile_AddFileSystem(1, g_GameManager_OnUpdate_packFile[1]);
			}
			if (SlFile::DoesFileExist(SlStringT<char>("data/gamedata.toc"), device))
			{
				g_GameManager_OnUpdate_packFile[2] =
					new SlFileSystemPackFile(SlStringT<char>("data/gamedata"), SlStringT<char>("data"), false);
				SlFile_AddFileSystem(1, g_GameManager_OnUpdate_packFile[2]);
			}
			m_state = kState_PackFilesAdded;
		}
		break;
	}
	case kState_PackFilesAdded:
		if (SlFile_IsReady())
		{
			SlFile_SetFileSystemEnabledByName(1, "Default", true);
			SlFile_SetFileSystemEnabledByName(1, "data/gameassets", true);
			SlFile_SetFileSystemEnabledByName(1, "data/frontend", true);
			SlFile_SetFileSystemEnabledByName(1, "data/gamedata", true);
			m_state = kState_SoundPackages;
		}
		break;
	case kState_SoundPackages:
	{
		switch (SumoPlatform::GetInstance()->m_language)
		{
		case SumoPlatformLanguage_French:
			SlAudio_Wwise::LoadFilePackage(g_GameManager_soundPackages[kPackage_French], g_GameManager_soundPackageIds[kPackage_French], -1);
			break;
		case SumoPlatformLanguage_German:
			SlAudio_Wwise::LoadFilePackage(g_GameManager_soundPackages[kPackage_German], g_GameManager_soundPackageIds[kPackage_German], -1);
			break;
		case SumoPlatformLanguage_Italian:
			SlAudio_Wwise::LoadFilePackage(g_GameManager_soundPackages[kPackage_Italian], g_GameManager_soundPackageIds[kPackage_Italian], -1);
			break;
		case SumoPlatformLanguage_Spanish:
			SlAudio_Wwise::LoadFilePackage(g_GameManager_soundPackages[kPackage_Spanish], g_GameManager_soundPackageIds[kPackage_Spanish], -1);
			break;
		default:
			SlAudio_Wwise::LoadFilePackage(g_GameManager_soundPackages[kPackage_English], g_GameManager_soundPackageIds[kPackage_English], -1);
			break;
		}
		SlAudio_Wwise::LoadFilePackage(g_GameManager_soundPackages[kPackage_StreamsMulti], g_GameManager_soundPackageIds[kPackage_StreamsMulti], -1);
		SlAudio_Wwise::LoadFilePackage(g_GameManager_soundPackages[kPackage_SoundBanks], g_GameManager_soundPackageIds[kPackage_SoundBanks], -1);
		m_soundWaitDuration = kSoundWait;
		m_soundWaitDelay = kSoundWait;
		m_soundWaitTimer = 0.0f;
		m_state = kState_SoundWait;
		break;
	}
	case kState_SoundWait:
		m_soundWaitTimer = m_soundWaitTimer + SeClockManager::ms_pSE_RTTI_SINGLETON->m_time;
		if (m_soundWaitDuration <= m_soundWaitTimer)
		{
			// the tools load the resident data at once, the game after the title screen
			m_state = kState_PreLoaded + (SeApp::ms_pSingleton->m_settings.m_toolMode != 0);
		}
		break;
	case kState_LoadResident:
		g_ResourceList_Static.ClearResourceList();
		PopUpManager::ms_pSE_RTTI_SINGLETON->LoadPopupResources(&g_ResourceList_Static);
		g_ResourceList_Static.AddResource(SlStringT<char>("ui\\frontend\\SmallLoading\\SmallLoading"), ::eResourceType_SumoTool, false);
		g_ResourceList_Static.AddResource(SlStringT<char>("ui\\frontend\\StickersText\\StickersText"), ::eResourceType_SumoTool, false);
		g_ResourceList_Static.AddResource(SlStringT<char>("ui\\frontend\\Pop_Ups\\Pop_Ups"), ::eResourceType_SumoTool, false);
		g_ResourceList_Static.AddResource(SlStringT<char>("ui\\frontend\\CommonProjects\\CommonProjects"), ::eResourceType_SumoTool, false);
		g_ResourceList_Static.AddResource(SlStringT<char>("ui\\frontend\\goaltext\\goaltext"), ::eResourceType_SumoTool, false);
		g_ResourceList_Static.AddResource(SlStringT<char>("ui\\frontend\\worldtoureventstext\\worldtoureventstext"), ::eResourceType_SumoTool, false);
		g_ResourceList_Static.AddResource(SlStringT<char>("ui\\frontend\\network\\network"), ::eResourceType_SumoTool, false);
		g_ResourceList_Static.Sort();
		g_ResourceList_Static.StartLoadResources();
		m_state = kState_ResidentLoading;
		break;
	case kState_ResidentLoading:
		if (PopUpManager::ms_pSE_RTTI_SINGLETON->CreatePopupScenes() == 0 && g_ResourceList_Static.IsLoaded())
		{
			m_residentLoaded = 1;
			ToolSceneManager()->CreateScene(Hash("SMALLLOADING"), true, 0);
			ToolSceneManager()->CreateScene(Hash("LOADING_ANIM_SCENE"), true, 0);
			ToolSceneManager()->HideScene(Hash("SMALLLOADING"));
			ToolSceneManager()->HideScene(Hash("LOADING_ANIM_SCENE"));
			if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0 && m_showTagLine == 0)
			{
				if (!ToolSceneManager()->IsSceneCreated(Hash("TAGLINE")))
				{
					ToolSceneManager()->CreateScene(Hash("TAGLINE"), true, 0);
				}
				sprintf_s(m_pTagLine->m_pBuffer, 0x96, "SONIC & ALL*STARS RACING TRANSFORMED ALPHA BUILD (%d - %s %s)",
					SE_BUILD_NUMBER, SE_BUILD_DATE("Jan 15 2014"), SE_BUILD_TIME("10:38:10"));
				ToolSceneManager()->ChangeTextObjectString(Hash("TAGLINE\\TAGLINE"), m_pTagLine);
			}
			SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->LoadInitSoundBank();
			m_state = kState_InitBankLoading;
		}
		break;
	case kState_InitBankLoading:
		if (SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->m_initState == SeAudio_WwiseManager::kInit_Loaded || SlAudio_Wwise::ms_DisableAudio != 0)
		{
			m_GlobalAudioData.ClearResourceList();
			m_GlobalAudioData.AddResource(SlStringT<char>("ASN_GlobalAudio.bnk"));
			m_GlobalAudioData.AddResource(SlStringT<char>("ASN_Music.bnk"));
			m_GlobalAudioData.AddResource(SlStringT<char>("ASN_UI_FE.bnk"));
			m_GlobalAudioData.AddResource(SlStringT<char>("ASN_Audience.bnk"));
			m_GlobalAudioData.AddResource(SlStringT<char>("ASN_Announcer.bnk"));
			m_GlobalAudioData.AddResource(SlStringT<char>("ASN_UI_Ingame.bnk"));
			m_GlobalAudioData.Sort();
			m_GlobalAudioData.StartLoadResources();
			m_state = kState_BanksLoading;
		}
		break;
	case kState_BanksLoading:
		if (m_GlobalAudioData.IsLoaded())
		{
			PartyManager::LoadMemberStrings();
			m_state = kState_Racing;
		}
		break;
	case kState_ResidentLoaded:
	{
		const TrackInfo* const track =
			GameDatabase::GetTrack(g_GameConfig.m_pEvent->m_tracks[GrandPrixTournament::m_CurrentRound]);
		const char* const screen = track->m_pLoadingScreen;
		char loading[100];
		if (strcmp(screen, "(unknown)") != 0)
		{
			sprintf_s(loading, 100, "ui\\frontend\\Loading_WorldTour\\%s", screen);
		}
		else
		{
			sprintf_s(loading, 100, "ui\\frontend\\Loading_WorldTour\\%s", "Loading_Afterburner");
		}
		const bool loaded = !g_pResourceManager->IsLoading(SlStringT<char>("ui\\frontend\\fruitmachine\\fruitmachine")) &&
			!g_pResourceManager->IsLoading(SlStringT<char>(loading));
		if (loaded)
		{
			if (!ToolSceneManager()->IsSceneCreated(Hash("FRUIT_MACHINE")))
			{
				ToolSceneManager()->CreateScene(Hash("FRUIT_MACHINE_LOADING_ICON"), true, 0);
				ToolSceneManager()->CreateScene(Hash("FRUIT_MACHINE"), true, 0);
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->SetupFruitMachineBackground(track->m_fruitBackground, track->m_loadingScreenScene, 0);
			}
			m_state = kState_Quitting;
		}
		break;
	}
	case kState_Quitting:
		PopUpManager::ms_pSE_RTTI_SINGLETON->m_openCounter = 1;
		if (!EmSumoToolNode::IsFadeActive())
		{
			g_AnimSequence.OnExit();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_Loading, OutputRouting_Main);
			if (ToolSceneManager()->IsSceneCreated(Hash("FRUIT_MACHINE")))
			{
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasFinishedFruitMachine();
			}
			if (m_pauseHandler.IsPaused())
			{
				m_pauseHandler.EndPauseImmediately(1, 1);
			}
			RaceHandler::StopGame();
			m_state = kState_Stopping;
		}
		break;
	case kState_Stopping:
		if (RaceHandler::IsGameStopped() && !SeApp::ms_pSingleton->LimboHasNodes())
		{
			RaceHandler::DestroyGameWorld();
			m_state = kState_WorldDestroyed;
		}
		break;
	case kState_WorldDestroyed:
		if (!SeApp::ms_pSingleton->LimboHasNodes())
		{
			GameDataLoader::UnloadGameResources();
			m_state = kState_ResourcesUnloaded;
		}
		break;
	case kState_ResourcesUnloaded:
		if (!SeApp::ms_pSingleton->LimboHasNodes())
		{
			ResourceManager_FlushGlobalResources();
			m_state = kState_GlobalsFlushed;
		}
		break;
	case kState_GlobalsFlushed:
	{
		SeApp* const app = SeApp::ms_pSingleton;
		if (app->LimboHasNodes())
		{
			break;
		}
		if (app->m_settings.m_toolMode == 0)
		{
			SeClockManager::ms_pSE_RTTI_SINGLETON->Resume();
			SeNodeBase_ClearUnresolved();
			SeParticleManager::ms_pSE_RTTI_SINGLETON->ClearActiveSystems();
			SePhysicsManager::ms_pSE_RTTI_SINGLETON->ResetWorld();
			ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableUpdate);
			ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
			ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRenderDebug);
			WaterManager::ms_pSE_RTTI_SINGLETON->m_bufferFreeDelay = 2;
			SeWindowManager::ms_pSE_RTTI_SINGLETON->OnLevelUnloaded();
			if (!SoftResetManager::ms_pSE_RTTI_SINGLETON->IsResetInProgress())
			{
				if (IsGameTournament())
				{
					if (m_round > -1)
					{
						InitTournamentRound(m_round);
						TriggerNextRound();
						m_round = -1;
						m_state = kState_SoftReset;
						break;
					}
					if (GrandPrixTournament::m_CurrentRound < GrandPrixTournament::m_NumRounds && m_quitting == 0)
					{
						InitNextTournamentRound();
						TriggerNextRound();
						m_state = kState_SoftReset;
						break;
					}
				}
				ReturnToFrontEnd();
			}
		}
		m_state = kState_SoftReset;
		break;
	}
	case kState_SoftReset:
		if (!SoftResetManager::ms_pSE_RTTI_SINGLETON->IsResetInProgress())
		{
			m_state = kState_Racing;
		}
		break;
	}

	if (m_state <= kState_Racing)
	{
		const float frameTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		m_pauseHandler.Update();
		m_pUserManager->Update();
		if ((!m_pauseHandler.IsPaused() || Network_IsNetworkGame()) && (m_nodeFlags & SeNodeBaseFlag_EnableUpdate) != 0)
		{
			::MessageManager::Update();
			RaceHandler::Update(frameTime);
		}
	}
}

void ResourceManager_FlushGlobalResources()
{
	GameDataLoader::s_NavResources.UnloadResources();
	GameDataLoader::s_NavResources.ClearResourceList();
}
