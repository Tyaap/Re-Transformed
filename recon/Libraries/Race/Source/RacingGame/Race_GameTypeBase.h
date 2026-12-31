#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlColourf.h"
#include "Libraries/Race/Source/MiniMapSetup.h"
#include "SlMaths/Common/SlVector4.h"
#include "eDriveMode.h"
#include "RaceHandler.h"
#include "eFinishReason.h"
#include "SeCore/Common/SeCallback.h"

class Finisher;
class NetMessage_RaceModeComplex;
class RacePosition;
class Racer;
class ResourceList;
class SeInstanceEntityNode;
class SeInstanceNode;
class SlCameraBase;
class SlXMLAttribute;
class WeaponLaunchProperties;
namespace HUD { class HUDQueuedTextCallback; }
namespace HUD { class Minimap_Item; }
namespace SlSimdMath { class SlMatrix4; }
namespace SlSimdMath { class SlVector4; }

class Race_GameTypeBase
{
public:
	// Guessed: the names (after the functions that set them). The mode in m_loadState / m_runState.
	enum
	{
		kGameTypeState_Unloaded = 1,
		kGameTypeState_Loading = 2,
		kGameTypeState_Loaded = 3,
		kGameTypeState_Ready = 4,
		kGameTypeState_Running = 5,
		kGameTypeState_Stopped = 6,
		kGameTypeState_Reloading = 7
	};

	virtual ~Race_GameTypeBase(); // 0x0071E9E0
	virtual void Init(); // 0x0075B850
	virtual void LoadedInit(); // 0x0071D3F0
	virtual int GetWTCriteria(int racer); // 0x0071E630
	virtual void OnNetMessage_Respot(Racer*) {} // 0x0068CB30
	virtual void Reset(); // 0x0071D210
	virtual void OnRestart(); // 0x0071DE80
	virtual void StartSetupLoad() {} // 0x0075B850
	virtual void SetupLoadInit() {} // 0x0075B850
	virtual void Render(); // 0x0075B850
	virtual void RenderResults() {} // 0x0075B850
	virtual void InitHUD() { m_hudInitialised = 1; } // 0x006A76F0
	virtual void DestroyHUD() {} // 0x0075B850
	virtual void ShowHUD() {} // 0x0075B850
	virtual void HideHUD() {} // 0x0075B850
	virtual void SetupGameModeUI(unsigned int) {} // 0x0068CB30
	virtual void DestroyGameModeUI() {} // 0x0075B850
	virtual void OnPostResetEverything() {} // 0x0075B850
	virtual void OnCustomForceFinish() {} // 0x0075B850
	virtual void LoadResources(); // 0x0071EA60
	virtual void DeloadResources(); // 0x0071D370
	virtual int HasLoadedResources(); // 0x0071D3A0
	virtual void PostUpdate(float); // 0x0068CB30
	virtual void OnPostIntegrate(float) {} // 0x0068CB30
	virtual void WeaponNetMessage(WeaponLaunchProperties*) {} // 0x0068CB30
	virtual int OverridePositionsAsSecondary() const { return 0; } // 0x0045FC10
	virtual void UpdateCurrentPositions(RacePosition* positions); // 0x0071D2C0
	virtual void UpdateGameOverCheck() {} // 0x0075B850
	virtual void ReadyToStart(); // 0x0071D430
	virtual void Start(); // 0x0071D470
	virtual void Stop(); // 0x0071D4A0
	virtual int EnableGameNodes(unsigned int enable); // 0x0071FAC0
	virtual void ResetGameNodes(); // 0x0075B850
	virtual void RaceEventInterface(int, int, int, void*); // 0x00431BA0
	virtual void OnNetMessage_RaceModeEvent(int racer, int event, int value, int); // 0x0071D650
	virtual void OnNetMessage_RaceModeComplex(NetMessage_RaceModeComplex*) {} // 0x0068CB30
	virtual void ProcessGameWonMessage(int, int); // 0x0071EB50
	virtual void GhostyTouch(int racerIndex, int ghostIndex); // 0x0071F800
	virtual int GetInterestedInVehicularCollision() { return m_interestedInVehicularCollision; } // 0x006A7700
	virtual void ProcessVehicleTovehicleCollision(Racer* first, Racer* second); // 0x0071D9E0
	virtual int DisablePositionLaps() { return 0; } // 0x0045FC10
	virtual float GetAutoReloadTimeOverride() { return -1.0f; } // 0x006A7710
	virtual int GetAIOpponentIndex(int index) { return index; } // 0x006A7720
	virtual bool SetAIControl(Racer*, eDriveMode, bool) { return false; } // 0x006A7730
	virtual bool SetHumanControl(Racer*) { return false; } // 0x00494960
	virtual bool InitGridPosition(Racer*, int, int); // 0x006A7730
	virtual float GetVehicleClassMul(Racer*, float multiplier); // 0x007A77B0
	virtual void RequestBoost(Racer*) {} // 0x0068CB30
	virtual void GetFinishedReason(unsigned int, unsigned int&) {} // 0x0079C370
	virtual int GetEntityColour(SlColourf<0, 1, 2, 3>&, SePtr<SeInstanceEntityNode>, unsigned int)  // 0x006AAE20
	{
		return 0;
	}
	virtual int IsRacerImmuneInGamMode(unsigned int, unsigned int) { return 0; } // 0x005CF740
	virtual SlCameraBase* CreateCustomCamera(Racer*); // 0x00586D10
	virtual MiniMap::MiniMapSetup::Camera* SetupMiniMapCam(); // 0x0071F640
	virtual unsigned int UpdateMiniMapIcons(HUD::Minimap_Item* items, unsigned int maxItems, unsigned int viewer); // 0x0071E740
	virtual void GetMiniMapIconScale(int /*racerIndex*/, float& scale) { scale = 1.0f; } // 0x006A7740
	virtual void GetMiniMapTargetRacer(int /*racerIndex*/, int& targetRacer) { targetRacer = -1; } // 0x006A7750
	virtual float GetMiniMapClipRadius() { return 1.0f; } // 0x006A7760
	virtual int GetShowMiniMapRacerIcons() const { return 1; } // 0x0052CCC0
	virtual bool GetShowMiniMapTrackIcons() const { return false; } // 0x0045FC10
	virtual bool GetShowMiniMapWeaponIcons() const { return false; } // 0x0045FC10
	virtual int GetJumboMapVisibleRacers() { return -1; } // 0x005C0C40
	virtual int GetJumboMapNumRacers() { return RaceHandler::m_iNumActiveRacers; } // 0x006A7770
	virtual void GetRacerMarkerEnabled(unsigned int, unsigned int, int, unsigned int&); // 0x00431BA0
	virtual unsigned int Succeeded(int) { return 1; } // 0x006A7780
	virtual void TimePickupUsed(Racer*); // 0x0068CB30
	virtual int GetJumboMapMode(); // 0x0045FC10
	virtual void SortFinalPositions(Finisher*, int); // 0x0079C370
	virtual void DoModeTutorial() {} // 0x0075B850
	virtual void ModeUpdate(float); // 0x0068CB30
	virtual void SyncModeUpdate() {} // 0x0075B850
	virtual void UpdateGameTimer(float dt); // 0x0071DFC0

	SePtr<SeInstanceNode> GetSubFolderByTag(const char* trackName, const char* path);  // 0x0071F0C0
	void ShowTutorialMessageText(const char* text, float scale, int racerIndex);  // 0x0071EBF0
	static NetMessage_RaceModeComplex* SendNetMessage_CreateComplex();  // 0x0071D530
	static ResourceList m_GameModeResources;  // 0x00BD5144
	static ResourceList m_GameModeResourcesReload;  // 0x00BD5148
	void DebugModeCompleted() {}

	Race_GameTypeBase();  // 0x0071D150
	void SynchronisedUpdate();  // 0x0071D410
	void InitialiseTimer(float start, float limit, unsigned int countDown, unsigned int mode, float offset);  // 0x0071D4C0
	void SendNetMessage_SendComplex(NetMessage_RaceModeComplex* message);  // 0x0071D550
	void SendNetMessage_RaceModeEvent(int racer, int event, int value, int extra);  // 0x0071D580
	void GetPlayerName(int racer, char* name);  // 0x0071D6F0
	void EnableRacerLives(unsigned int enable, unsigned int racerIndex, float time);  // 0x0071D7B0
	void RemoveGhosts();  // 0x0071D840
	void ProcessGhostCollisions(Racer* first, Racer* second);  // 0x0071D8D0
	static void SerialiseXmlData(SlXMLAttribute* parent, unsigned int flags);  // 0x0071D950
	int GetWTEventId();  // 0x0071DA30
	int GetWtEventDiff();  // 0x0071DA40
	static void UpdateResurrectionSticker();  // 0x0071DA50
	void ResetEliminationDisable(unsigned int racerIndex);  // 0x0071DA70
	void ShowEliminatedSwipe(unsigned int racerIndex, eFinishReason reason);  // 0x0071DAE0
	void HideEliminatedSwipe(unsigned int racer);  // 0x0071DC90
	void HideAllEliminatedSwipes();  // 0x0071DD00
	void UpdateEliminated(float dt);  // 0x0071DD80
	void Update(float dt);  // 0x0071DED0
	void HideMessageText(int racer);  // 0x0071E2B0
	void HideTutorialMessageText(int racer);  // 0x0071E340
	void InstanceParticlesParent(char* name, SeInstanceNode* parent, float* colour, float scale);  // 0x0071E3D0
	void InstanceParticles(char* name, SlSimdMath::SlMatrix4& matrix, float* colour);  // 0x0071E4F0
	void ShowModeInitialTutorial(int tutorial);  // 0x0071E6C0
	void ShowMessageText(const char* text, float scale, int racerIndex, HUD::HUDQueuedTextCallback* callback, unsigned int flags, unsigned int upperCase);  // 0x0071ED90
	void ShowGlobalText(const char* text, float time, HUD::HUDQueuedTextCallback* callback, unsigned int data);  // 0x0071EF40
	void ExplodeRacer(Racer* racer);  // 0x0071EF70
	void InitMiniMapMarkers();  // 0x0071F3E0
	void PlayerEliminated(unsigned int index, eFinishReason reason);  // 0x0071F6B0

	MiniMap::MiniMapSetup::Camera m_miniMapCamera; // +0x10
	SlSimdMath::SlVector4 m_trackBoundsMin; // +0x50
	SlSimdMath::SlVector4 m_trackBoundsMax; // +0x60
	SlSimdMath::SlVector4 m_trackBoundsSize; // +0x70
	float m_time; // +0x80
	float m_limit; // +0x84
	float m_ghostHitTimer; // +0x88
	float m_warningStart; // +0x8C
	float m_beepTimer; // +0x90
	unsigned char m_loadState; // +0x94
	unsigned char m_runState; // +0x95
	unsigned char m_ghostLives; // +0x96
	unsigned char m_ghostHitRadius; // +0x97
	int m_sortAscending; // +0x98
	unsigned int m_hudInitialised; // +0x9C
	int m_addFinishers; // +0xA0
	int m_running; // +0xA4
	int m_countDown; // +0xA8
	int m_interestedInVehicularCollision; // +0xAC
	int m_winCompletesRace; // +0xB0
	unsigned int m_ghostCollisions; // +0xB4
	unsigned int m_ghostHittable; // +0xB8  Guessed: the name.
	int m_firstRun; // +0xBC
	int m_showEliminations; // +0xC0
	int m_warning; // +0xC4
	int m_warningShown; // +0xC8
	int m_modeFlag; // +0xCC
	int m_tutorialPending; // +0xD0
	unsigned char m_eliminated[10]; // +0xD4
	float m_eliminationTimers[10]; // +0xE0
};

int __cdecl Sort_Race_Positions(const void* a, const void* b);  // 0x0071D240
