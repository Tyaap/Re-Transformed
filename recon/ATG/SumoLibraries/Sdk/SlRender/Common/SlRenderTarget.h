#pragma once
// The render target set, the viewport and the clear a scene task carries (SlSceneTask,
// types SlRenderTarget::ColourTargetInfo and SlViewport):
// - four colour targets of 0x10 bytes, each a counted texture first (the destructor releases
// each one's texture);
// - the depth texture (released by the task's destructor) with its flags, a full depth
// range (1.0) and the region drawn into (x, y, width, height);
// - the viewport: position and size (shorts), the depth range (floats) and the scissor rectangle
// (shorts), 0x18 bytes;
// - the clear: what to clear (0x3F everything), then the values (a colour and 1.0).
#include "SlTexture.h"
#include "SlCore/Common/SlColourf.h"
#include "SlSceneManager/Common/SlResPtr.h"

class SlTexture;

class SlRenderTarget
{
public:
	struct ColourTargetInfo
	{
		ColourTargetInfo();  // 0x00442C50 (its destructor is the texture pointer's release, 0x00442C70)

		SlResPtr<SlTexture> m_texture;
		unsigned int m_flags;
		unsigned int m_mipLevel; // +0x8 the surface level taken (0x00448490)
		unsigned int m_face; // +0xC the cube face taken (0x00448490)
	};

	SlRenderTarget() : m_depthFlags(0), m_depthValue(1.0f), m_stencilValue(0), m_rectX(0), m_rectY(0), m_rectWidth(0), m_rectHeight(0)
	{
	}

	ColourTargetInfo m_colour[4];
	SlResPtr<SlTexture> m_depth; // +0x40
	unsigned int m_depthFlags; // +0x44 (bit 2: the two values below are not compared)
	float m_depthValue; // +0x48
	unsigned char m_stencilValue; // +0x4C
	int m_rectX; // +0x50: the region drawn into (the shadow map tasks set a band per split)
	int m_rectY;
	int m_rectWidth;
	int m_rectHeight;
};

class SlViewport
{
public:
	SlViewport() : m_x(0), m_y(0), m_width(0), m_height(0), m_minZ(0.0f), m_maxZ(1.0f), m_scissorX(0), m_scissorY(0), m_scissorWidth(0), m_scissorHeight(0)
	{
	}

	SlViewport(unsigned short x, unsigned short y, unsigned short width, unsigned short height, float minZ, float maxZ,
		unsigned short scissorX, unsigned short scissorY, unsigned short scissorWidth, unsigned short scissorHeight)
		: m_x(x), m_y(y), m_width(width), m_height(height), m_minZ(minZ), m_maxZ(maxZ), m_scissorX(scissorX), m_scissorY(scissorY),
		m_scissorWidth(scissorWidth), m_scissorHeight(scissorHeight)
	{
	}

	unsigned short m_x;
	unsigned short m_y;
	unsigned short m_width;
	unsigned short m_height;
	float m_minZ;
	float m_maxZ;
	unsigned short m_scissorX;
	unsigned short m_scissorY;
	unsigned short m_scissorWidth;
	unsigned short m_scissorHeight;
};

// What an SlRenderTargetClear clears (m_flags). Guessed: the names.
enum
{
	kClear_ColourMask = 0xF,         // one bit per colour target
	kClear_Depth = 16,
	kClear_Stencil = 0x20
};

// SlRenderTarget::m_depthFlags: only IgnoreValues is read here. Guessed: the names.
enum
{
	kDepthFlag_ReadOnly = 1,       // the deferred lighting
	kDepthFlag_Write = 2,          // the G buffer and the shadow maps
	kDepthFlag_IgnoreValues = 4,   // the depth and stencil values are not compared
	kDepthFlag_StencilWrite = 0x10  // the shadow mask
};

class SlRenderTargetClear
{
public:
	SlRenderTargetClear() : m_flags(kClear_ColourMask | kClear_Depth | kClear_Stencil), m_colour(0.0f, 0.0f, 0.0f, 0.0f), m_depth(1.0f), m_stencil(0)
	{
	}

	unsigned int m_flags;
	SlColourf<2, 1, 0, 3> m_colour; // +0x4 (blue, green, red, alpha)
	float m_depth; // +0x14 the depth cleared to
	unsigned int m_stencil; // +0x18 the stencil value cleared to
};

void SePostFxTask_SetupViewportFromTex(const SlResPtr<SlTexture>* texture, SlViewport* viewport);  // 0x008F4110
