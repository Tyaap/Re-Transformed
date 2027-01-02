#pragma once
// Not in the original game: HDR output (<hdr> in the settings), with the Vulkan renderer on a screen whose HDR is on in Windows.
// The game then draws to a floating point picture in place of the back buffer: gamma 2.2 as ever, 1 the white of the HUD and
// menus, the scene's bright parts above it (SlSceneTonalBloomColourGradingTask). Just before the present a last step makes the
// back buffer's HDR10 or scRGB from it. Without HDR nothing here does anything. Render thread.

struct _D3DPRESENT_PARAMETERS_;
struct IDirect3D9;
struct IDirect3DDevice9;
struct IDirect3DSurface9;
class SlRenderContext;
class SlViewport;

// the <enabled> setting: off or automatic; SART_HDROUTPUT can ask for one kind (tests)
enum SlHdrOutput
{
	kSlHdr_Off,
	kSlHdr_Auto,
	kSlHdr_Hdr10,  // 10 bits, BT.2020, PQ (SMPTE ST 2084)
	kSlHdr_ScRgb,  // 16 bit floating point, BT.709, 1 is 80 nits
	kSlHdr_Count
};

class SlHdr
{
public:
	static unsigned int s_output;   // SlHdrOutput
	static unsigned int s_peak;     // the screen's brightest in nits; 0: what it reports
	static unsigned int s_white;    // the scene's white in nits
	static unsigned int s_hudWhite; // the HUD's and menus' white in nits

	static unsigned int s_used;     // the kind the back buffer has now: kSlHdr_Off, kSlHdr_Hdr10 or kSlHdr_ScRgb
	static float s_usedPeak;        // in nits
	static unsigned int s_statFrames;  // presented in HDR

	// whether the scene is drawn for it now, and whether it may be later (its pictures are made for both)
	static bool IsOn();
	static bool IsChosen();

	// the scene's white to the picture's units, and the peak in scene whites
	static float GetSceneScale();
	static float GetPeak();

	// before the device is made; before and after each reset of it (after: false when the reset has to be done again, without)
	static void Prepare(IDirect3D9* d3d);
	static void BeforeReset(IDirect3DDevice9* device, _D3DPRESENT_PARAMETERS_& params);
	static bool AfterReset(IDirect3DDevice9* device);
	// true when Windows' HDR, or the screen the window is on, has changed: the device wants a reset
	static bool HasChanged(IDirect3DDevice9* device);
	static void Release();

	// The surface the game draws to for a back buffer: the back buffer, or the picture (a reference given in exchange for one)
	static IDirect3DSurface9* TakeTarget(IDirect3DDevice9* device, IDirect3DSurface9* back);
	// what a capture reads: the picture with what is above white cut off, or the back buffer (a reference)
	static IDirect3DSurface9* GetCaptured(IDirect3DDevice9* device);
	// the scene in the view is done: what the HUD adds over it stays within its white, or the scene where that is brighter
	static void KeepScene(SlRenderContext& context, IDirect3DSurface9* output, const SlViewport& viewport);
	// the picture to the back buffer, just before the present
	static void Present(SlRenderContext& context);
};
