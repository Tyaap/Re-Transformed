#pragma once
// Hand-written. The built-in texture registered at start-up: its two data blocks and the block
// handed back. Guessed: the names.
struct SlDefaultTextureEntry
{
	unsigned int m_uSize;           // +0x00
	unsigned char* m_pData;         // +0x04
	unsigned int m_uSize2;          // +0x08
	unsigned char* m_pData2;        // +0x0C
	unsigned char* m_pRegistered;   // +0x10
};
