#pragma once
// Hand-written: the scene task helper's request for one render target (CreateRenderTargets takes an array
// of them). Known from SlSceneTaskHelper_Platform::CreateRenderTargets, which reads three words
// per request (stride 0xC), and from the SSAO / tonal bloom tasks that fill them; a namespace as Types.h
// declares it. Guessed: the member names. Not verified against the running game.
namespace SlSceneTaskHelper
{
	class TextureCreationParams
	{
	public:
		unsigned int m_width;   // +0x0, name guessed
		unsigned int m_height;  // +0x4, name guessed
		unsigned int m_format;  // +0x8, name guessed
	};
}
