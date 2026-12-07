#pragma once
// Hand-written: the render context (SlRenderContext) as the code reads it. The members are the ones
// recon code uses, gathered from the offset constants that were in SlModelLibrary.cpp,
// SlMaterial2.cpp, SlRenderState.cpp, SlRenderer_Platform.cpp, SlIndexStream_Platform.cpp,
// SeWindow_Platform.cpp and the scene tasks. Everything else is padding; the full size is not known.
// Guessed: the names (the matrices and frustums from what SlModelLibrary's setters store, the
// buffers from the constant buffers they fill). Not verified against the running game.
#include "SlRender/Common/SlConstantBuffer.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlRenderStateTypes.h"
#include "SlRender/Common/SlRenderTarget.h"
#include "SlSceneManager/Common/SlSamplerState.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <stddef.h>

namespace SlSimdMath { class SlVector4; }

struct IDirect3DDevice9;
struct IDirect3DPixelShader9;
struct IDirect3DVertexShader9;

// The device's D3DCAPS9, with the fields read so far (this header stays clear of d3d9.h).
struct SlDeviceCaps
{
	char m_unknown0[0x1C];
	unsigned int m_devCaps;                                 // +0x1C
	char m_unknown20[0x20];
	unsigned int m_textureFilterCaps;                       // +0x40
	unsigned int m_cubeTextureFilterCaps;                   // +0x44
	unsigned int m_volumeTextureFilterCaps;                 // +0x48
	char m_unknown4C[0x20];
	unsigned int m_maxAnisotropy;                           // +0x6C
	char m_unknown70[0xC0];
};
class SlConstantBuffer;
class SlMaterial2;
class SlTexture;
class SeWindowNode;

class ISlRenderBufferCB;
struct SlDisplayInitParams;

class SlRenderContext
{
public:
	// one entry of the render state stack (the values and masks of an SlRenderState)
	struct StateStackEntry
	{
		SlRenderStateBlock m_block;
		unsigned int m_masks[4];
	};

	SlRenderContext();                                      // 0x00442D30
	~SlRenderContext();                                     // 0x00440DF0
	// what a reset device has: the default of every state, no programs
	void ResetStateCache();                                 // 0x00448AE0
	void CreateDevice(const SlDisplayInitParams& display);    // 0x00442EA0

	IDirect3DDevice9* m_pDevice;                          // +0x000
	SlDeviceCaps m_caps;                                  // +0x004
	int m_deviceLost;                                       // +0x134 (the device is lost: streams are not locked, nothing presented)
	char m_unknown138[0x4];
	unsigned int m_frame;                                   // +0x13C (bit 0 selects the list of the queued buffers)
	ISlRenderBufferCB* m_pQueuedFirst[2];                 // +0x140 the buffers read this frame, by m_pNextQueued
	ISlRenderBufferCB* m_pQueuedLast[2];                  // +0x148
	IDirect3DPixelShader9* m_pPixelShader;                // +0x150 the programs set
	IDirect3DVertexShader9* m_pVertexShader;              // +0x154
	unsigned int m_renderStates[210];                       // +0x158 the last value set for each D3DRENDERSTATETYPE
	unsigned int m_samplerStates[8][14];                    // +0x4A0 the last value set for each stage and D3DSAMPLERSTATETYPE
	SlRenderTarget m_renderTarget;                        // +0x660 the targets set (released at shutdown)
	SlMaterial2* m_pMaterial;                             // +0x6C0 the material set
	SlConstantBuffer* m_boundBuffers[11];                 // +0x6C4 the buffer in each constant slot
	SlSimdMath::SlMatrix4 m_worldViewProjection;          // +0x6F0
	SlSimdMath::SlMatrix4 m_worldView;                    // +0x730
	SlSimdMath::SlMatrix4 m_world;                        // +0x770
	SlSimdMath::SlMatrix4 m_inverseView;                  // +0x7B0 (row 3: the view position)
	SlSimdMath::SlMatrix4 m_view;                         // +0x7F0
	SlSimdMath::SlMatrix4 m_projection;                   // +0x830
	SlSimdMath::SlMatrix4 m_viewProjection;               // +0x870
	SlSimdMath::SlMatrix4 m_wvpFrustum;                   // +0x8B0 (planes)
	SlSimdMath::SlMatrix4 m_vpFrustum;                    // +0x8F0 (planes)
	SlSimdMath::SlMatrix4 m_projectionFrustum;            // +0x930 (planes)
	SlSimdMath::SlVector4 m_fogParams;                    // +0x970 (z: the fog density)
	SlSimdMath::SlVector4 m_fogColour;                    // +0x980
	SlResPtr<SlConstantBuffer> m_buffers[8];           // +0x990 the library's buffers, by constant slot
	//   (4 world, 5 view, 6 lighting, 7 the fourth)
	float m_toneMapping;                                    // +0x9B0
	SlSimdMath::SlVector4 m_groundFog;                    // +0x9C0 (z: the height fog density)
	SeWindowNode* m_pWindow;                              // +0x9D0 the window being drawn (0: none)
	int m_viewport;                                         // +0x9D4 (-1: none)
	SlViewport m_viewports[16];                           // +0x9D8 the viewport stack
	unsigned int m_viewportDepth;                           // +0xB58 the current one's index
	unsigned int m_boundMask;                               // +0xB5C slots holding a buffer
	unsigned int m_vertexConstantsSet;                      // +0xB60 slots uploaded to the vertex shader
	unsigned int m_pixelConstantsSet;                       // +0xB64 slots uploaded to the pixel shader
	unsigned int m_vertexConstantSlots;                     // +0xB68 slots the vertex shader uses (cleared when the material is unset)
	unsigned int m_pixelConstantSlots;                      // +0xB6C slots the pixel shader uses (cleared when the material is unset)
	SlTexture* m_stageTextures[8];                        // +0xB70 the texture set in each stage (cleared when a frame is presented)
	SlSamplerWords m_samplerBits[8];                      // +0xB90 the sampler state set in each stage
	unsigned int m_lockedStages;                            // +0xBD0 stages given a texture by hand: materials leave them
	unsigned int m_materialStages;                          // +0xBD4 stages the material set uses
	unsigned int m_syncCount;                               // +0xBD8 the frames this context has synchronised
	unsigned int m_2dFlags;                                 // +0xBDC (bit 0: a 2D scene is open)
	StateStackEntry m_stateStack[32];                       // +0xBE0 the render state stack
	unsigned int m_stateDepth;                              // +0xFE0
};
