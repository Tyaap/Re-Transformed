#pragma once
#include "cFrontEndScene.h"

class RacerInfo;

class cStartGame : public ::cFrontEndScene
{
public:
    virtual ~cStartGame(); // 0x007565D0
    virtual void Update() override; // 0x008C6080
    virtual void Finish() override; // 0x008C35A0

    RacerInfo *GetRandomAvailableUnlockedCharacter(::std::vector<RacerInfo * > *characters, unsigned int exclude);
    static void __stdcall RemoveCharacterFromList(::std::vector<RacerInfo * > *characters, unsigned int hash);
    bool IsCharacterInList(::std::vector<RacerInfo * > *list, unsigned int hash);  // no PC copy (in line in WorldTourStart)

    cStartGame();  // 0x008C3410 [vtable-ref]
    void PassOnModsToGame();  // 0x008C34A0 [file-fp]
    // GetRandomAvailableUnlockedCharacter(std::vector<RacerInfo*,std::allocator<RacerInfo*>>*, unsigned int);  // 0x008C3720
    // RemoveCharacterFromList(std::vector<RacerInfo*,std::allocator<RacerInfo*>>*, unsigned int) static;  // 0x008C37E0
    void QuickRaceStart();  // 0x008C3830
    void MiniGameStart();  // 0x008C3D50
    void MatchMakingStart();  // 0x008C40F0 [callers2]
    void TAStart();  // 0x008C43A0
    void GPStart();  // 0x008C4840
    void WorldTourStart();  // 0x008C4F10 [callers2]
    void PartyPlayStart();  // 0x008C5B50 [callers2]
};
