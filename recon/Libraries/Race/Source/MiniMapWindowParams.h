#pragma once
// MiniMap::MiniMapManager::m_windowParams: the mini map's render target size and the viewport inside it,
// set by MiniMapManager::Create from the setup's viewport size (all three the same) and read by the
// scene task's Create, which centres the viewport in the target.
struct MiniMapWindowParams
{
	unsigned int m_textureSize;     // +0x00 the square target's side
	unsigned int m_width;           // +0x04 the viewport's
	unsigned int m_height;          // +0x08
	float m_x;                      // +0x0C (0.0f; not read)
	float m_y;                      // +0x10 (0.0f; not read)
};

#ifdef __cplusplus
typedef char MiniMapWindowParams_SizeCheck[sizeof(MiniMapWindowParams) == 0x14 ? 1 : -1];
#endif
