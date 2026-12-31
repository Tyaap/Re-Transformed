#pragma once

class SumoUser;

class PartyManager
{
public:
	// SignInFlow's flow (Guessed: the enumerators): the party's sign in, the platform's for one user.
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

	static int SignInFlow(int flow, bool silent, void (*callback)(void*, int));  // 0x00703620
	static bool HasMemberPadTypeChanged(unsigned int pad);  // 0x007035B0
	static unsigned int CountMemberNum();  // 0x00702D80
	struct MemberData;  // the 0x2C byte member record (name guessed)
	static MemberData* GetEnabledMemberData(unsigned int pad);
	static bool IsMemberPadPresent(unsigned int pad);
	static bool ms_bInitialised;
	static int ms_masterMember;
	static unsigned char ms_padEnabled[4];
	static MemberData ms_memberData[4];
	static char DEFAULT_NAME[4][32];
	static int SignInErrorReport(int result, void (*callback)(void*, int));  // 0x00702CB0
	static unsigned char IsInitialised();  // 0x00702D50
	static unsigned char IsMemberEnabled(unsigned int pad);  // 0x00702D60
	static unsigned int GetPadIndexByCount(unsigned int count);  // 0x00702DC0
	static int GetMasterMember();  // 0x00702DF0
	static unsigned char GetOnlinePadMask();  // 0x00702E00
	static unsigned char GetPadMask();  // 0x00702EF0
	static int GetMemberPadType(unsigned int pad);  // 0x00702F30
	static int GetMemberCharacter(unsigned int pad);  // 0x00702F60
	static void SetMemberCharacter(unsigned int pad, int character);  // 0x00702F90
	static int GetMemberPartyPlayOfflineScore(unsigned int pad);  // 0x00702FC0
	static void SetMemberPartyPlayOfflineScore(unsigned int pad, unsigned int score);  // 0x00702FF0
	static void IncrementMemberPartyPlayOfflineScore(unsigned int pad, unsigned int score);  // 0x00703020
	static bool IsEveryoneSignedIn();  // 0x00703050
	static bool IsNetworkAvailableForUser(bool platformCheck, SumoUser* user);  // 0x00703130
	static void LoadMemberStrings();  // 0x007031A0
	static void Reset();  // 0x00703250
	static bool IsNetworkAvailableForAll(bool platformCheck);  // 0x00703290
	static bool IsNetworkAvailableForMaster(bool platformCheck);  // 0x007032E0
	static bool DisableMember(unsigned int pad);  // 0x00703300
	static void PopulateMemberName(unsigned int pad);  // 0x00703350
	static char* GetMemberName(unsigned int pad);  // 0x00703520
	static void UpdateMemberPadType(unsigned int pad);  // 0x00703560
	static bool EnableMember(unsigned int pad);  // 0x00703A10
	static void Initialise(unsigned int pad, unsigned int mask);  // 0x00703A90
	static void Shutdown();  // 0x00703BB0
};

int FrontEnd_PassThrough(int value);  // 0x00703240
