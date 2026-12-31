#pragma once
#include "SlVertexDeclarationFree.h"
#include "SlVertexElement.h"
#include "SlRender/PcDx9/SlVertexDeclaration_Platform.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlSceneManager/Common/SlResPtr.h"

class SlRenderContext;

class SlVertexDeclaration : public SlResourceHeader
{
public:
	SlVertexDeclaration();
	~SlVertexDeclaration();  // 0x00445B70
	SlVertexAttribute* Open(SlRenderContext&, unsigned int count);  // 0x00445BF0
	void Close(SlRenderContext& context);  // 0x00445C20
	unsigned int GetStride(unsigned int stream) const;  // 0x00445C40

	unsigned int m_numElements; // +0xC
	SlVertexAttribute* m_pElements; // +0x10
	SlVertexDeclaration_Platform m_platform; // +0x14
};

SlResPtr<SlVertexDeclaration> SlVertexDeclaration_Create();  // 0x00442930

struct SlResourceCounter;
extern SlResourceCounter g_SlVertexDeclarationCounter;  // 0x00EBFFA0
