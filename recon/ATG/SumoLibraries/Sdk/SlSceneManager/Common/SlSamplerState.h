#pragma once
// Hand-written: a sampler state change (SlSamplerState) as SlMaterial2::SetSamplerState
// applies it: two words of state bits and two masks; only the bits under a mask
// replace the sampler's (+0x14 / +0x18 of the sampler). Callers set the bits they want and their
// masks and leave the rest of the bit words as they are (the particle system clears the low six
// bits of word 0 under mask 0x3F).
// Guessed: the names. Not verified against the running game.

// Guessed: the names (the values from the index tables below).
// MINFILTER / MAGFILTER / MIPFILTER
enum SlTextureFilter
{
	SlTextureFilter_None = 0,
	SlTextureFilter_Point = 1,
	SlTextureFilter_Linear = 2,
	SlTextureFilter_Anisotropic = 3
};

// ADDRESSU / V / W
enum SlTextureAddress
{
	SlTextureAddress_Wrap = 0,
	SlTextureAddress_Mirror = 1,
	SlTextureAddress_Clamp = 2
};

// The fields of the first word, by the D3D sampler state each one sets. Index tables
// turn them into the D3D values: address modes 0 = wrap, 1 = mirror, 2 = clamp; filters 0 = off,
// 1 = point, 2 = linear, 3 = anisotropic. The second word is the mip LOD bias.
struct SlSamplerStateBits
{
	unsigned int m_addressU : 3;        // bits 0-2     D3DSAMP_ADDRESSU
	unsigned int m_addressV : 3;        // bits 3-5     D3DSAMP_ADDRESSV
	unsigned int m_addressW : 3;        // bits 6-8     D3DSAMP_ADDRESSW
	unsigned int m_minFilter : 2;       // bits 9-10    D3DSAMP_MINFILTER
	unsigned int m_magFilter : 2;       // bits 11-12   D3DSAMP_MAGFILTER
	unsigned int m_mipFilter : 2;       // bits 13-14   D3DSAMP_MIPFILTER
	unsigned int m_maxAnisotropy : 3;   // bits 15-17   D3DSAMP_MAXANISOTROPY
	unsigned int m_srgb : 1;            // bit 18       D3DSAMP_SRGBTEXTURE
	unsigned int m_depthCompare : 1;           // bit 19       Guessed: the name (shadow-map samplers only)
	unsigned int m_unknownBit20 : 12;         // bits 20-31
};

// The two words of sampler state.
class SlSamplerWords
{
public:
	union
	{
		unsigned int m_values[2];       // +0x00
		SlSamplerStateBits m_bits;      // +0x00
	};
};

class SlSamplerState : public SlSamplerWords
{
public:
	// no change marked; the state bits are left as they are
	SlSamplerState() { m_masks[0] = 0; m_masks[1] = 0; }

	// Each setter stores its field and marks the field's bits in the first mask (the water
	// shaders' OnCreateStaticData has one and / or pair per field and the mask as
	// one constant).
	void SetAddressU(unsigned int mode) { m_bits.m_addressU = mode; m_masks[0] |= 0x7; }
	void SetAddressV(unsigned int mode) { m_bits.m_addressV = mode; m_masks[0] |= 0x38; }
	void SetAddressW(unsigned int mode) { m_bits.m_addressW = mode; m_masks[0] |= 0x1C0; }  // name guessed (the colour grading sampler sets W the same way)
	void SetMinFilter(unsigned int filter) { m_bits.m_minFilter = filter; m_masks[0] |= 0x600; }
	void SetMagFilter(unsigned int filter) { m_bits.m_magFilter = filter; m_masks[0] |= 0x1800; }
	void SetMipFilter(unsigned int filter) { m_bits.m_mipFilter = filter; m_masks[0] |= 0x6000; }
	void SetMaxAnisotropy(unsigned int level) { m_bits.m_maxAnisotropy = level; m_masks[0] |= 0x38000; }  // name guessed
	void SetSrgb(unsigned int srgb) { m_bits.m_srgb = srgb; m_masks[0] |= 0x40000; }
	void SetDepthCompare(unsigned int value) { m_bits.m_depthCompare = value; m_masks[0] |= 0x80000; }  // name guessed
	// the second word is the mip LOD bias, all of it under the second mask (SlRenderer's default sampler); name guessed
	void SetMipLodBias(unsigned int bias) { m_values[1] = bias; m_masks[1] = 0xFFFFFFFF; }

	unsigned int m_masks[2];            // +0x08
};
