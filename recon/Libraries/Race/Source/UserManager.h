#pragma once
#include "User.h"

class Worksheet;

class UserManager
{
public:
	UserManager();  // 0x006EA570
	~UserManager();  // 0x006EA5A0
	void Update();  // 0x006EA5C0
	::User * AddUser(unsigned int device);  // 0x006EA5F0
	void ResetStats(unsigned int count, Worksheet* sheet);  // 0x006EA670
	void UpdateProgression();  // 0x006EA720
	::User* GetMasterPadUser();  // 0x006EA770
	::User * GetUser(unsigned int device);  // 0x006EA7A0
	unsigned int InitStats(Worksheet** sheet);  // 0x006EA7B0
	void PauseStats(unsigned int pause);  // 0x006EA9D0

	::User m_users[4]; // +0x0
	unsigned int m_numUsers; // +0x2B40
	char m_unknown2B44[0x4]; // up to the class size 0x2B48
};
