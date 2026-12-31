#pragma once
#include "SeCore/Common/SePtr.h"
#include "Race_GameTypePanzaSpawner.h"
#include "Libraries/Race/Source/RacingGame/PanzaModeTypes.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypePanzaEnemy.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeTrackBase.h"

class RacePosition;
class SeDefinitionNode;
class SlXMLAttribute;
class TriggerPhantomInstanceNode;
namespace SlSimdMath { class SlVector4; }

class Race_GameTypePanza : public Race_GameTypeTrackBase
{
public:
	virtual ~Race_GameTypePanza(); // 0x007A9A70
	virtual void Init() override; // 0x007A8B80
	virtual void LoadedInit() { Race_GameTypeTrackBase::LoadedInit(); } // 0x0077AE30
	virtual void Reset() override; // 0x007A8FE0
	virtual void UpdateCurrentPositions(RacePosition*) override; // 0x007A2F70
	virtual void UpdateGameOverCheck() override; // 0x007A8D90
	virtual int EnableGameNodes(unsigned int) override; // 0x007A8C00
	virtual void RaceEventInterface(int, int, int, void*) override; // 0x007A9140
	virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x007A91D0
	virtual void ModeUpdate(float) override; // 0x007A9AB0

	SeDefinitionNode* GetEntityDefinitionForType(const char* name);  // 0x007A9250
	bool CreateSpawnersFromPhantom(const TriggerPhantomInstanceNode* phantom, char* sheet);  // 0x0089B600
	void SetupSpawners(SePtr<SeGraphNode> folder);  // 0x0089B6E0
	int FindFreeObject();  // 0x007A8E70

	static void SerialiseModeXmlData(SlXMLAttribute* attribute, unsigned int mode);  // 0x007A8B30
	void ResetScores();  // 0x007A8C30
	unsigned int FindInactiveObject(unsigned int kind);  // 0x007A8E30
	unsigned int AddPhantomForType(Panza_WaveObject* objects, int index, const char* name);  // 0x007A8E90
	void AddPopupScore(SlSimdMath::SlVector4& position, unsigned int score);  // 0x007A8EF0
	bool ActivateSpawner(const char* tag);  // 0x007A8F90
	int CalculateBonusScore(unsigned int player, unsigned int score);  // 0x007A9000
	void* RacerHitCollision(int racer, int object);  // 0x007A9070
	void PlayerAddScore(unsigned int player, int score);  // 0x007A90E0
	int SetupTrackTargetsByFolder(char* folderName);  // 0x007A9320
	void InitEnemyPool(char* name, int kind);  // 0x007A9690
	Race_GameTypePanza();  // 0x007A99B0
	void UpdatePopupScores(float deltaTime);  // 0x007ABC80
	unsigned int CreateEnemyFromDataBase(char* sheet, const char* enemy);  // 0x0089B8B0

	PopupScore m_popups[64]; // +0x120
	Panza_WaveSpawner m_spawners[128]; // +0x920
	Panza_WaveObject m_objects[100]; // +0x5120
	Panza_EnemySettings m_enemyTypes[12]; // +0x2A2E0
	char m_setUp; // +0x2AF40
	char m_enemiesMade; // +0x2AF41
	Panza_PlayerScore m_players[8]; // +0x2AF44
	char m_unknown2B004[0x4];
	unsigned int m_spawnerCount; // +0x2B008
	int m_startHealth; // +0x2B00C
	unsigned int m_knownEnemyTypes; // +0x2B010
};
