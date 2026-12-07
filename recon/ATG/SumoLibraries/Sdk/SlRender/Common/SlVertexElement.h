#pragma once
// Hand-written: one element of a vertex declaration (SlVertexDeclaration +0x10, m_numElements of
// them), 8 bytes: the stream, the offset in the vertex, the type (SlVertexElementType, its size from the table
// 0x00A621B0), the number of them and the usage (SlVertexElementUsage). Known from
// SlVertexDeclaration::GetStreamStride and the code that fills declarations: the PC
// code stores each element as two words, which Set keeps (the halves packed from the fields).
//
// Guessed: the names.
// Not verified against the running game.

// Guessed: the names, from the D3D tables the PC declaration maps them through (D3DDECLTYPE by type * 4 + count,
// D3DDECLUSAGE by usage; usage 10 is TEXCOORD again).
enum SlVertexElementType
{
	SlVertexElementType_UByte = 0,
	SlVertexElementType_Short = 1,
	SlVertexElementType_UByteN = 2,
	SlVertexElementType_ShortN = 3,
	SlVertexElementType_Half = 4,
	SlVertexElementType_Float = 5,
	SlVertexElementType_Dec3N = 6,
};

enum SlVertexElementUsage
{
	SlVertexElementUsage_Position = 0,
	SlVertexElementUsage_Normal = 1,
	SlVertexElementUsage_Colour = 2,
	SlVertexElementUsage_TexCoord = 3,
	SlVertexElementUsage_Tangent = 4,
	SlVertexElementUsage_Binormal = 5,
	SlVertexElementUsage_BlendWeight = 6,
	SlVertexElementUsage_BlendIndices = 7,
	SlVertexElementUsage_PointSize = 8,
	SlVertexElementUsage_Fog = 9,
};

struct SlVertexElement
{
	// the element written as the two words the PC code stores
	void Set(unsigned int stream, unsigned int offset, unsigned int type, unsigned int count, unsigned int usage, unsigned int usageIndex = 0)
	{
		m_words[0] = stream | offset << 16;
		m_words[1] = type | count << 8 | usage << 16 | usageIndex << 24;
	}

	union
	{
		struct
		{
			unsigned char m_stream;     // +0x0
			unsigned char m_pad1;   // +0x1
			unsigned short m_offset;    // +0x2
			unsigned char m_type;       // +0x4
			unsigned char m_count;      // +0x5
			union
			{
				unsigned short m_usageAndIndex;     // +0x6 both bytes at once
				struct
				{
					unsigned char m_usage;          // +0x6
					unsigned char m_usageIndex;     // +0x7
				};
			};
		};
		unsigned int m_words[2];
	};
};
