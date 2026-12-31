#pragma once
#include "SlResPtr.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlSceneRtti.h"
#include "SlSceneTask.h"

class SlMaterial2;
class SlMaterialBinding;
class SlRenderContext;
class SlSceneManager;
class SlVertexDeclaration;
namespace SlSimdMath { class SlVector4; }

class SlSceneDOFTask : public SlSceneTask
{
public:
	void SetTargets(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0062B790
	void DrawFullScreenQuad(SlRenderContext&, const SlResPtr<SlTexture>&);  // 0x0062BBA0
	void DoDownsample(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0062BE30
	void DoGaussianBlur(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0062C190
	void DoDofNearCoc(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0062C490
	void DoSmallBlur(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0062C7C0
	void DoCopy(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0062CE70
	void Init(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0062D890
	int Id() const;  // 0x0062D300
	int Is(unsigned int id);  // 0x0062D330
	static bool ms_bEnabled;  // 0x00BC6A00
	static bool ms_bFullResolution;  // 0x00BC6A01
	static bool ms_bTrackPosition;  // 0x00BC6A02
	static float ms_dofLerpBias[4];  // 0x00BC69E0
	static float ms_dofLerpScale[4];  // 0x00BC69F0
	static float ms_farDistances[2];  // 0x00BC69C8
	static float ms_farStrength;  // 0x00BC69C0
	static float ms_nearDistances[2];  // 0x00BC69D0
	static float ms_nearStrength;  // 0x00BC69C4
	static SlSimdMath::SlVector4 ms_positionToTrack;  // 0x00BC6A10
	float GaussianDistribution(float x, float y, float rho);
	void SetupViewport(const SlResPtr<SlTexture>&, SlViewport&);
	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }
	void GetSampleOffsetsGaussBlur5x5(unsigned int width, unsigned int height, float* offsets, float* weights, float multiplier);  // 0x0062B170
	static void SetDOFParams(bool enabled, float nearStart, float nearEnd, float farStart, float farEnd, float nearStrength, float farStrength, float lerpA,
		float lerpB, float lerpC, bool fullResolution, bool trackPosition, const SlSimdMath::SlVector4& position);  // 0x0062B3F0
	void SetShaderConstants(SlRenderContext& context);  // 0x0062B4D0
	void DoApplyDepthOfField(SlRenderContext& context);  // 0x0062CAC0
	void Process(SlRenderContext& context, SlSceneManager*);  // 0x0062D190
	SlSceneDOFTask();  // 0x0062D240
	void OnRefCount0();  // 0x0062D5A0

	SlResPtr<SlTexture> m_source; // +0x108
	SlResPtr<SlTexture> m_depth; // +0x10C
	SlResPtr<SlMaterial2> m_material; // +0x110
	SlResPtr<SlMaterialBinding> m_binding; // +0x114
	SlResPtr<SlVertexDeclaration> m_vertexDeclaration; // +0x118
	SlResPtr<SlTexture> m_downsampled; // +0x11C
	SlResPtr<SlTexture> m_blurred; // +0x120
	SlResPtr<SlTexture> m_nearCoc; // +0x124
	SlResPtr<SlTexture> m_output; // +0x128
};
