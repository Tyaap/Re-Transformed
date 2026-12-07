#pragma once
#include "User.h"

class Worksheet;

class UserManager
{
public:
    UserManager();  // 0x006EA570
    ~UserManager();  // 0x006EA5A0
    void Update();  // 0x006EA5C0
    ::User * FindOrAddUser(unsigned int);  // 0x006EA5F0
    void ResetStats(unsigned int, Worksheet*);  // 0x006EA670
    void UpdateProgression();  // 0x006EA720 [file-fp]
    ::User* GetMasterPadUser();  // 0x006EA770 [callgraph2]
    ::User * GetOrAddUser(unsigned int);  // 0x006EA7A0
    unsigned int InitStats(Worksheet**);  // 0x006EA7B0
    void PauseStats(unsigned int);  // 0x006EA9D0

    ::User m_users[4]; // +0x0
    unsigned int m_numUsers; // +0x2B40
    char m_unknown2B44[0x4]; // up to the class size 0x2B48
};
