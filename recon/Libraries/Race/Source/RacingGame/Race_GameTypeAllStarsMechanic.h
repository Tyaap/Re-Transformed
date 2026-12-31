#pragma once
#include "AllStarMechanicTypes.h"
#include "AllStarMechanics_WaveObject.h"
#include "ASMMechanic.h"
#include "AllStarMechanics_WaveSpawner.h"
#include "PanzaModeTypes.h"
#include "Race_GameTypeTrackBase.h"

class AllStarMechanics_WaveSpawner;
class RacePosition;
class SeDefinitionNode;
namespace SlSimdMath { class SlVector4; }

class Race_GameTypeAllStarsMechanic : public Race_GameTypeTrackBase
{
public:
	virtual ~Race_GameTypeAllStarsMechanic(); // 0x007AEBF0
	virtual void Init() override; // 0x007AB8F0
	virtual void LoadedInit() override; // 0x0077AE30
	virtual void Reset() override; // 0x007ACAF0
	virtual void StartSetupLoad() override; // 0x007AC590
	virtual void SetupLoadInit() override; // 0x007AC6A0
	virtual void UpdateCurrentPositions(RacePosition*) override; // 0x007A2F70
	virtual int EnableGameNodes(unsigned int) override; // 0x007AB920
	virtual void RaceEventInterface(int, int, int, void*) override; // 0x007AD3A0
	virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x007ADC70
	virtual void ModeUpdate(float) override; // 0x007AED80

	SeDefinitionNode* GetEntityDefinitionForType(const char* name);  // 0x007ADCD0
	int SetupTrackTargetsByFolder(const char* trackName);  // 0x007ADD80
	void UpdateControls();  // 0x007ADA10
	int FindFreeObject();  // 0x007ABBB0
	unsigned int AddPhantomForType(AllStarMechanics_WaveObject* waves, unsigned int index, const char* name);  // 0x007ABBD0
	int FindInactiveObject(unsigned int type);
	void InitBullets();  // 0x007AE020
	void InitGrunts();  // 0x007AE250
	void InitGhosts();  // 0x007AE470
	void DebugDrawScores();  // 0x007AD620
	void AddPopupScore(SlSimdMath::SlVector4& position, unsigned int score);
	void UpdatePopupScores(float deltaTime);
	Race_GameTypeAllStarsMechanic();  // 0x007AC9D0
	int GetClass();
	void SetupTrackObjects();

	void ResetScores();  // 0x007ABAB0
	void FixDamage(int fault);  // 0x007ABE80
	int GetProbableRacer();  // 0x007ACC00
	int GetProbableFault(int total);  // 0x007ACC80
	void DamageRacer(int racer, unsigned int fault);  // 0x007ACD00
	void ObjectHitByWeapon(int, int index);  // 0x007AD510
	void RacerHitCollision(int racer, int object);  // 0x007AD5C0
	void TriggerObjectUpdate(float dt);  // 0x007AEC30

	ASMPopupScore m_popups[64]; // +0x120
	AllStarMechanics_WaveSpawner m_spawner; // +0x920
	AllStarMechanics_WaveObject m_waves[100]; // +0x980
	unsigned char m_ready; // +0x235C0
	unsigned char m_wavesCreated; // +0x235C1
	unsigned int m_counters[8][5]; // +0x235C4
	char m_unknown23664[0x4];
	ASMMechanic m_faults; // +0x23668
	unsigned int m_unknown236C4; // +0x236C4
	int m_stageIndex; // +0x236C8  Guessed: the name.
	AllStarMechanicEvent m_events[4]; // +0x236CC
	AllStarMechanicStage m_settings; // +0x2387C
	int m_totalBreaks; // +0x23894
	float m_time; // +0x23898
};
