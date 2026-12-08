#pragma once
// The scene task helper's request for one render target (CreateRenderTargets takes an array of them). Guessed: the
// member names.
namespace SlSceneTaskHelper
{
	class TextureCreationParams
	{
	public:
		unsigned int m_width; // +0x0, name guessed
		unsigned int m_height; // +0x4, name guessed
		unsigned int m_format; // +0x8, name guessed
	};
}
