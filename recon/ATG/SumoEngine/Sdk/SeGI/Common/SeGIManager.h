#pragma once
#include "SeCore/Common/SeTRefCountedPointerArray.h"
#include "SlMaths/Common/SlVector4.h"
#include "SeGiTypes.h"
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeGiInstanceVolume;
class SeMenu;
namespace SlSimdMath { class SlVector4; }

class SeGIManager : public SeManagerBase
{
public:
	SE_RTTI* GetSE_RTTI() const;  // 0x00510E10
	SeManagerBase* GetManager() const;  // 0x00510E20
	int GetManagerListVisible();  // 0x00510E40
	unsigned int GetMetaFileSerialise() const;  // 0x00510E50
	void SetMetaFileSerialise(unsigned int serialise);  // 0x00510E60
	~SeGIManager();  // 0x005114A0
	void AddVolume(SeGiInstanceVolume* volume);
	void RemoveVolume(SeGiInstanceVolume* volume);
	int GetLighting(const SlSimdMath::SlVector4& position, SeGiLightingCell& lighting);
	int GetInterpolatedLighting(const SlSimdMath::SlVector4& position, SeGiLightingCell& lighting);
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00E9B640
	static SeGIManager* ms_pSE_RTTI_SINGLETON;  // 0x00E9A3C8
	void OnRender();  // 0x0075B850 (vtable slot 18)
	int OnOpen();  // 0x0052CCC0 (vtable slot 59)
	void OnDeleteObjects();  // 0x0075B850 (vtable slot 62)
	void OnClose();  // 0x0075B850 (vtable slot 63)
	SeGIManager();  // 0x00510DC0
	void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x005114E0

	Se_TRefCountPtrArray<SeNodeBase> m_volumes; // +0xD0
	char m_unknownDC[0x4]; // up to the class size 0xE0
};
