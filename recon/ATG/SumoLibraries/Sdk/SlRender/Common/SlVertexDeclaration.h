#pragma once
#include "SlVertexDeclarationFree.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlVertexElement.h"
#include "SlRender/PcDx9/SlVertexDeclaration_Platform.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlSceneManager/Common/SlResPtr.h"

class SlRenderContext;

// Base class given by hand (docs/Overrides.csv).
class SlVertexDeclaration : public SlResourceHeader
{
public:
    SlVertexDeclaration();
    ~SlVertexDeclaration();
    // ~SlVertexDeclaration();  // 0x00445B70
    SlVertexElement * SetNumElements(SlRenderContext&, unsigned int);  // 0x00445BF0
    void Create(SlRenderContext&);  // 0x00445C20
    unsigned int GetStreamStride(unsigned int) const;  // 0x00445C40

    unsigned int m_numElements; // +0xC
    SlVertexElement * m_pElements; // +0x10
    SlVertexDeclaration_Platform m_platform; // +0x14
};

SlResPtr<SlVertexDeclaration> SlVertexDeclaration_Create();  // 0x00442930

struct SlResourceCounter;
extern SlResourceCounter g_SlVertexDeclarationCounter;  // 0x00EBFFA0
