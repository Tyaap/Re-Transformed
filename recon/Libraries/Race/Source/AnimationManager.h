#pragma once
#include "AnimStateInfo.h"

class ExcelData;
class RacerInfo;

class AnimationManager
{
public:
	AnimationManager();  // 0x007D3C90
	void Update();  // 0x0075B850 (empty body; called by World::Update)
	static bool m_bAnimDefsCreated;  // 0x00C4C708
	static sAnimStateInfo CreateAnimStateDefsFor(const char*, const char*, ExcelData*, const char*);  // 0x007D3D10
	~AnimationManager();  // 0x007D4120
	sAnimStateInfo* GetAnimDefs(const char*, const char*);  // 0x007D4130
	static void CreateDatabaseEntry(int, unsigned int, const char*, const char*, const char*);  // 0x007D45D0
	static void CreateCharacterAnimations(RacerInfo*, ExcelData*);  // 0x007D46A0

	int m_state; // +0x0
	int m_unknown4; // +0x4
};
