#pragma once
#include "WaterWaveTypes.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class Water13SurfaceWavesDefNode : public SeDefinitionNode
{
public:
	SE_RTTI* GetSE_RTTI() const;  // 0x00456010
	SeManagerBase* GetManager() const;  // 0x00456020
	int GetManagerListVisible();  // 0x00456040
	unsigned int GetMetaFileSerialise() const;  // 0x00456050
	void SetMetaFileSerialise(unsigned int serialise);  // 0x00456060
	void UpdateDefintion();  // 0x004573C0
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00EBC488
	Water13SurfaceWavesDefNode();  // 0x00456070
	~Water13SurfaceWavesDefNode();  // 0x00456120
	void OnRegisterAttributes(SeAttribute* attributes, SeMenu*);  // 0x00456170
	int OnPostLoadResolve();  // 0x004573A0

	Water13WaveSource m_sources[4]; // +0x80
	Water13SurfaceWaves::Definition m_waves; // +0xE0
	char m_unknown13C[0x4];
	unsigned int m_version; // +0x140
	char m_unknown144[0xC]; // up to the class size 0x150
};
