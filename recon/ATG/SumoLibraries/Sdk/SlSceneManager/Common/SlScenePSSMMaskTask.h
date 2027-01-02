#pragma once
#include "SlResPtr.h"
#include "SlSceneRef.h"
#include "SlSceneRtti.h"
#include "SlSceneTask.h"

class SlMaterial2;
class SlPrimitive;
class SlRenderContext;
class SlSceneManager;
class SlScenePSSMTask;
namespace SlSimdMath { class SlVector4; }

class SlScenePSSMMaskTask : public SlSceneTask
{
public:
	void SetTargets(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x00647480
	void SetupShadowConstantsAndMatrices(SlRenderContext&, const SlResPtr<SlTexture>&, SlSimdMath::SlMatrix4*, SlSimdMath::SlVector4*);  // 0x00644960
	void Init(SlRenderContext&, const SlSceneRef<SlScenePSSMTask>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x00649F30
	int Id() const;  // 0x00645010
	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }
	void SetupViewport(const SlResPtr<SlTexture>&, SlViewport&);
	SlScenePSSMMaskTask();  // 0x00644ED0
	int Is(unsigned int id);  // 0x00645040
	void OnRefCount0();  // 0x00645090
	// Not in the original: how far in units a shadow's edge is blurred to each side, the same in every split (the <shadowblur>
	// setting); 0 not at all
	static float s_blur;
	bool SetWorldBox(SlRenderContext& context, unsigned int split);  // not in the original
	void RenderSplits(SlRenderContext& context);  // 0x00645340
	void ReleaseHemiSphere();  // 0x00646F00
	~SlScenePSSMMaskTask();  // 0x00646FB0
	void ReleaseRenderTargetsForResize();  // 0x00647250
	void RenderSplits2(SlRenderContext& context);  // 0x00647F30
	void Process(SlRenderContext& context, SlSceneManager*);  // 0x00649EE0

	SlSceneRef<SlScenePSSMTask> m_shadowTask; // +0x108
	SlResPtr<SlMaterial2> m_shadowsMaterial; // +0x10C
	SlResPtr<SlMaterial2> m_downscaleMaterial; // +0x110
	SlResPtr<SlTexture> m_depth; // +0x114
	SlResPtr<SlTexture> m_altDepth; // +0x118
	SlResPtr<SlTexture> m_halfDepth; // +0x11C
	SlResPtr<SlTexture> m_pMaskTexture; // +0x120
	SlResPtr<SlTexture> m_halfColour; // +0x124
	SlResPtr<SlTexture> m_quarter; // +0x128
	SlResPtr<SlTexture> m_rotations; // +0x12C
	SlResPtr<SlPrimitive> m_hemiSphere; // +0x130
	SlResPtr<SlPrimitive> m_screenQuad; // +0x134
	float m_filterScale[4]; // +0x138
	float m_fade; // +0x148
	float m_softNear; // +0x14C
	float m_softFar; // +0x150
	float m_softness; // +0x154
	unsigned int m_mode; // +0x158
	SlResPtr<SlPrimitive> m_box;  // not in the original: a box of 2 x 2 x 2 round the origin, seen from inside
	void* m_pSelf; // +0x15C
	SlResPtr<SlTexture> m_normals; // not in the original: for SlRayTracedLighting
};
