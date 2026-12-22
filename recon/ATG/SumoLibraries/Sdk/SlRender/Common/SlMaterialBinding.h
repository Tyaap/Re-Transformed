#pragma once
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlShader.h"
#include "SlPrimitive.h"

class SlMaterialBinding
{
public:
	void Create(SlRenderContext&, const SlResPtr<SlShader>&, SlResPtr<SlVertexDeclaration>);  // 0x004471B0
	~SlMaterialBinding();  // 0x00425AA0

	unsigned int m_nameHash; // +0x0
	const char* m_pName; // +0x4
	volatile long m_refCount; // +0x8
	SlResPtr<SlShader> m_shader; // +0xC
	unsigned int m_declarationCount; // +0x10
	SlResPtr<SlVertexDeclaration> m_declarations[4]; // +0x14
	SlMaterialBinding* m_pSelf; // +0x24
};

struct SlResourceCounter;
extern SlResourceCounter g_SlMaterialBindingCounter;  // 0x00EBFFC4
