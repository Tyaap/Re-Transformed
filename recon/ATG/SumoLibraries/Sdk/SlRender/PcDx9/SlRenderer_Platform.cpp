// SlRenderer_Platform has no data: all its functions are static. The render target, clear and
// viewport types are SlRenderTarget.h's, the context SlRenderContext.h's; the device calls are
// IDirect3DDevice9's (Clear, SetViewport, SetRenderState, SetScissorRect).
// Descriptive guesses: SlRenderTarget_Equal (name), ClearRenderTargetWithPoly, SlColourToD3DColor,
// the k* constants, and all locals and parameter names.
#include "SlRenderer_Platform.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRenderStateManager_Platform.h"
#include "SlCore/Common/SlColourf.h"
#include "SlRenderContext.h"
#include "SlRender/Common/SlRenderTarget.h"
#include "SlRender/Common/SlTempPrimitive.h"
#include "SlRender/Common/SlRenderEventCallback.h"
#include "SlRender/Common/SlRendererStatics.h"
#include "SlRender/Common/SlRenderer.h"   // the clear quad's material and declaration (statics of SlRenderer)
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlMaterialRegistration.h"
#include "SlRender/Common/SlDefaultTextureEntry.h"
#include "SlRender/Common/SlResourceCounter.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include <d3d9.h>

namespace
{
	const unsigned int kFirstPolyClearFormat = 11;
	const unsigned int kLastPolyClearFormat = 17;

	struct ClearVertex
	{
		float m_x;
		float m_y;
		float m_z;
		SlColourfRGBA m_colour;
	};
}

unsigned int SlRenderer_Platform::ms_iRenderTargetSize[2];  // 0x00E9A908 the width and height of the render target set
SlResourceCounter g_SlTempPrimitiveCounter("SlTempPrimitive");  // 0x00EBFFDC

// the built-in texture (missingtexture.texture): its description and data
unsigned int missingtexture_texture_cpu_size = 0x180;  // 0x00B18530
unsigned int missingtexture_texture_gpu_size = 0xC00;  // 0x00B18534

unsigned char missingtexture_texture_cpu_data[384] =
{
	#include "missingtexture_cpu.inl"
};  // 0x00B18538

// The clear polygon: a full screen quad of the clear colour at the clear depth.
void SlRenderer_ExecuteTempClearPrimitive(SlRenderContext& context, const SlRenderTargetClear& clear)
{
	SlTempPrimitiveCreationParams params;
	params.m_vertexCount = 4;
	params.m_indexCount = 6;
	params.m_material = SlRenderer::ms_pClearMaterial;
	params.m_declaration = SlRenderer::ms_pClearVertexDeclaration;
	SlTempPrimitive primitive;
	primitive.Create(context, params);
	SlColourfRGBA colour;
	colour[0] = clear.m_colour[2];
	colour[1] = clear.m_colour[1];
	colour[2] = clear.m_colour[0];
	colour[3] = clear.m_colour[3];
	const float depth = clear.m_depth;
	ClearVertex* const vertices = static_cast<ClearVertex*>(primitive.m_platform.m_pVertices);
	unsigned short* const indices = static_cast<unsigned short*>(primitive.m_platform.m_pIndices);
	vertices[0].m_x = -1.0f;
	vertices[0].m_y = -1.0f;
	vertices[0].m_z = depth;
	vertices[0].m_colour[0] = colour[0];
	vertices[0].m_colour[1] = colour[1];
	vertices[0].m_colour[2] = colour[2];
	vertices[0].m_colour[3] = colour[3];
	vertices[1].m_x = 1.0f;
	vertices[1].m_y = -1.0f;
	vertices[1].m_z = depth;
	vertices[1].m_colour[0] = colour[0];
	vertices[1].m_colour[1] = colour[1];
	vertices[1].m_colour[2] = colour[2];
	vertices[1].m_colour[3] = colour[3];
	vertices[2].m_x = -1.0f;
	vertices[2].m_y = 1.0f;
	vertices[2].m_z = depth;
	vertices[2].m_colour[0] = colour[0];
	vertices[2].m_colour[1] = colour[1];
	vertices[2].m_colour[2] = colour[2];
	vertices[2].m_colour[3] = colour[3];
	vertices[3].m_x = 1.0f;
	vertices[3].m_y = 1.0f;
	vertices[3].m_z = depth;
	vertices[3].m_colour[0] = colour[0];
	vertices[3].m_colour[1] = colour[1];
	vertices[3].m_colour[2] = colour[2];
	vertices[3].m_colour[3] = colour[3];
	indices[0] = 0;
	indices[1] = 1;
	indices[2] = 2;
	indices[3] = 1;
	indices[4] = 2;
	indices[5] = 3;
	primitive.m_platform.End(context);
}

// Pushes a render state with no depth and no culling, always passing the alpha test; draws the
// polygon and restores the state.
void ClearRenderTargetWithPoly(SlRenderContext& context, const SlRenderTargetClear& clear)
{
	SlRenderState state;
	state.m_bits.m_depthEnable = 0;
	state.m_bits2.m_depthEnable = 0;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_bits.m_cullEnable = 0;
	state.m_bits2.m_cullEnable = 0;
	state.m_bits.m_alphaFunc = SlCompareFunc_Always;
	state.m_bits2.m_alphaFunc = 0;
	state.m_masks[1] = SlRenderStateMask1_AlphaFunc;
	state.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullEnable;
	SlRenderStateManager::PushState(context, state, 1);
	SlRenderer_ExecuteTempClearPrimitive(context, clear);
	if (context.m_stateDepth != 0)
	{
		--context.m_stateDepth;
	}
	SlRenderStateManager_Platform::SetState(context, context.m_stateStack[context.m_stateDepth].m_block, 0);
}

// Four floats scaled to 0..255 and packed into one dword, first float in the low byte.
unsigned int SlColourToD3DColor(const float* colour)
{
	int red = static_cast<int>(colour[0] * 255.0);
	int green = static_cast<int>(colour[1] * 255.0);
	int blue = static_cast<int>(colour[2] * 255.0);
	int alpha = static_cast<int>(colour[3] * 255.0);
	if (red < 0)
	{
		red = 0;
	}
	else if (red > 0xFF)
	{
		red = 0xFF;
	}
	if (green < 0)
	{
		green = 0;
	}
	else if (green > 0xFF)
	{
		green = 0xFF;
	}
	if (blue < 0)
	{
		blue = 0;
	}
	else if (blue > 0xFF)
	{
		blue = 0xFF;
	}
	if (alpha < 0)
	{
		alpha = 0;
	}
	else if (alpha > 0xFF)
	{
		alpha = 0xFF;
	}
	union
	{
		unsigned char m_channels[4];
		unsigned int m_packed;
	} packed;
	packed.m_channels[0] = static_cast<unsigned char>(red);
	packed.m_channels[1] = static_cast<unsigned char>(green);
	packed.m_channels[2] = static_cast<unsigned char>(blue);
	packed.m_channels[3] = static_cast<unsigned char>(alpha);
	return packed.m_packed;
}

int SlRenderTarget_Equal(const SlRenderTarget& a, const SlRenderTarget& b)
{
	if (a.m_depth.Get() != b.m_depth.Get())
	{
		return 0;
	}
	if (b.m_depth.Get() != 0)
	{
		if ((b.m_depthFlags & kDepthFlag_IgnoreValues) == 0)
		{
			if (a.m_depthValue != b.m_depthValue || a.m_stencilValue != b.m_stencilValue)
			{
				return 0;
			}
		}
		if (a.m_depthFlags != b.m_depthFlags)
		{
			return 0;
		}
	}

	if (b.m_rectX != a.m_rectX || b.m_rectY != a.m_rectY || b.m_rectWidth != a.m_rectWidth || b.m_rectHeight != a.m_rectHeight)
	{
		return 0;
	}

	for (int i = 0; i < 4; i++)
	{
		const SlRenderTarget::ColourTargetInfo& x = a.m_colour[i];
		const SlRenderTarget::ColourTargetInfo& y = b.m_colour[i];
		if (x.m_texture.Get() != y.m_texture.Get())
		{
			return 0;
		}
		if (y.m_texture.Get() != 0)
		{
			if (x.m_flags != y.m_flags || x.m_mipLevel != y.m_mipLevel || x.m_face != y.m_face)
			{
				return 0;
			}
		}
	}
	return 1;
}

void SlRenderer_Platform::ClearRenderTarget(SlRenderContext& context, const SlRenderTargetClear& clear)
{
	const unsigned int flags = clear.m_flags;

	if (flags == 0)
	{
		return;
	}

	if ((flags & kClear_ColourMask) != 0)
	{
		const SlResPtr<SlTexture>& colourTexture = context.m_renderTarget.m_colour[0].m_texture;
		if (colourTexture.IsValid() && colourTexture->m_format - kFirstPolyClearFormat <= kLastPolyClearFormat - kFirstPolyClearFormat)
		{
			// clear the colour with a polygon, then anything else the normal way
			SlRenderTargetClear rest = clear;
			ClearRenderTargetWithPoly(context, rest);
			rest.m_flags &= ~kClear_ColourMask;
			ClearRenderTarget(context, rest);
			return;
		}
	}

	unsigned int d3dFlags = 0;
	if ((flags & kClear_ColourMask) != 0)
	{
		d3dFlags = D3DCLEAR_TARGET;
	}
	if ((flags & kClear_Depth) != 0)
	{
		d3dFlags |= D3DCLEAR_ZBUFFER;
	}
	if ((flags & kClear_Stencil) != 0)
	{
		d3dFlags |= D3DCLEAR_STENCIL;
	}

	const unsigned int stencil = clear.m_stencil;
	const float depth = clear.m_depth;
	context.m_pDevice->Clear(0, 0, d3dFlags, SlColourToD3DColor(clear.m_colour.m_v), depth, stencil);
}

void SlRenderer_Platform::SetViewport(SlRenderContext& context, const SlViewport& viewport)
{
	D3DVIEWPORT9 d3dViewport;
	d3dViewport.X = viewport.m_x;
	d3dViewport.Y = viewport.m_y;
	d3dViewport.Width = viewport.m_width != 0 ? viewport.m_width : 1;
	d3dViewport.Height = viewport.m_height != 0 ? viewport.m_height : 1;
	d3dViewport.MinZ = viewport.m_minZ;
	d3dViewport.MaxZ = viewport.m_maxZ;
	context.m_pDevice->SetViewport(&d3dViewport);

	RECT scissor;
	scissor.left = viewport.m_scissorX;
	scissor.top = viewport.m_scissorY;
	scissor.right = viewport.m_scissorWidth + viewport.m_scissorX;
	scissor.bottom = viewport.m_scissorHeight + viewport.m_scissorY;
	context.m_pDevice->SetScissorRect(&scissor);

	if (context.m_renderStates[D3DRS_SCISSORTESTENABLE] != 1)
	{
		context.m_renderStates[D3DRS_SCISSORTESTENABLE] = 1;
		context.m_pDevice->SetRenderState(D3DRS_SCISSORTESTENABLE, 1);
	}

	for (ISlRenderEventCallback* callback = SlRenderer::ms_pEventCallbacks[kSlRenderEvent_SetViewport]; callback != 0;
		callback = callback->m_pNext)
	{
		callback->ExecuteRenderEvent(context, callback);
	}
}

// The buffer goes to the shaders that use the slot: all of it to its register, or range by range.
void SlRenderer_Platform::SetConstantBuffer(SlRenderContext& context, unsigned int slot, SlConstantBuffer* buffer)
{
	if (buffer == 0)
	{
		return;
	}
	const unsigned int bit = 1 << slot;
	if ((context.m_vertexConstantSlots & bit) != 0)
	{
		if (buffer->m_register >= 0)
		{
			context.m_pDevice->SetVertexShaderConstantF(buffer->m_register, buffer->m_platform.m_pBuffer->m_pData, buffer->m_size >> 4);
		}
		else
		{
			const char* const data = reinterpret_cast<const char*>(buffer->m_platform.m_pBuffer->m_pData);
			const SlConstantRegisterRange* range = buffer->m_pRegisters->m_ranges;
			for (unsigned int count = buffer->m_pRegisters->m_count; count != 0; --count)
			{
				context.m_pDevice->SetVertexShaderConstantF(range->m_register, reinterpret_cast<const float*>(data + range->m_offset), range->m_count);
				++range;
			}
		}
		context.m_vertexConstantsSet |= bit;
	}
	if ((context.m_pixelConstantSlots & bit) != 0)
	{
		if (buffer->m_register >= 0)
		{
			context.m_pDevice->SetPixelShaderConstantF(buffer->m_register, buffer->m_platform.m_pBuffer->m_pData, buffer->m_size >> 4);
		}
		else
		{
			const char* const data = reinterpret_cast<const char*>(buffer->m_platform.m_pBuffer->m_pData);
			const SlConstantRegisterRange* range = buffer->m_pRegisters->m_ranges;
			for (unsigned int count = buffer->m_pRegisters->m_count; count != 0; --count)
			{
				context.m_pDevice->SetPixelShaderConstantF(range->m_register, reinterpret_cast<const float*>(data + range->m_offset), range->m_count);
				++range;
			}
		}
		context.m_pixelConstantsSet |= bit;
	}
}

unsigned char missingtexture_texture_gpu_data[3072] =
{
	#include "missingtexture_gpu.inl"
};  // 0x00B186B8

// its entry: the sizes are read at start up, the pointers are constants
SlDefaultTextureEntry g_SlRenderer_DefaultTexture =
{
	missingtexture_texture_cpu_size, missingtexture_texture_cpu_data,
	missingtexture_texture_gpu_size, missingtexture_texture_gpu_data, 0
};  // 0x00BC1DA4

// The render thread's first shutdown task: the assets the context still holds are let go, then the
// built-in materials and texture are taken off the resource database.
void SlRenderer_Platform::PreShutdown(SlRenderContext& context, void*)
{
	SlRenderer::ClearAssetReferences(context);
	SlMaterialRegistration::UnRegisterDefaultMaterials(context);
	SlResourceDatabase_UnregisterData(g_SlRenderer_DefaultTexture.m_pData, g_SlRenderer_DefaultTexture.m_uSize,
		g_SlRenderer_DefaultTexture.m_pRegistered, g_SlRenderer_DefaultTexture.m_uSize2, &context, 0);
}

// The targets go to the device: no target may stay bound as a texture, the surfaces are taken from the
// textures, and the device's viewport and scissor become the current viewport (and the size of the
// target, which the default viewport of SlRenderer::SetRenderTarget uses). A given viewport replaces it.
void SlRenderer_Platform::SetRenderTarget(SlRenderContext& context, const SlRenderTarget& target, const SlViewport* viewport)
{
	if (context.m_deviceLost != 0)
	{
		return;
	}
	IDirect3DSurface9* const depth = target.m_depth.Get() != 0 ? target.m_depth->m_platform.GetSurfaceLevel(context, 0, 0) : 0;
	context.m_pDevice->SetDepthStencilSurface(depth);
	if (depth != 0)
	{
		depth->Release();
	}
	for (int stage = 0; stage < 8; ++stage)
	{
		const SlTexture* const texture = context.m_stageTextures[stage];
		if (texture == 0)
		{
			continue;
		}
		for (int i = 0; i < 4; ++i)
		{
			if (target.m_colour[i].m_texture.Get() == texture)
			{
				context.m_pDevice->SetTexture(stage, 0);
				context.m_stageTextures[stage] = 0;
			}
		}
		if (target.m_depth.Get() == texture)
		{
			context.m_pDevice->SetTexture(stage, 0);
			context.m_stageTextures[stage] = 0;
		}
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		const SlRenderTarget::ColourTargetInfo& colour = target.m_colour[i];
		if (colour.m_texture.Get() != 0)
		{
			IDirect3DSurface9* const surface = colour.m_texture->m_platform.GetSurfaceLevel(context, colour.m_mipLevel, colour.m_face);
			context.m_pDevice->SetRenderTarget(i, surface);
			if (surface != 0)
			{
				surface->Release();
			}
		}
		else if (i != 0)
		{
			context.m_pDevice->SetRenderTarget(i, 0);
		}
	}
	D3DVIEWPORT9 d3dViewport;
	context.m_pDevice->GetViewport(&d3dViewport);
	RECT scissor;
	context.m_pDevice->GetScissorRect(&scissor);
	SlViewport& current = context.m_viewports[context.m_viewportDepth];
	current.m_x = static_cast<unsigned short>(d3dViewport.X);
	current.m_y = static_cast<unsigned short>(d3dViewport.Y);
	current.m_width = static_cast<unsigned short>(d3dViewport.Width);
	current.m_height = static_cast<unsigned short>(d3dViewport.Height);
	current.m_minZ = d3dViewport.MinZ;
	current.m_maxZ = d3dViewport.MaxZ;
	current.m_scissorX = static_cast<unsigned short>(scissor.left);
	current.m_scissorY = static_cast<unsigned short>(scissor.top);
	current.m_scissorWidth = static_cast<unsigned short>(scissor.right - scissor.left);
	current.m_scissorHeight = static_cast<unsigned short>(scissor.bottom - scissor.top);
	ms_iRenderTargetSize[0] = current.m_scissorWidth;
	ms_iRenderTargetSize[1] = current.m_scissorHeight;
	if (viewport != 0)
	{
		context.m_viewports[context.m_viewportDepth] = *viewport;
		SetViewport(context, *viewport);
	}
	else
	{
		SetViewport(context, current);
	}
}
