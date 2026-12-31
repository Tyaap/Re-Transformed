#pragma once
#include "WaveDef.h"
#include "SeCore/Common/SePtr.h"
#include "Race_GameTypeTrackBase.h"

class ExcelData;
class SlXMLAttribute;
class RacePosition;
class Racer;
class SeInstanceTransformNode;
class Traffic;
class TriggerPhantomDefinitionNode;
namespace HUD { class Minimap_Item; }

class Race_GameTypeOvertake : public Race_GameTypeTrackBase
{
public:
	virtual ~Race_GameTypeOvertake(); // 0x0077DF80
	virtual void Init() override; // 0x0077C2A0
	virtual void LoadedInit() override; // 0x0077AE30
	virtual int GetWTCriteria(int) override; // 0x0077B270
	virtual void Reset() override; // 0x0077D1F0
	virtual void StartSetupLoad() override; // 0x0077B4D0
	virtual void SetupLoadInit() override; // 0x0077DD10
	virtual void OnPostIntegrate(float) override; // 0x0077C900
	virtual void UpdateCurrentPositions(RacePosition*) override; // 0x0077AE40
	virtual void UpdateGameOverCheck() override; // 0x0077C020
	virtual int EnableGameNodes(unsigned int) override; // 0x0077C3C0
	virtual void RaceEventInterface(int, int, int, void*) override; // 0x0077B640
	virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x0077C840
	virtual unsigned int UpdateMiniMapIcons(HUD::Minimap_Item*, unsigned int, unsigned int) override; // 0x0077B350
	virtual unsigned int Succeeded(int) override; // 0x0077AF90
	virtual void TimePickupUsed(Racer*) override; // 0x0077B850
	virtual void DoModeTutorial() override; // 0x0077C240
	virtual void ModeUpdate(float) override; // 0x0077B890

	static OvertakeSetup m_Setup;  // 0x00B891B0
	static void SerialiseModeXmlData(SlXMLAttribute*, unsigned int);  // 0x0075B850 (empty body)
	Traffic* GetLeadingTraffic();  // 0x0077B120

	void PopulateSetup(ExcelData* data, const char* sheetName, unsigned int columnIndex);  // 0x0077ACD0
	void TrafficAudio();  // 0x0077AEA0
	void AddTime(int racerIndex, int seconds);  // 0x0077B020
	int GetFreeTraffic();  // 0x0077B1C0
	int WaveSpawn(int waveNumber);  // 0x0077BDE0
	Race_GameTypeOvertake();  // 0x0077C160
	void HideTraffic();  // 0x0077C740
	void SetupFromDatabase(ExcelData* data);  // 0x0077D2A0

	Traffic* m_traffic[128]; // +0x120
	SePtr<TriggerPhantomDefinitionNode> m_phantomDefinition; // +0x320
	SePtr<SeInstanceTransformNode> m_endMarkers[16]; // +0x328
	SePtr<SeInstanceTransformNode> m_linkMarkers[16]; // +0x3A8
	SePtr<SeInstanceTransformNode> m_blockerMarkers[3]; // +0x428
	unsigned char m_pickupsUsed[10]; // +0x440
	float m_timeLeft[10]; // +0x44C
	float m_longestTime[10]; // +0x474
	int m_crashed[10]; // +0x49C
	int m_crashFlags[10]; // +0x4C4
	int m_numWaveDefs; // +0x4EC
	OvertakeWaveData* m_pWaveDefs; // +0x4F0
	WaveInfo m_sequence[32]; // +0x4F4
	int m_numSequence; // +0x6F4
	int m_wave; // +0x6F8
	unsigned int m_introShown; // +0x6FC  Guessed: the name.
	unsigned int m_trafficTutorialPending; // +0x700  Guessed: the name.
	float m_trafficTutorialTimer; // +0x704  Guessed: the name.
};
