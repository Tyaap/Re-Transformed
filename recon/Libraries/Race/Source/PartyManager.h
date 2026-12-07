#pragma once

class SumoUser;

class PartyManager
{
public:
    // SignInFlow's flow (the type name from the Wii U signature; Guessed: the enumerators): the party's sign in,
    // the platform's for one user.
    enum FlowFlag
    {
        kFlow_Party = 0,
        kFlow_Platform = 1
    };

    // Guessed: the names. SignInFlow's result: nothing to do, stopped (a dialog posted or no sign in possible),
    // the sign in UI shown.
    enum
    {
        kSignIn_None = 0,
        kSignIn_Stopped = 1,
        kSignIn_Started = 2
    };

    static int SignInFlow(int flow, bool silent, void (*callback)(void *, int));
    static bool HasMemberPadTypeChanged(unsigned int);
    static unsigned int CountMemberNum();
    struct MemberData;  // the 0x2C byte member record (name guessed)
    static MemberData* GetEnabledMemberData(unsigned int pad);
    static bool IsMemberPadPresent(unsigned int pad);
    static bool ms_bInitialised;
    static int ms_masterMember;
    static unsigned char ms_padEnabled[4];
    static MemberData ms_memberData[4];
    static char DEFAULT_NAME[4][0x20];
    static int SignInErrorReport(int, void*);  // 0x00702CB0
    static unsigned char IsInitialised();  // 0x00702D50
    static unsigned char IsMemberEnabled(unsigned int);  // 0x00702D60 [callgraph3]
    // CountMemberNum() static;  // 0x00702D80
    static unsigned int GetPadIndexByCount(unsigned int);  // 0x00702DC0 [callgraph3]
    static int GetMasterMember();  // 0x00702DF0
    static unsigned char GetOnlinePadMask();  // 0x00702E00
    static unsigned char GetPadMask();  // 0x00702EF0
    static int GetMemberPadType(unsigned int);  // 0x00702F30
    static int GetMemberCharacter(unsigned int);  // 0x00702F60 [callgraph3]
    static void SetMemberCharacter(unsigned int, int);  // 0x00702F90 [file-fp]
    static int GetMemberPartyPlayOfflineScore(unsigned int);  // 0x00702FC0 [callgraph2]
    static void SetMemberPartyPlayOfflineScore(unsigned int, unsigned int);  // 0x00702FF0
    static void IncrementMemberPartyPlayOfflineScore(unsigned int, unsigned int);  // 0x00703020
    static bool IsEveryoneSignedIn();  // 0x00703050
    static bool IsNetworkAvailableForUser(bool, SumoUser*);  // 0x00703130
    static void LoadMemberStrings();  // 0x007031A0
    static void Reset();  // 0x00703250
    static bool IsNetworkAvailableForAll(bool);  // 0x00703290
    static bool IsNetworkAvailableForMaster(bool);  // 0x007032E0 [callgraph3]
    static bool RemoveMember(unsigned int);  // 0x00703300
    static void UpdateMemberName(unsigned int);  // 0x00703350
    static char * GetMemberName(unsigned int);  // 0x00703520
    static void UpdateMemberPadType(unsigned int);  // 0x00703560
    // HasMemberPadTypeChanged(unsigned int) static;  // 0x007035B0
    // SignInFlow(FlowFlag, bool, void (void*, int)*) static;  // 0x00703620
    static bool AddMember(unsigned int);  // 0x00703A10
    static void Initialise(unsigned int, unsigned int);  // 0x00703A90
    static void Shutdown();  // 0x00703BB0
};

int FrontEnd_PassThrough(int value);  // 0x00703240
