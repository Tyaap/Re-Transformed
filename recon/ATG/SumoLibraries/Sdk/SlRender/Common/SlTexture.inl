#pragma once
// Hand-written. SlTexture::Create (out of line at 0x00440DB0, defined in SlTexture.cpp) is inlined
// by its other callers on the PC: the description copied from the creation parameters, then the
// device side made. Files that make textures include this.
#include "SlTexture.h"

#include "SlRender/PcDx9/SlTexture_Platform.h"

class SlRenderContext;

inline void SlTexture::Create(SlRenderContext& context, const SlTextureCreationParams& params)
{
	m_width = params.m_width;
	m_height = params.m_height;
	m_depth = params.m_depth;
	m_arraySize = params.m_arraySize;
	m_format = params.m_format;
	m_cubeMap = params.m_cubeMap;
	m_platform.Create(context, &params);
}
