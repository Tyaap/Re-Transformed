#pragma once
#include "SlCore/Common/SlColourf.h"
#include "SlResPtr.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlSceneRtti.h"
#include "SlSceneTask.h"

struct IDirect3DSurface9;

class SlMaterial2;
class SlMaterialBinding;
class SlRenderContext;
class SlSceneManager;
class SlVertexDeclaration;

// not in the original: how the scene's size goes with its view's on the screen
enum SlSceneSize : unsigned int
{
	kSlSceneSize_Upscaled,  // an upscaler makes the view's size from it
	kSlSceneSize_Screen,    // the view's, or smaller and stretched
	kSlSceneSize_Larger     // averaged down
};

class SlSceneTonalBloomColourGradingTask : public SlSceneTask
{
public:
	void SetTargets(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&,
		const SlResPtr<SlTexture>&);  // 0x0062F160
	void Init(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&,
		const SlResPtr<SlTexture>&);  // 0x006349A0
	// a rectangle in texels. Guessed: the member names.
	struct IntRect
	{
		int m_left; // +0x00
		int m_top; // +0x04
		int m_right; // +0x08
		int m_bottom; // +0x0C
	};
	void GetTextureCoords(const SlResPtr<SlTexture>&, const IntRect*, const SlResPtr<SlTexture>&, const IntRect*, float*);  // 0x0062E7E0
	void DrawFullScreenQuad(SlRenderContext&, const SlResPtr<SlTexture>&, const float*);  // 0x0062F730
	void FinalComposite(SlRenderContext&, unsigned int, const SlViewport&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&,
		float);  // 0x0062FAF0
	void Downsample4x4TextureFilter(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0062FF90
	void Downsample4x4Texture(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x006303A0
	void SampleLuminanceInitial(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x00630760
	void SampleLuminanceFinal(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x00630AA0
	void AdaptLuminance(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, float, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x00630E70
	void BrightPassFilter(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, float, const SlResPtr<SlTexture>&);  // 0x00631340
	void GaussBlur5x5Texture(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x00631720
	void Downsample2x2Texture(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x00631AA0
	void BloomTexture(SlRenderContext&, const SlResPtr<SlTexture>&, unsigned int, const SlResPtr<SlTexture>&, float, float);  // 0x00631DA0
	void BloomTextureWithLuminance(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, unsigned int, const SlResPtr<SlTexture>&, float, float);  // 0x00632140
	void FinalCompositeWithMotionBlur(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, float);  // 0x00632560
	void ApplyFXAA(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, unsigned int);  // 0x00632770
	void ResolveToTarget(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x00632CA0
	void SetColourGradeTexture(SlRenderContext&, const SlResPtr<SlTexture>&);  // 0x0062ECD0
	SlResPtr<SlTexture> GetColourGradeTexture(SlRenderContext&) const;  // 0x0062ED30
	void CreateReadbackSurfaces(SlRenderContext& context);  // 0x0062DC80
	void ReleaseReadbackSurfaces(SlRenderContext& context);  // 0x0062DCC0
	static int s_bMultiViewportLowQualityEnabled;  // 0x00BC6A3C
	// Not in the original: 1 (always, but for comparisons) dithers the final picture and keeps the bright parts in 16 bits
	static int s_dither;
	static float s_motionBlurLength;  // not in the original: the motion blur's length, 1 the original's
	void SetupViewport(const SlResPtr<SlTexture>&, SlViewport&);
	// not in the original: for an HDR screen (SlHdr.h)
	void KeepScene(SlRenderContext& context) const;
	static const SlResPtr<SlTexture>& GetEffectTarget(SlRenderContext& context, const SlResPtr<SlTexture>& target);
	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }
	void GetSampleOffsetsDownScale4x4(unsigned int width, unsigned int height, float* offsets);  // 0x0062DCF0
	void GetSampleOffsetsDownScale3x3(unsigned int width, unsigned int height, float* offsets);  // 0x0062DDE0
	float GaussianDistribution(float x, float y, float rho);  // 0x0062DEB0
	void GetSampleOffsetsDownScale2x2(unsigned int width, unsigned int height, float* offsets);  // 0x0062DF30
	void GetSampleOffsetsBloom(unsigned int width, unsigned int height, float angle, float* offsets, float* weights, float deviation, float multiplier);  // 0x0062DFE0
	void SetInverseToneMappingValue(SlRenderContext& context);  // 0x0062E640
	static float FilmicToneMap(float x, const SlColourf<0, 1, 2, 3>& curve, SlColourf<0, 1, 2, 3> toe);  // 0x0062E950
	void GetSampleOffsetsGaussBlur5x5(unsigned int width, unsigned int height, float* offsets, float* weights, float multiplier);  // 0x0062E9C0
	void ReleaseRenderTargetsForResize();  // 0x0062ED60
	void Process(SlRenderContext& context, SlSceneManager*);  // 0x00633070
	~SlSceneTonalBloomColourGradingTask();  // 0x006334F0
	int Id() const;  // 0x00633B40
	int Is(unsigned int id);  // 0x00633B70
	void OnRefCount0();  // 0x00633BE0
	SlSceneTonalBloomColourGradingTask();  // 0x006345E0

	unsigned int m_frameParity; // +0x108
	unsigned int m_adaptIndex; // +0x10C
	float m_key; // +0x110
	float m_exposure; // +0x114
	float m_brightThreshold; // +0x118
	float m_brightOffset; // +0x11C
	float m_bloomSettingA; // +0x120
	float m_bloomSettingB; // +0x124
	float m_adaptRate; // +0x128
	SlColourf<0, 1, 2, 3> m_lum; // +0x12C
	SlColourf<0, 1, 2, 3> m_curve; // +0x13C
	SlColourf<0, 1, 2, 3> m_toe; // +0x14C
	SlColourf<0, 1, 2, 3> m_filter; // +0x15C
	SlColourf<0, 1, 2, 3> m_motionBlurParams; // +0x16C
	int m_motionBlur; // +0x17C
	SlColourf<0, 1, 2, 3> m_colourBalance; // +0x180
	SlColourf<0, 1, 2, 3> m_colourOffset; // +0x190
	SlColourf<0, 1, 2, 3> m_grade; // +0x1A0
	SlResPtr<SlTexture> m_colourGrading; // +0x1B0
	SlResPtr<SlTexture> m_scene; // +0x1B4
	SlResPtr<SlTexture> m_depth; // +0x1B8
	SlResPtr<SlTexture> m_gBuffer2; // +0x1BC
	SlResPtr<SlTexture> m_quarter; // +0x1C0
	SlResPtr<SlTexture> m_brightPass; // +0x1C4
	SlResPtr<SlTexture> m_lum64; // +0x1C8
	SlResPtr<SlTexture> m_lum16; // +0x1CC
	SlResPtr<SlTexture> m_lum4; // +0x1D0
	SlResPtr<SlTexture> m_lum1; // +0x1D4
	SlResPtr<SlTexture> m_luminance; // +0x1D8
	SlResPtr<SlTexture> m_adapted[3]; // +0x1DC
	SlResPtr<SlTexture> m_brightBlur; // +0x1E8
	SlResPtr<SlTexture> m_bloom[2]; // +0x1EC
	SlResPtr<SlTexture> m_history[2]; // +0x1F4
	SlResPtr<SlTexture> m_composite[2]; // +0x1FC
	unsigned int m_204; // +0x204
	IDirect3DSurface9* m_surfaces[4]; // +0x208
	SlResPtr<SlMaterialBinding> m_noFxaaBinding; // +0x218
	SlResPtr<SlMaterial2> m_noFxaa; // +0x21C
	SlResPtr<SlTexture> m_texture220; // +0x220
	SlResPtr<SlTexture> m_texture224; // +0x224
	SlResPtr<SlTexture> m_texture228; // +0x228
	SlResPtr<SlTexture> m_texture22C; // +0x22C
	SlResPtr<SlMaterial2> m_downscale; // +0x230
	SlResPtr<SlMaterial2> m_post; // +0x234
	SlResPtr<SlMaterial2> m_fxaa; // +0x238
	SlResPtr<SlMaterial2> m_fxaa3; // +0x23C
	SlResPtr<SlMaterialBinding> m_downscaleBinding; // +0x240
	SlResPtr<SlMaterialBinding> m_postBinding; // +0x244
	SlResPtr<SlMaterialBinding> m_fxaaBinding; // +0x248
	SlResPtr<SlMaterialBinding> m_fxaa3Binding; // +0x24C
	SlResPtr<SlTexture> m_output; // +0x250
	SlResPtr<SlVertexDeclaration> m_declaration; // +0x254
	unsigned int m_width; // +0x258
	unsigned int m_height; // +0x25C
	int m_fxaaOn; // +0x260
	unsigned int m_fxaaVersion; // +0x264
	unsigned int m_fxaaSharpness; // +0x268
	float m_fxaaSubpixel; // +0x26C
	unsigned int m_unknown270; // +0x270
	char m_unknown274[0x4];
	void* m_pSelf; // +0x278
	bool m_hdr;  // not in the original: this frame is for an HDR screen
	// not in the original: the scene's size and the view's on the screen (SeWindowNode sets them before the targets); the
	// scene at that size, when it is larger or upscaled
	SlSceneSize m_sceneSize;
	unsigned int m_screenWidth;
	unsigned int m_screenHeight;
	SlResPtr<SlTexture> m_screenScene;
	SlResPtr<SlTexture> m_solidScene;  // the scene before smoke, trails, water and the like (SeWindowNode's copy), or 0
	SlResPtr<SlTexture> m_picture;     // a scene of another size without an upscaler: the finished picture, before it is made the screen's size
	unsigned int m_historyDrawn;       // the last frame was motion blurred, so the history holds it
};
