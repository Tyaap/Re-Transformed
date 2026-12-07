#pragma once
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlShader.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"

class SlMaterialBinding;

// Base class given by hand (docs/Overrides.csv).
class SlMaterialBinding_Platform : public SlResourceHeader
{
public:
    SlMaterialBinding_Platform(SlMaterialBinding&);  // 0x0049DFB0

    SlResPtr<SlShader> m_shader; // +0xC
    unsigned int m_declarationCount; // +0x10
    SlResPtr<SlVertexDeclaration> m_declarations[4]; // +0x14
    SlMaterialBinding_Platform * m_pSelf; // +0x24
};
