#pragma once
// A shader resource ("SlShader" in the resource database), the counted object a material holds and a material binding
// is created from: a counted resource whose last reference is only freed (no destructor body), with a table of
// 0x10-byte entries and their count; a material without one cannot draw ("Bad Shader or bad Material Technique").
// Guessed: the names.

struct IDirect3DVertexShader9;
struct IDirect3DPixelShader9;

// one pass of a technique: which of the shader's programs it runs
struct SlShaderPass
{
	const char* m_pName; // +0x00
	unsigned int m_nameHash; // +0x04
	unsigned int m_vertexProgram; // +0x08 into SlShader::m_pVertexPrograms
	unsigned int m_pixelProgram; // +0x0C into SlShader::m_pPixelPrograms
};

// a technique
struct SlShaderEntry
{
	const char* m_pName; // +0x00
	unsigned int m_nameHash; // +0x04
	unsigned int m_passCount; // +0x08
	const SlShaderPass* m_pPasses; // +0x0C
};

// a compiled program (0x24 bytes); one with neither +0x0 nor +0x8 set has no code
struct SlShaderProgram
{
	unsigned int m_sourceSize; // +0x00
	unsigned int m_unknown4; // +0x04
	unsigned int m_codeSize; // +0x08
	const unsigned long* m_pCode; // +0x0C the device code (in the second buffer)
	unsigned int m_constantSlots; // +0x10 the constant buffer slots it reads
	char m_unknown14[0x8];
	const SlShaderProgram* m_pProgram; // +0x1C the program itself (in every file)
	union
	{
		IDirect3DVertexShader9* m_pVertexShader; // +0x20
		IDirect3DPixelShader9* m_pPixelShader; // +0x20
	};
};

class SlShader
{
public:
	unsigned int m_nameHash; // +0x00
	const char* m_pName; // +0x04
	volatile long m_refCount; // +0x08
	unsigned int m_entryCount; // +0x0C
	SlShaderEntry* m_pEntries; // +0x10 (0x10 bytes each)
	unsigned int m_vertexProgramCount; // +0x14
	SlShaderProgram* m_pVertexPrograms; // +0x18
	unsigned int m_pixelProgramCount; // +0x1C
	SlShaderProgram* m_pPixelPrograms; // +0x20
};
