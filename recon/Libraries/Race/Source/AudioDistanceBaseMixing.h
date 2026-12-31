#pragma once
#include "MixingSound.h"
#include "SeCore/Common/Se_TDataArray.h"
#include "Libraries/Race/Source/RacingGame/eMixType.h"

class SeInstanceTransformNode;

class AudioDistanceBaseMixing
{
public:
	void DrawValues();  // 0x0080F200
	void Reset();  // 0x0080F710
	AudioDistanceBaseMixing();  // 0x0080F7A0
	~AudioDistanceBaseMixing();  // 0x0080F7D0
	void RemoveSound(SeInstanceTransformNode* node, void*, eMixType);  // 0x0080F830
	void AddSound(SeInstanceTransformNode* node, void* owner, eMixType type);  // 0x0080F980
	void Update(float);  // 0x0080FB90

	Se_TDataArray<MixingSound> m_sounds; // +0x0
	char m_unknown18[0x8];
	float m_nearestDistance[5]; // +0x20
	float m_wantedLevels[5]; // +0x34
	float m_currentLevels[5]; // +0x48
	float m_history[5][100]; // +0x5C
	unsigned int m_activeCount; // +0x82C
	int m_historyCount; // +0x830
	static int m_bDrawValues;  // 0x00C4E838
};
