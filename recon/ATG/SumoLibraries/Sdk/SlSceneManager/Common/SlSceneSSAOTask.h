#pragma once
#include "SlResPtr.h"
#include "SlSSAOSettings.h"
#include "SlSceneRtti.h"
#include "SlSceneTask.h"

class SlMaterial2;
class SlRenderContext;
class SlSceneManager;
class SlVertexDeclaration;

class SlSceneSSAOTask : public SlSceneTask
{
public:
	void SetTargets(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&,
		const SlResPtr<SlTexture>&);  // 0x0063EF10
	void CreateRenderTargets(SlRenderContext&, const SlResPtr<SlTexture>&);  // 0x0063EBE0
	static void AssignBoth(SlResPtr<SlTexture>&, SlResPtr<SlTexture>&);  // 0x0063EE40
	struct FloatRect
	{
		float m_u0;
		float m_v0;
		float m_u1;
		float m_v1;
	};
	void DrawFullScreenQuadOff(SlRenderContext&, const SlResPtr<SlTexture>&, const FloatRect*);  // 0x0063F0A0
	void DrawFullScreenQuad(SlRenderContext&, const SlResPtr<SlTexture>&, const FloatRect*);  // 0x0063F370
	void SSAOMultiply(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, unsigned int);  // 0x0063F640
	void SSAO2(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0063FF40
	void LinearDepth(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x00640A00
	void SSAOBlur(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x00641090
	void Init(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&,
		const SlResPtr<SlTexture>&);  // 0x006415B0
	int Id() const;  // 0x0063E560
	static int s_bMultiViewportLowQualityEnabled;  // 0x00BC6A78
	// Not in the original game: the quality ("ambientocclusion" 2 in settings.xml, SART_AMBIENTOCCLUSION). 0 is the
	// original's occlusion at half size with a 3x3 box blur; 1 makes it at full size and blurs it only across similar
	// depths; 2 ("ambientocclusion" 3) works it out from the horizons around each pixel instead, over a wider radius.
	static int s_quality;
	bool DrawPass(SlRenderContext&, unsigned int, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const float*);
	bool RenderHorizons(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);
	bool BlurDepthAware(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, bool traced);
	void SetupViewport(const SlResPtr<SlTexture>&, SlViewport&);
	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }
	void SSAOBlurWeightAndOffsets(unsigned int width, unsigned int height, float* out);  // 0x0063E380
	SlSceneSSAOTask();  // 0x0063E460
	int Is(unsigned int id);  // 0x0063E590
	void ReleaseRenderTargetsForResize();  // 0x0063E970
	void Finalise(SlRenderContext& context, unsigned int final);  // 0x006413D0
	void Process(SlRenderContext& context, SlSceneManager*);  // 0x00641400

	SlSSAOSettings m_settings; // +0x108
	int m_enabled; // +0x148
	int m_blurEnabled; // +0x14C
	int m_showOnly; // +0x150
	int m_postBlurGaussEnabled; // +0x154
	int m_available[3]; // +0x158
	SlResPtr<SlTexture> m_occlusion; // +0x164
	SlResPtr<SlTexture> m_unknown168; // +0x168
	SlResPtr<SlTexture> m_occlusionSpare; // +0x16C
	SlResPtr<SlTexture> m_unknown170; // +0x170
	SlResPtr<SlTexture> m_linearDepth; // +0x174
	SlResPtr<SlTexture> m_unknown178; // +0x178
	SlResPtr<SlTexture> m_noise; // +0x17C
	SlResPtr<SlTexture> m_source; // +0x180
	SlResPtr<SlTexture> m_output; // +0x184
	SlResPtr<SlTexture> m_depth; // +0x188
	SlResPtr<SlTexture> m_normals; // +0x18C
	SlResPtr<SlTexture> m_result; // +0x190
	SlResPtr<SlTexture> m_extra; // +0x194
	SlResPtr<SlMaterial2> m_downscaleMaterial; // +0x198
	SlResPtr<SlMaterial2> m_postMaterial; // +0x19C
	SlResPtr<SlMaterial2> m_material; // +0x1A0
	SlResPtr<SlVertexDeclaration> m_declaration; // +0x1A4
};
