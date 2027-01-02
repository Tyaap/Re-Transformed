#include "SlMaterialRegistration_Platform.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlMaterialBinding.h"
#include "SlRenderContext.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlVertexDeclaration_Platform.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlInterlocked.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SlRender/Common/SlShader.h"
#include "SlRender/Common/SlResourceCounter.h"
#include "SlRender/Common/SlTexture.h"
#include "SlTexture_Platform.h"
#include "SlSceneManager/Common/SlRayTracedLighting.h"
#include "SlSceneManager/Common/SlRayTracedShine.h"
#include "SlSceneManager/Common/SlScreenShine.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlSceneManager/Common/SlUpscaling.h"
#include "SlCore/Common/SlDebug.h"
#include <d3d9.h>

namespace
{
	// Fills one filter row (off, point, linear, anisotropic) from a device caps dword, using the bits at shift.
	void SetFilterRow(unsigned int* row, unsigned int caps, unsigned int shift)
	{
		row[0] = 0;
		row[1] = caps >> shift & 1;
		row[2] = (caps & 0x200u << (shift - 8)) != 0 ? 2 : row[1];
		row[3] = (caps & 0x400u << (shift - 8)) != 0 ? 3 : row[2];
	}

	void SetAnisotropy(unsigned int& level, unsigned int value, unsigned int maximum)
	{
		level = maximum >= value ? value : level;
	}

	enum
	{
		kSamplerRows2D = 0,
		kSamplerRowsCube = 2,
		kSamplerRowsVolume = 4
	};
}

unsigned int g_SlMaterialRegistration_Platform_anisotropy[8];  // 0x00E99064 the anisotropy levels
unsigned int g_SlMaterialRegistration_Platform_filters[6][4];  // 0x00E99088 the filters
unsigned int g_SlMaterialRegistration_Platform_anisotropySetting = 0;
unsigned int g_SlMaterialRegistration_Platform_forcedAnisotropy = 0;  // the setting as the device allows (0 off)

// the address modes by the sampler's address bits
extern const unsigned int ms_tTextureAddress[3] =
{
	D3DTADDRESS_WRAP, D3DTADDRESS_MIRROR, D3DTADDRESS_CLAMP
};  // 0x00A62004

// the anisotropy levels (by the sampler's anisotropy bits)
extern const unsigned int ms_tAnisoRatio[8] = { 1, 2, 4, 6, 8, 10, 12, 16 };  // 0x00A62010

// What the device can do decides the sampler states: each of a filter's four settings (off, point,
// linear, anisotropic) takes the best the device has up to it, and each anisotropy level takes the
// level if the device reaches it.
void SlRenderContext_SetupSamplerTables(SlRenderContext* context)
{
	SetFilterRow(g_SlMaterialRegistration_Platform_filters[0], context->m_caps.m_textureFilterCaps, 8);
	SetFilterRow(g_SlMaterialRegistration_Platform_filters[1], context->m_caps.m_textureFilterCaps, 24);
	SetFilterRow(g_SlMaterialRegistration_Platform_filters[2], context->m_caps.m_cubeTextureFilterCaps, 8);
	SetFilterRow(g_SlMaterialRegistration_Platform_filters[3], context->m_caps.m_cubeTextureFilterCaps, 24);
	SetFilterRow(g_SlMaterialRegistration_Platform_filters[4], context->m_caps.m_volumeTextureFilterCaps, 8);
	SetFilterRow(g_SlMaterialRegistration_Platform_filters[5], context->m_caps.m_volumeTextureFilterCaps, 24);
	g_SlMaterialRegistration_Platform_anisotropy[0] = 1;
	SetAnisotropy(g_SlMaterialRegistration_Platform_anisotropy[1], 2, context->m_caps.m_maxAnisotropy);
	SetAnisotropy(g_SlMaterialRegistration_Platform_anisotropy[2], 4, context->m_caps.m_maxAnisotropy);
	SetAnisotropy(g_SlMaterialRegistration_Platform_anisotropy[3], 6, context->m_caps.m_maxAnisotropy);
	SetAnisotropy(g_SlMaterialRegistration_Platform_anisotropy[4], 8, context->m_caps.m_maxAnisotropy);
	SetAnisotropy(g_SlMaterialRegistration_Platform_anisotropy[5], 10, context->m_caps.m_maxAnisotropy);
	SetAnisotropy(g_SlMaterialRegistration_Platform_anisotropy[6], 12, context->m_caps.m_maxAnisotropy);
	SetAnisotropy(g_SlMaterialRegistration_Platform_anisotropy[7], 16, context->m_caps.m_maxAnisotropy);
	// not in the original: <graphics><texturefilter>, only where the device filters 2D textures anisotropically
	const unsigned int setting = g_SlMaterialRegistration_Platform_anisotropySetting;
	const unsigned int maximum = context->m_caps.m_maxAnisotropy;
	g_SlMaterialRegistration_Platform_forcedAnisotropy = setting < 2 || g_SlMaterialRegistration_Platform_filters[0][3] != 3 ? 0u :
		(setting < maximum ? setting : maximum);
}

// A material binding's vertex declarations: each made on the device when the
// binding registers, its device object released when it goes.
void SlMaterialBinding_PlatformUnregister(SlMaterialBinding* binding)
{
	InterlockedDecrement(&g_SlMaterialBindingCounter.m_count);
	for (unsigned int i = 0; i < binding->m_declarationCount; ++i)
	{
		SlVertexDeclaration* const declaration = binding->m_declarations[i].Get();
		InterlockedDecrement(&g_SlVertexDeclarationCounter.m_count);
		if (declaration->m_platform.m_pDeclaration != 0)
		{
			declaration->m_platform.m_pDeclaration->Release();
			declaration->m_platform.m_pDeclaration = 0;
		}
	}
}

void __stdcall SlMaterialBinding_PlatformRegister(SlMaterialBinding* binding, SlRenderContext* context)
{
	InterlockedIncrement(&g_SlMaterialBindingCounter.m_count);
	for (unsigned int i = 0; i < binding->m_declarationCount; ++i)
	{
		SlVertexDeclaration* const declaration = binding->m_declarations[i].Get();
		InterlockedIncrement(&g_SlVertexDeclarationCounter.m_count);
		declaration->m_platform.Commit(*context);
	}
}

void SlShader_Register(SlRenderContext* context, SlShader* shader)
{
	for (unsigned int i = 0; i < shader->m_vertexProgramCount; ++i)
	{
		SlShaderProgram* const program = &shader->m_pVertexPrograms[i];
		if (program->m_codeSize == 0 && program->m_sourceSize == 0)
		{
			SlDebugPrintf(SlDebugLevel_Error, "Shader Vertex Program %02i is empty. Did shader compile? Shader name: %s  ( hash: %08x )", i, shader->m_pName, shader->m_nameHash);
		}
		else
		{
			context->m_pDevice->CreateVertexShader(program->m_pProgram->m_pCode, &program->m_pVertexShader);
		}
	}
	for (unsigned int i = 0; i < shader->m_pixelProgramCount; ++i)
	{
		SlShaderProgram* const program = &shader->m_pPixelPrograms[i];
		if (program->m_codeSize == 0 && program->m_sourceSize == 0)
		{
			SlDebugPrintf(SlDebugLevel_Error, "Shader Fragment Program %02i is empty. Did shader compile? Shader name: %s  ( hash: %08x )", i, shader->m_pName, shader->m_nameHash);
		}
		else
		{
			// (not in the original: what shines may write down what its reflection needs, too)
			std::vector<DWORD> changed;
			if ((SlRayTracedLighting::s_reflections < 2 && SlScreenShine::s_enabled == 0) || !SlRayTracedShine_Change(program->m_pProgram->m_pCode, changed) ||
				context->m_pDevice->CreatePixelShader(changed.data(), &program->m_pPixelShader) != D3D_OK)
			{
				context->m_pDevice->CreatePixelShader(program->m_pProgram->m_pCode, &program->m_pPixelShader);
			}
		}
	}
}

// the programs' device shaders released
void SlShader_UnRegister(SlShader* shader)
{
	for (unsigned int i = 0; i < shader->m_vertexProgramCount; ++i)
	{
		SlShaderProgram* const program = &shader->m_pVertexPrograms[i];
		if (program->m_codeSize != 0 || program->m_sourceSize != 0)
		{
			if (program->m_pVertexShader != 0)
			{
				program->m_pVertexShader->Release();
				program->m_pVertexShader = 0;
			}
		}
	}
	for (unsigned int i = 0; i < shader->m_pixelProgramCount; ++i)
	{
		SlShaderProgram* const program = &shader->m_pPixelPrograms[i];
		if (program->m_codeSize != 0 || program->m_sourceSize != 0)
		{
			if (program->m_pPixelShader != 0)
			{
				program->m_pPixelShader->Release();
				program->m_pPixelShader = 0;
			}
		}
	}
}

// Sets a stage's texture and those sampler states whose bits changed, through a cache of what the
// device was last told. The filter tables have a row pair for each kind of texture.
void SlSampler_Platform_Set(SlRenderContext& context, int stage, const SlSamplerStateBlock* words, const SlResPtr<SlTexture>& texture)
{
	SlTexture* const current = texture.Get();
	const bool bound = current != 0;
	int minRow = kSamplerRows2D;
	int magRow = kSamplerRows2D + 1;
	if (bound)
	{
		if (current->m_cubeMap != 0)
		{
			minRow = kSamplerRowsCube;
			magRow = kSamplerRowsCube + 1;
		}
		else if (current->m_depth > 1)
		{
			minRow = kSamplerRowsVolume;
			magRow = kSamplerRowsVolume + 1;
		}
	}
	if (context.m_stageTextures[stage] != current)
	{
		context.m_pDevice->SetTexture(stage, bound ? current->m_platform.m_pTexture : 0);
		context.m_stageTextures[stage] = texture.Get();
	}
	const unsigned int changed = context.m_samplerBits[stage].m_values[0] ^ words->m_values[0];
	if (changed != 0)
	{
		if ((changed & SlSamplerMask_AddressU) != 0)
		{
			const unsigned int value = ms_tTextureAddress[words->m_bits.m_addressU];
			if (context.m_samplerStates[stage][D3DSAMP_ADDRESSU] != value)
			{
				context.m_samplerStates[stage][D3DSAMP_ADDRESSU] = value;
				context.m_pDevice->SetSamplerState(stage, D3DSAMP_ADDRESSU, value);
			}
		}
		if ((changed & SlSamplerMask_AddressV) != 0)
		{
			const unsigned int value = ms_tTextureAddress[words->m_bits.m_addressV];
			if (context.m_samplerStates[stage][D3DSAMP_ADDRESSV] != value)
			{
				context.m_samplerStates[stage][D3DSAMP_ADDRESSV] = value;
				context.m_pDevice->SetSamplerState(stage, D3DSAMP_ADDRESSV, value);
			}
		}
		if ((changed & SlSamplerMask_AddressW) != 0)
		{
			const unsigned int value = ms_tTextureAddress[words->m_bits.m_addressW];
			if (context.m_samplerStates[stage][D3DSAMP_ADDRESSW] != value)
			{
				context.m_samplerStates[stage][D3DSAMP_ADDRESSW] = value;
				context.m_pDevice->SetSamplerState(stage, D3DSAMP_ADDRESSW, value);
			}
		}
		if ((changed & SlSamplerMask_MagFilter) != 0)
		{
			const unsigned int value = g_SlMaterialRegistration_Platform_filters[magRow][words->m_bits.m_magFilter];
			if (context.m_samplerStates[stage][D3DSAMP_MAGFILTER] != value)
			{
				context.m_samplerStates[stage][D3DSAMP_MAGFILTER] = value;
				context.m_pDevice->SetSamplerState(stage, D3DSAMP_MAGFILTER, value);
			}
		}
		if ((changed & SlSamplerMask_MinFilter) != 0 && g_SlMaterialRegistration_Platform_forcedAnisotropy == 0)
		{
			const unsigned int value = g_SlMaterialRegistration_Platform_filters[minRow][words->m_bits.m_minFilter];
			if (context.m_samplerStates[stage][D3DSAMP_MINFILTER] != value)
			{
				context.m_samplerStates[stage][D3DSAMP_MINFILTER] = value;
				context.m_pDevice->SetSamplerState(stage, D3DSAMP_MINFILTER, value);
			}
		}
		if ((changed & SlSamplerMask_MipFilter) != 0)
		{
			const unsigned int value = g_SlMaterialRegistration_Platform_filters[minRow][words->m_bits.m_mipFilter];
			if (context.m_samplerStates[stage][D3DSAMP_MIPFILTER] != value)
			{
				context.m_samplerStates[stage][D3DSAMP_MIPFILTER] = value;
				context.m_pDevice->SetSamplerState(stage, D3DSAMP_MIPFILTER, value);
			}
		}
		if ((changed & SlSamplerMask_MaxAnisotropy) != 0 && g_SlMaterialRegistration_Platform_forcedAnisotropy == 0)
		{
			const unsigned int value = g_SlMaterialRegistration_Platform_anisotropy[words->m_bits.m_maxAnisotropy];
			if (context.m_samplerStates[stage][D3DSAMP_MAXANISOTROPY] != value)
			{
				context.m_samplerStates[stage][D3DSAMP_MAXANISOTROPY] = value;
				context.m_pDevice->SetSamplerState(stage, D3DSAMP_MAXANISOTROPY, value);
			}
		}
		if ((changed & SlSamplerMask_Srgb) != 0)
		{
			const unsigned int value = words->m_bits.m_srgb;
			if (context.m_samplerStates[stage][D3DSAMP_SRGBTEXTURE] != value)
			{
				context.m_samplerStates[stage][D3DSAMP_SRGBTEXTURE] = value;
				context.m_pDevice->SetSamplerState(stage, D3DSAMP_SRGBTEXTURE, value);
			}
		}
	}
	const unsigned int forced = g_SlMaterialRegistration_Platform_forcedAnisotropy;
	if (forced != 0)
	{
		// not in the original: <graphics><texturefilter>. The states depend on the texture as well as the sampler's bits, so
		// they are worked out on every call (the device told only of a change)
		unsigned int minFilter = g_SlMaterialRegistration_Platform_filters[minRow][words->m_bits.m_minFilter];
		unsigned int anisotropy = g_SlMaterialRegistration_Platform_anisotropy[words->m_bits.m_maxAnisotropy];
		if (minRow == kSamplerRows2D && words->m_bits.m_minFilter >= SlTextureFilter_Linear && bound
			&& SlTexture_IsDetailImage(current->m_platform.m_pImage))
		{
			minFilter = D3DTEXF_ANISOTROPIC;
			anisotropy = anisotropy > forced ? anisotropy : forced;
		}
		if (context.m_samplerStates[stage][D3DSAMP_MINFILTER] != minFilter)
		{
			context.m_samplerStates[stage][D3DSAMP_MINFILTER] = minFilter;
			context.m_pDevice->SetSamplerState(stage, D3DSAMP_MINFILTER, minFilter);
		}
		if (context.m_samplerStates[stage][D3DSAMP_MAXANISOTROPY] != anisotropy)
		{
			context.m_samplerStates[stage][D3DSAMP_MAXANISOTROPY] = anisotropy;
			context.m_pDevice->SetSamplerState(stage, D3DSAMP_MAXANISOTROPY, anisotropy);
		}
	}
	{
		// (not in the original: an upscaled view's, which can change while the sampler's own doesn't)
		const unsigned int value = words->m_values[1] != 0 ? words->m_values[1] : SlUpscaling::s_mipBias;
		if (context.m_samplerStates[stage][D3DSAMP_MIPMAPLODBIAS] != value)
		{
			context.m_samplerStates[stage][D3DSAMP_MIPMAPLODBIAS] = value;
			context.m_pDevice->SetSamplerState(stage, D3DSAMP_MIPMAPLODBIAS, value);
		}
	}
	context.m_samplerBits[stage].m_values[0] = words->m_values[0];
	context.m_samplerBits[stage].m_values[1] = words->m_values[1];
}
