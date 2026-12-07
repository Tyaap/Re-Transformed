#pragma once

struct IDirect3DVertexDeclaration9;

class SlRenderContext;
class SlVertexDeclaration;

class SlVertexDeclaration_Platform
{
public:
    ~SlVertexDeclaration_Platform();
    // ~SlVertexDeclaration_Platform();  // 0x00449380
    void Set(SlRenderContext&);  // 0x004493A0
    void __stdcall Create(SlRenderContext&);  // 0x004493C0

    SlVertexDeclaration * m_pOwner; // +0x0
    IDirect3DVertexDeclaration9 * m_pDeclaration; // +0x4
};
