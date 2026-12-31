#pragma once
#include "AnimStateInfo.h"
#include <vector>

class ExcelData;
class RacerInfo;

class AnimationManager
{
public:
	AnimationManager();  // 0x007D3C90
	void Update();  // 0x0075B850 (empty body; called by World::Update)
	static bool m_bAnimDefsCreated;  // 0x00C4C708
	static sAnimStateInfo CreateAnimStateDefsFor(const char* sheetName, const char* extraName, ExcelData* database, const char* prefix);  // 0x007D3D10
	~AnimationManager();  // 0x007D4120
	sAnimStateInfo* GetAnimDefs(const char* type, const char* prefix);  // 0x007D4130
	static void CreateDatabaseEntry(int set, unsigned int racerHash, const char* type, const char* scenePath, const char* prefix);  // 0x007D45D0
	static void CreateCharacterAnimations(RacerInfo* info, ExcelData* database);  // 0x007D46A0

	int m_state; // +0x0
	int m_unknown4; // +0x4
	static std::vector<sAnimDatabaseEntry> m_AnimDatabase;  // 0x00C4C74C
	static sAnimStateInfo m_AnimStateInfo[9];  // 0x00C4C6C0
};
