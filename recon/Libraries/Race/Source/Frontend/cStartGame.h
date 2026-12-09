#pragma once
#include "cFrontEndScene.h"

class RacerInfo;

class cStartGame : public cFrontEndScene
{
public:
	virtual ~cStartGame(); // 0x007565D0
	virtual void PreUpdate() override; // 0x00754DE0
	virtual void Update() override; // 0x008C6080
	virtual void PostUpdate() override; // 0x00754DE0
	virtual void Finish() override; // 0x008C35A0

	RacerInfo* GetRandomAvailableUnlockedCharacter(std::vector<RacerInfo*>* characters, unsigned int exclude);  // 0x008C3720
	static void __stdcall RemoveCharacterFromList(std::vector<RacerInfo*>* characters, unsigned int hash);  // 0x008C37E0
	bool IsCharacterInList(std::vector<RacerInfo*>* list, unsigned int hash);

	cStartGame();  // 0x008C3410
	void PassOnModsToGame();  // 0x008C34A0
	void QuickRaceStart();  // 0x008C3830
	void MiniGameStart();  // 0x008C3D50
	void MatchMakingStart();  // 0x008C40F0
	void TAStart();  // 0x008C43A0
	void GPStart();  // 0x008C4840
	void WorldTourStart();  // 0x008C4F10
	void PartyPlayStart();  // 0x008C5B50
};
