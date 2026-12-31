#pragma once
#include "AudioOcclusionTypes.h"

class AudioOcclusionManager
{
public:
	void Reset();  // 0x0080E9D0
	void RemoveSound(SeInstanceTransformNode* node, void*, int);  // 0x0080EA80
	AudioOcclusionManager();  // 0x0080EDE0
	~AudioOcclusionManager();  // 0x0080EE50
	void AddSound(SeInstanceTransformNode* node, void* sound, int flags);  // 0x0080EF00
	void Update(float);  // 0x0080F180

	static float sfOcclusionStrength;  // 0x00B978BC

	Se_TSortedDataArray<OcclusionSound> m_sounds; // +0x0
};
