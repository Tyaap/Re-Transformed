#pragma once
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlConstantBuffer.h"
#include "SlShader.h"
#include "SlRender/PcDx9/SlMaterial2_Platform.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"

class SlRenderContext;

class SlMaterialBinding;
class SlRenderState;
class SlSampler;
class SlSamplerState;
class SlTexture;

class SlMaterial2 : public SlResourceHeader
{
public:
	void SetTexture(SlRenderContext& context, unsigned int slot, const void* texture);  // 0x004465A0
	void Instance(SlRenderContext&, const SlResPtr<SlMaterial2>& source);  // 0x004461C0
	void ClearTexture(SlRenderContext& context, const SlResPtr<SlTexture>& texture);  // 0x004465D0
	void SetBinding(SlRenderContext&, const SlResPtr<SlMaterialBinding>& binding);  // 0x0049DF40
	SlResPtr<SlShader> GetShader(SlRenderContext&) const;  // 0x0049DF90
	SlResPtr<SlSampler> GetSampler(SlRenderContext&, unsigned int index) const;  // 0x004618E0
	const SlShaderConstantDesc* FindBufferMember(SlRenderContext&, unsigned int hash, unsigned int* buffer) const;  // 0x00446690
	SlMaterial2();  // 0x00425B90
	SlResPtr<SlConstantBuffer> GetConstantBuffer(unsigned int index) const;  // 0x00425C50
	~SlMaterial2();  // 0x00445E50
	void Set(SlRenderContext& context, unsigned int pass, unsigned int flags);  // 0x00446030
	void Unset(SlRenderContext& context);  // 0x00446050
	void Instance(SlRenderContext& context, unsigned int hash);  // 0x004460E0
	void SetSamplerState(SlRenderContext&, unsigned int slot, const SlSamplerState& state);  // 0x00446650
	SlResPtr<SlTexture> GetTexture(SlRenderContext&, unsigned int index) const;  // 0x004618A0

	// A constant buffer's data opened for writing (0 when the material has no such buffer) and closed again
	// (names guessed)
	float* LockConstants(SlRenderContext& context, unsigned int slot)
	{
		SlConstantBuffer* const buffer = slot < 8 ? m_pConstantBuffers[slot] : 0;
		return buffer != 0 ? buffer->Lock(context) : 0;
	}
	void UnlockConstants(unsigned int slot)
	{
		SlConstantBuffer* const buffer = slot < 8 ? m_pConstantBuffers[slot] : 0;
		if (buffer != 0)
		{
			buffer->Unlock();
		}
	}

	SlResPtr<SlShader> m_shader; // +0xC
	SlResPtr<SlMaterialBinding> m_binding; // +0x10
	unsigned int m_stateCount; // +0x14
	SlRenderState* m_pStates; // +0x18
	SlRenderState** m_ppPassStates; // +0x1C
	unsigned int m_samplerCount; // +0x20
	SlSampler* m_pSamplerArray; // +0x24
	unsigned int m_stageMask; // +0x28
	SlSampler* m_samplers[8]; // +0x2C
	unsigned int m_bufferCount; // +0x4C
	SlConstantBuffer* m_pBuffers; // +0x50
	SlConstantBuffer* m_pConstantBuffers[8]; // +0x54
	SlMaterial2_Platform m_platform; // +0x74
};

SlResPtr<SlMaterial2> SlMaterial2_Allocate();  // 0x004258A0
void SlMaterial2_Register(SlMaterial2* material, SlRenderContext* context);  // 0x00445F70
