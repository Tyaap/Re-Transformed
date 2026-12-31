#pragma once
#include "SlPvsTypes.h"
#include "SlMaths/Common/SlMatrix4.h"

namespace SlSimdMath { class SlVector4; }

class SlPvsData
{
public:
	int GetPvsVolume(const SlSimdMath::SlVector4& point) const;  // 0x00426170

	unsigned int m_nameHash; // +0x0
	const char* m_pName; // +0x4
	volatile long m_refCount; // +0x8
	const SlPvsTreeNode* m_pTree; // +0xC
	unsigned int m_volumeCount; // +0x10 the transforms at +0x14
	const SlSimdMath::SlMatrix4* m_pVolumeTransforms; // +0x14
	int m_visibilityOff; // +0x18
	unsigned int m_objectCount; // +0x1C the transforms at +0x20; an object has a bit per volume
	const SlSimdMath::SlMatrix4* m_pObjectTransforms; // +0x20
	unsigned int m_wordsPerVolume; // +0x24
	unsigned int* m_pVisibilityBits; // +0x28
};
