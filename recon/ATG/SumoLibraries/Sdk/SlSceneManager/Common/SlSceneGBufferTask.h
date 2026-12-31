#pragma once
#include "SlResPtr.h"
#include "SlSceneRtti.h"
#include "SlSceneTask.h"

class SlMaterial2;
class SlMaterialBinding;
class SlPrimitive;
class SlRenderContext;
class SlSceneManager;
class SlSceneSortList;

class SlSceneGBufferTask : public SlSceneTask
{
public:
	void SetTargets(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&,
		const SlResPtr<SlTexture>&);  // 0x0063CFC0
	void Init(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&,
		const SlResPtr<SlTexture>&);  // 0x0063DC60
	int Id() const;  // 0x0063D7B0
	void ReleaseRenderTargetsForResize();  // 0x0063CD50
	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }
	void ClearGBuffer(SlRenderContext& context, const float* colour, unsigned int targets);  // 0x0063CBD0
	void Process(SlRenderContext& context, SlSceneManager* manager);  // 0x0063D2A0
	void ThreadProcess(SlRenderContext& context, SlSceneSortList* list, unsigned int);  // 0x0063D440
	SlSceneGBufferTask();  // 0x0063D6D0
	int Is(unsigned int id);  // 0x0063D7E0
	void OnRefCount0();  // 0x0063D9D0

	SlResPtr<SlTexture> m_buffer0; // +0x108
	SlResPtr<SlTexture> m_buffer1; // +0x10C
	SlResPtr<SlTexture> m_buffer2; // +0x110
	SlResPtr<SlTexture> m_buffer3; // +0x114
	SlResPtr<SlPrimitive> m_quad; // +0x118
	SlResPtr<SlMaterial2> m_clearMaterial; // +0x11C
	SlResPtr<SlMaterialBinding> m_binding; // +0x120
	SlSceneSortList* m_pSortList; // +0x124
	unsigned int m_128; // +0x128
	// not in the original: the size the view is upscaled to, 0 when it isn't (SeWindowNode sets it)
	unsigned int m_outputWidth;
	unsigned int m_outputHeight;
};
