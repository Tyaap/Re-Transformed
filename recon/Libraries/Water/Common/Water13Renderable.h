#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "WaterTrailTypes.h"
#include "WaterSimulationBatch.h"
#include "ShaderDefinitionBase.h"
#include "Water13Quad.h"

class Water13Splash;

class Water13Renderable : public SlResourceHeader
{
public:
	// m_debugFlags. Guessed: the names.
	enum
	{
		kDebug_Wireframe = 1,
		kDebug_NoMorph = 2
	};

	static void OnDestroyStaticData(SlRenderContext& context, void* data);  // 0x00461B20
	void OnUnRegister(void*);  // 0x00461B70
	void OnScheduledForDelete();  // 0x00461B60
	void BakeLights(const SlSimdMath::SlMatrix4& world);  // 0x00468B60
	int CheckVersion() const;  // 0x00461A40
	static unsigned int Register(void* data, unsigned int, void*, unsigned int, void*);  // 0x00461A80
	static unsigned int UnRegister(void* data, unsigned int, void*, unsigned int, void*);  // 0x00461AD0
	static void OnCreateStaticData(SlRenderContext& context, void* data);  // 0x00461B10
	void OnRegister(void*);  // 0x00461B30
	void UpdateFill(void* data);  // 0x00461B80
	void OnAddSplash(void* data);  // 0x00461BB0
	void OnRemoveSplash(void* data);  // 0x00461BC0
	void OnDestroySplashes(SlRenderContext&, void*);  // 0x00461C10

	int m_version; // +0xC
	float m_bounds[8]; // +0x10
	float m_fillTop[4]; // +0x30
	float m_fillInvSlope[4]; // +0x40
	unsigned int m_cellCount; // +0x50
	unsigned int m_quadCount; // +0x54
	Water13GridCell* m_pCells; // +0x58
	Water13QuadPatch* m_pPatches; // +0x5C
	unsigned int m_debugFlags; // +0x60
	Water13Splash* m_pSplash; // +0x64
	SePtr<ShaderDefinitionBaseNode> m_shader; // +0x68
	WaterSimulationBatch m_batch; // +0x70
	unsigned int m_sortDepth; // +0x84
};
