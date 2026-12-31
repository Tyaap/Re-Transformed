#pragma once
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "SeCore/Common/SePtr.h"

class GameEffectParticleSystem;
class Race_GameTypeKnockout;
class SeInstanceTransformNode;
namespace SlSimdMath { class SlVector4; }

class BackMarkerChaser
{
public:
	BackMarkerChaser();
	void UpdateEnd(float);  // 0x00796BA0
	void StartEffects();  // 0x00797F30
	void UpdateRacerChaseOffset(float dt);  // 0x00796020
	void MoveToTarget(SlSimdMath::SlVector4& target, float dt, float speed);  // 0x007960D0
	void UpdateExecuting(float dt);  // 0x007965A0
	SlSimdMath::SlVector4 GetWorldChaseOffset();  // 0x00796630
	void ResetChaserPosition(unsigned int racerIndex);  // 0x007966A0
	void Init();  // 0x007975E0
	void MoveEffects();  // 0x00797660
	void UpdateWaiting(float dt);  // 0x00797B70
	void UpdateState(int, float dt);  // 0x00798110

	int m_state; // +0x0
	float m_phaseA; // +0x4
	float m_phaseB; // +0x8
	float m_executeTime; // +0xC
	int m_racer; // +0x10
	int m_target; // +0x14
	SlSimdMath::SlVector4 m_vectorA; // +0x20
	SlSimdMath::SlVector4 m_vectorB; // +0x30
	Race_GameTypeKnockout* m_pOwner; // +0x40
	char m_unknown44[0x8];
	int m_chaseState; // +0x4C
	GameEffectParticleSystem* m_pEffect; // +0x50
	SePtr<SeInstanceTransformNode> m_pIcon; // +0x54
};

#include "Race_GameTypeTrackBase.h"

class ExcelData;
class RacePosition;
class Racer;
class SeNodeBase;
class SlXMLAttribute;
namespace HUD { class Minimap_Item; }

// Guessed: the names (behaviour). The knockout mode, in m_modeState.
enum KnockoutModeState
{
	KnockoutModeState_Start = 0,
	KnockoutModeState_Warmup = 1,
	KnockoutModeState_Rounds = 2,
};

class Race_GameTypeKnockout : public Race_GameTypeTrackBase
{
public:
	virtual ~Race_GameTypeKnockout(); // 0x00797CD0
	virtual void Init() override; // 0x00798350
	virtual void LoadedInit() override; // 0x0077AE30
	virtual void Reset() override; // 0x007983A0
	virtual void StartSetupLoad() override; // 0x00796770
	virtual void SetupLoadInit() override; // 0x007981A0
	virtual void DeloadResources() override; // 0x00797250
	virtual void OnPostIntegrate(float) override; // 0x007983B0
	virtual void UpdateCurrentPositions(RacePosition*) override; // 0x00796360
	virtual void UpdateGameOverCheck() override; // 0x00795E60
	virtual int EnableGameNodes(unsigned int) override; // 0x00768710
	virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x00797ED0
	virtual void ProcessVehicleTovehicleCollision(Racer*, Racer*) override; // 0x00796430
	virtual float GetVehicleClassMul(Racer*, float) override; // 0x00795F40
	virtual unsigned int UpdateMiniMapIcons(HUD::Minimap_Item*, unsigned int, unsigned int) override; // 0x00795B30
	virtual unsigned int Succeeded(int) override; // 0x007958E0
	virtual void ModeUpdate(float) override; // 0x00797130

	Race_GameTypeKnockout();  // 0x00797D10
	bool IsEliminated(unsigned int racer);
	unsigned int GetEliminatedRound(unsigned int racer);
	void HideMarkerIcon();
	static int m_BackMarkerTarget;  // 0x00B8A79C

	static void SerialiseModeXmlSheet(SlXMLAttribute* parent, unsigned int flags);  // 0x007953F0
	static void SerialiseModeXmlData(SlXMLAttribute* parent, unsigned int flags);  // 0x007954A0
	void PopulateSetup(ExcelData* data, const char* sheet, unsigned int index);  // 0x007954E0
	float GetRoundTimeRemaining();  // 0x00795900
	int GetBackMarkerId();  // 0x00795930
	int CountActiveHumans();  // 0x00795990
	void SendMessage_ResetTimer(unsigned int racer);  // 0x00795A10
	int GetLeadingLacer();  // 0x00795A40
	void UpdateLaps();  // 0x00795A90
	void ShowRoundTimer();  // 0x00795CA0
	void HideRoundTimer();  // 0x00795D20
	void UpdateRoundTimer();  // 0x00795D80
	int GetBackMarkerRacer();  // 0x00795ED0
	void SortCurrentPositions(RacePosition* positions);  // 0x007961B0
	void SetSucceeded();  // 0x00796380
	void ResetTimer(unsigned int target);  // 0x007964D0
	int GetNextVictimId();  // 0x00796820
	void UpdateRace(float);  // 0x00796950
	void ResetGhostEffects();  // 0x00796C20
	void Completed(int);  // 0x00796DB0
	void RemoveBackMarker(unsigned int id);  // 0x00796E20
	void EliminateBackMarker(unsigned int id);  // 0x00796F40
	void UpdateWarmup(float);  // 0x007970B0
	void ShowMarkerIcon(unsigned int racerIndex);  // 0x00797280
	void ResetState();  // 0x00797D90

	float m_roundStartTime; // +0x120
	int m_round; // +0x124
	int m_eliminated[12]; // +0x128
	int m_lastBackMarker; // +0x158
	float m_chaseDelay; // +0x15C
	char m_unknown160[0x4];
	unsigned int m_succeeded; // +0x164
	KnockoutModeState m_modeState; // +0x168
	BackMarkerChaser m_chaser; // +0x170
	float m_roundDelay; // +0x1D0
	int m_roundAIProfile; // +0x1D4
	float m_chaseHeading; // +0x1D8
	SePtr<SeNodeBase> m_pWarmupNode; // +0x1DC
	char m_unknown1E4[0xC]; // up to the class size
};
