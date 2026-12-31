#pragma once
#include "SlMaths/Common/SlVector4.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"

namespace SlSimdMath { class SlVector4; }

class DeRezLine : public NavRacingLineTracker
{
public:
	DeRezLine();
	void Reset();  // 0x007A1900
	void Move(float dt);  // 0x007A1990
	bool SetStartPos();  // 0x007A1C20

	SlSimdMath::SlVector4 m_position; // +0x1D0
	SlSimdMath::SlVector4 m_velocity; // +0x1E0
	float m_fadeTime; // +0x1F0
	float m_speed; // +0x1F4
	float m_unknown1F8; // +0x1F8
	float m_trackWidth; // +0x1FC
	float m_slowTime; // +0x200
	float m_slowFactor; // +0x204
	SlSimdMath::SlVector4 m_crossSection; // +0x210
	SlSimdMath::SlVector4 m_trackDir; // +0x220
	SlSimdMath::SlVector4 m_trackUp; // +0x230
};

#include "SeCore/Common/SePtr.h"
#include "Race_GameTypeTrackBase.h"

class RacePosition;
class SeDefinitionNode;
class SlXMLAttribute;

class Race_GameTypeDeRez : public Race_GameTypeTrackBase
{
public:
	virtual void Init() override; // 0x0078FAD0
	virtual void LoadedInit() override; // 0x0077AE30
	virtual void Reset() override; // 0x007A1BF0
	virtual void UpdateCurrentPositions(RacePosition*) override; // 0x007984F0
	virtual int EnableGameNodes(unsigned int) override; // 0x007A1490
	virtual void RaceEventInterface(int, int, int, void*) override; // 0x007A1EB0
	virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x007A9BC0
	virtual void ModeUpdate(float) override; // 0x007A2D50

	SeDefinitionNode* GetEntityDefinitionForType(const char* name);  // 0x007A2400
	void InitMines();  // 0x007A2B60
	int SetupTrackObjectsByLap(SePtr<SeInstanceNode> folder, unsigned int lap);  // 0x007A24A0

	static void SerialiseModeXmlSheet(SlXMLAttribute* parent, unsigned int flags);  // 0x007A12E0
	static void SerialiseModeXmlData(SlXMLAttribute* parent, unsigned int flags);  // 0x007A1440
	void CheckRacerElimination(unsigned int index);  // 0x007A14C0
	void UpdateTrackObjects();  // 0x007A1560
	float GetderezDistance(unsigned int index);  // 0x007A1720
	void CheckObjectCollision();  // 0x007A1790
	unsigned int AddPhantomForType(GameTypeRace_Trigger* triggers, int index, const char* name);  // 0x007A1870
	Race_GameTypeDeRez();  // 0x007A1D00
	void TriggerMine(unsigned int wave, SlSimdMath::SlMatrix4& matrix);  // 0x007A1FC0
	void UpdateDeRezLine(float delta);  // 0x007A2170
	void TriggerMineWave(float dt);  // 0x007A21E0
	int SetupTrackObjectsByFolder(char* name);  // 0x007A2840
	void UpdateTrackObstacles(float dt);  // 0x007A2950

	DeRezLine m_line; // +0x120
	unsigned char m_started; // +0x360
	unsigned char m_nodesOn; // +0x361
	unsigned int m_numObjects; // +0x364
	int m_objectsReady; // +0x368
	float m_swayPhase; // +0x36C
	float m_mineTimer; // +0x370
	GameTypeRace_Trigger m_objects[256]; // +0x380
	GameTypeRace_Trigger m_mines[64]; // +0x56380
};
