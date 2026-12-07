// The keyframe evaluation. An animation (SlAnimDataSumo) splits its channels into constant and
// animated rotations, translations, scales and user floats; each group has a joint index table,
// a packing format per channel and (constants) the packed values. Animated channels come in
// blocks of up to 128 frames: a 128-bit mask per channel marks the frames that have keys, and
// the values before the first and after the last key of the block are stored apart. A frame's
// value is the pair of keys around it interpolated (a step flag per component group holds the
// earlier one). Values are packed per channel: raw floats, a 48-bit quaternion (three 15-bit
// components and the index of the dropped largest), or bit-packed floats with per-component
// sign, exponent and mantissa widths (10 bits of format each), optionally a quaternion with the
// dropped fourth component.
#include "SlMemory/Common/SlMemory.h"
#include "SlAnimation/Common/SumoAnimSpu.h"
#include <math.h>
#include <string.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlMathsConstants.h"

namespace SlSimdMath
{
	class SlVector4;
}

unsigned int SumoAnimGetStrideFromBitPacked(unsigned int format);
unsigned int SumoAnimDecodeRaw(float* out, const unsigned char* data, unsigned int bit, unsigned int count, unsigned int format);
unsigned int SumoAnimDecodeBitPacked(float* out, const unsigned char* data, unsigned int bit, unsigned int count, unsigned int format);
unsigned int SumoAnimDecodeBitPackedQuaternion(float* out, const unsigned char* data, unsigned int bit, unsigned int count, unsigned int format);
unsigned int SumoAnimDecodePackedQuaternion48(float* out, const unsigned char* data, unsigned int bit, unsigned int count, unsigned int format);

// the stride of an unpacked format (raw floats, 48-bit quaternions): the format word itself.
static unsigned int SumoAnimGetStrideUnpacked(unsigned int format)
{
	return format;
}

// the decoder and the key stride of each packing type (KeyFrameAccess::type)
SumoAnimDecodeFn g_SumoAnimDecoders[4] = { SumoAnimDecodeRaw, SumoAnimDecodeBitPacked, SumoAnimDecodeBitPackedQuaternion,
										  SumoAnimDecodePackedQuaternion48 };   // 0x00B0AF2C
SumoAnimStrideFn g_SumoAnimStrides[4] = { SumoAnimGetStrideUnpacked, SumoAnimGetStrideFromBitPacked, SumoAnimGetStrideFromBitPacked,
										 SumoAnimGetStrideUnpacked };   // 0x00B0AF3C

extern const unsigned char g_SumoAnimNibbleBits[16] = { 0, 1, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4 }; // 0x009D1E50 the bit length of each nibble
extern const unsigned int g_SumoAnimSignExtend[33] = { 0xFFFFFFFF, 0xFFFFFFFE, 0xFFFFFFFC, 0xFFFFFFF8, 0xFFFFFFF0, 0xFFFFFFE0, 0xFFFFFFC0, 0xFFFFFF80, 0xFFFFFF00, 0xFFFFFE00, 0xFFFFFC00, 0xFFFFF800, 0xFFFFF000, 0xFFFFE000, 0xFFFFC000, 0xFFFF8000, 0xFFFF0000, 0xFFFE0000, 0xFFFC0000, 0xFFF80000, 0xFFF00000, 0xFFE00000, 0xFFC00000, 0xFF800000, 0xFF000000, 0xFE000000, 0xFC000000, 0xF8000000, 0xF0000000, 0xE0000000, 0xC0000000, 0x80000000, 0 }; // 0x009D1E70 ~0 << n
extern const unsigned int g_SumoAnimSignBit[33] = {
	1u, 2u, 4u, 8u, 0x10u, 0x20u, 0x40u, 0x80u,
	0x100u, 0x200u, 0x400u, 0x800u, 0x1000u, 0x2000u, 0x4000u, 0x8000u,
	0x10000u, 0x20000u, 0x40000u, 0x80000u, 0x100000u, 0x200000u, 0x400000u, 0x800000u,
	0x1000000u, 0x2000000u, 0x4000000u, 0x8000000u, 0x10000000u, 0x20000000u, 0x40000000u, 0x80000000u,
	0x80u
};                            // 0x009D1EF8 1 << (n - 1)
extern const int g_SumoAnimExponentBias[12] = {
	128, 127, 126, 124, 120, 112, 96, 64,
	0, -128, -384, 0
};                                // 0x009D1F78 per exponent width
extern const unsigned int g_SumoAnimBitMasks[33] = {
	0u, 1u, 3u, 7u, 0xFu, 0x1Fu, 0x3Fu, 0x7Fu,
	0xFFu, 0x1FFu, 0x3FFu, 0x7FFu, 0xFFFu, 0x1FFFu, 0x3FFFu, 0x7FFFu,
	0xFFFFu, 0x1FFFFu, 0x3FFFFu, 0x7FFFFu, 0xFFFFFu, 0x1FFFFFu, 0x3FFFFFu, 0x7FFFFFu,
	0xFFFFFFu, 0x1FFFFFFu, 0x3FFFFFFu, 0x7FFFFFFu, 0xFFFFFFFu, 0x1FFFFFFFu, 0x3FFFFFFFu, 0x7FFFFFFFu,
	0xFFFFFFFFu
};                           // 0x009D1FA8 (1 << n) - 1
float g_SumoAnimQuaternionScale;                                             // 0x00BC43F4 (a function's static)
float g_SumoAnimQuaternionOffset;                                            // 0x00BC43F0
unsigned int g_SumoAnimQuaternionInit;                               // 0x00BC43F8 its guard

// (a + (b - a) w) with w kept 1
void LerpVector(float* out, const float* a, const float* b, const float* weights)
{
	using namespace SlSimdMath;
	const SlVec from(_mm_load_ps(a));
	const SlVec weight(weights[0], weights[1], weights[2], weights[3]);
	const SlVec blend = weight * (SlVec(_mm_load_ps(b)) - from) + from;
	_mm_store_ps(out, SetW(blend, SlVec(cOne)).m);
}

// the shorter arc between two quaternions (a linear blend when they are nearly the same)
void SlerpQuaternion(float* out, const float* a, const float* b, const float* weights)
{
	using namespace SlSimdMath;
	SlVec from(_mm_load_ps(a));
	float t = weights[0];
	float cosine = Dot4(from, SlVec(_mm_load_ps(b))).X();
	if (cosine < 0.0f)
	{
		cosine = -cosine;
		from = -from;
	}
	float scaleA;
	if (!(cosine < kSlerpLimit))
	{
		scaleA = 1.0f - t;
	}
	else
	{
		const float angle = acosf(cosine);
		const float sine = sinf(angle);
		scaleA = sinf((1.0f - t) * angle) * (1.0f / sine);
		t = sinf(t * angle) * (1.0f / sine);
	}
	// stored, then b read again (b may be out) and added
	SlVec blend = scaleA * from;
	_mm_store_ps(out, blend.m);
	blend = t * SlVec(_mm_load_ps(b)) + blend;
	_mm_store_ps(out, blend.m);
}

void LerpFloat(float* out, const float* a, const float* b, const float* weights)
{
	*out = (1.0f - *weights) * *a + *b * *weights;
}

// the bits of a bit-packed value: per component (three of ten format bits each) the sign,
// exponent and mantissa widths
unsigned int SumoAnimGetStrideFromBitPacked(unsigned int format)
{
	return ((format >> 22) & 0x1F) + ((format >> 12) & 0x1F) + ((format >> 27) & 0xF) + ((format >> 2) & 0x1F)
		+ ((format >> 17) & 0xF) + ((format >> 7) & 0xF) + ((format >> 21) & 1) + ((format >> 11) & 1) + (format >> 31);
}

// a 128-bit mask of the first `bits` bits (most significant first)

void SumoAnimGenerateBitMask(unsigned int* mask, unsigned int bits)
{
	// 0x0057C920: the word holding the end is picked by range, the bits below it full and the
	// bits above it clear (a mask past 128 bits leaves the last word clear)
	unsigned int words[4];
	if (bits >= 96)
	{
		words[0] = 0xFFFFFFFF;
		words[1] = 0xFFFFFFFF;
		words[2] = 0xFFFFFFFF;
		words[3] = 128 - bits < 32 ? 0xFFFFFFFFu << (128 - bits) : 0;
	}
	else if (bits >= 64)
	{
		words[0] = 0xFFFFFFFF;
		words[1] = 0xFFFFFFFF;
		words[2] = 96 - bits < 32 ? 0xFFFFFFFFu << (96 - bits) : 0;
		words[3] = 0;
	}
	else if (bits >= 32)
	{
		words[0] = 0xFFFFFFFF;
		words[1] = 64 - bits < 32 ? 0xFFFFFFFFu << (64 - bits) : 0;
		words[2] = 0;
		words[3] = 0;
	}
	else
	{
		words[0] = 32 - bits < 32 ? 0xFFFFFFFFu << (32 - bits) : 0;
		words[1] = 0;
		words[2] = 0;
		words[3] = 0;
	}
	mask[0] = words[0];
	mask[3] = words[3];
	mask[1] = words[1];
	mask[2] = words[2];
}

unsigned int SumoAnimCountBits128(const unsigned int* mask)
{
	unsigned int value3 = mask[3];
	value3 = value3 - ((value3 >> 1) & 0x55555555);
	value3 = ((value3 >> 2) & 0x33333333) + (value3 & 0x33333333);
	unsigned int value2 = mask[2];
	value2 = value2 - ((value2 >> 1) & 0x55555555);
	value2 = ((value2 >> 2) & 0x33333333) + (value2 & 0x33333333);
	unsigned int value1 = mask[1];
	value1 = value1 - ((value1 >> 1) & 0x55555555);
	value1 = ((value1 >> 2) & 0x33333333) + (value1 & 0x33333333);
	unsigned int value0 = mask[0];
	value0 = value0 - ((value0 >> 1) & 0x55555555);
	value0 = ((value0 >> 2) & 0x33333333) + (value0 & 0x33333333);
	return ((((value3 >> 4) + value3) & 0x0F0F0F0F) * 0x01010101 >> 24) + ((((value2 >> 4) + value2) & 0x0F0F0F0F) * 0x01010101 >> 24) + ((((value1 >> 4) + value1) & 0x0F0F0F0F) * 0x01010101 >> 24) + ((((value0 >> 4) + value0) & 0x0F0F0F0F) * 0x01010101 >> 24);
}

// the first set bit (most significant first), 128 for none
unsigned int SumoAnimFirstSetBit128(const unsigned int* mask)
{
	unsigned int word = 0;
	while (word < 4 && mask[word] == 0)
	{
		++word;
	}
	if (word == 4)
	{
		return 0x80;
	}
	unsigned int value = mask[word];
	unsigned int zeros = 32;
	if ((value & 0xFFFF0000) != 0)
	{
		value >>= 16;
		zeros = 16;
	}
	if ((value & 0xFF00) != 0)
	{
		value >>= 8;
		zeros -= 8;
	}
	if ((value & 0xF0) != 0)
	{
		value >>= 4;
		zeros -= 4;
	}
	return word * 32 + (zeros - g_SumoAnimNibbleBits[value]);
}

// the last set bit (most significant first), -1 for none
int SumoAnimLastSetBit128(const unsigned int* mask)
{
	for (int word = 3; word >= 0; --word)
	{
		if (mask[word] != 0)
		{
			unsigned int value = mask[word] & (0u - mask[word]);
			unsigned int zeros = 32;
			if ((value & 0xFFFF0000) != 0)
			{
				value >>= 16;
				zeros = 16;
			}
			if ((value & 0xFF00) != 0)
			{
				value >>= 8;
				zeros -= 8;
			}
			if ((value & 0xF0) != 0)
			{
				value >>= 4;
				zeros -= 4;
			}
			return word * 32 + (zeros - g_SumoAnimNibbleBits[value]);
		}
	}
	return -1;
}

// a channel's key mask, stored big-endian
void KeyFrameAccess::ReadKeyMask(unsigned int* mask) const
{
	for (int i = 0; i < 4; ++i)
	{
		const unsigned char* const bytes = keyMasks + i * 4;
		mask[i] = (static_cast<unsigned int>(bytes[0]) << 24) | (static_cast<unsigned int>(bytes[1]) << 16)
			| (static_cast<unsigned int>(bytes[2]) << 8) | bytes[3];
	}
}

// the constant channels of a group decoded straight into the pose
void SumoAnimEvaluateConstants(char* pose, unsigned int stride, unsigned int count, const unsigned short* indices,
	const unsigned char* data, unsigned char type, const unsigned int* formats, unsigned int components)
{
	const SumoAnimDecodeFn decode = g_SumoAnimDecoders[type];
	unsigned int bit = 0;
	for (unsigned int i = 0; i < count; ++i)
	{
		bit += decode(reinterpret_cast<float*>(pose + indices[i] * stride), data, bit, components, formats[i]);
	}
}

// The keys around a frame of the block: the last key at or before it (or the value before the
// block's first key) and the next key after it (or the value after its last key), and the
// interpolation weight between them per component group (0 where a step flag holds the earlier
// value). `window` masks the block's frames, `upTo` the frames up to this one.
void SumoAnimGetBracketingKeyframes(KeyFrameOutput& out, const KeyFrameAccess& access, unsigned int frame, float t,
	const unsigned int* window, const unsigned int* upTo)
{
	unsigned int keys[4];
	access.ReadKeyMask(keys);
	unsigned int before[4];
	unsigned int notAfter[4];
	for (int i = 0; i < 4; ++i)
	{
		keys[i] &= window[i];
		before[i] = upTo[i] & keys[i];
		notAfter[i] = (~upTo[i] & keys[i]) | ~window[i];
	}
	const unsigned int keyCount = SumoAnimCountBits128(keys);
	const unsigned int earlier = SumoAnimCountBits128(before);
	const unsigned int sinceKey = frame - SumoAnimLastSetBit128(before) - 1;
	const unsigned int span = SumoAnimFirstSetBit128(notAfter) + 1 + sinceKey - frame;
	const float weight = (static_cast<float>(sinceKey) + t) / static_cast<float>(span);
	out.keyCount = keyCount;
	out.weights[0] = weight;
	out.weights[1] = weight;
	out.weights[2] = weight;
	out.weights[3] = weight;
	const unsigned int flags = access.flagCount;
	if (earlier == 0)
	{
		out.data[0] = access.firstData;
		out.bit[0] = access.firstBit;
		for (unsigned int k = 0; k < 4; ++k)
		{
			const unsigned int bit = access.firstFlagBit + k;
			out.weights[k] = (flags > k ? (((access.firstFlags[bit >> 3] >> (7 - (bit & 7))) & 1) != 0 ? 0.0f : 1.0f) : 1.0f) * weight;
		}
	}
	else
	{
		const unsigned int key = earlier - 1;
		out.data[0] = access.keyData;
		out.bit[0] = key * g_SumoAnimStrides[access.type](*access.formats) + access.keyBit;
		for (unsigned int k = 0; k < 4; ++k)
		{
			const unsigned int bit = key * flags + k + access.keyFlagBit;
			out.weights[k] *= flags > k ? (((access.keyFlags[bit >> 3] >> (7 - (bit & 7))) & 1) != 0 ? 0.0f : 1.0f) : 1.0f;
		}
	}
	if (earlier != keyCount)
	{
		out.data[1] = access.keyData;
		out.bit[1] = g_SumoAnimStrides[access.type](*access.formats) * earlier + access.keyBit;
	}
	else
	{
		out.data[1] = access.lastData;
		out.bit[1] = access.lastBit;
	}
}

// The animated channels of a group: per channel the bracketing keys decoded and interpolated
// into the pose, then the cursors stepped past the channel's keys.
template <typename T>
void EvaluateFrames(unsigned int count, KeyFrameAccess& access, unsigned int frame, float t, unsigned char type,
	const unsigned short* indices, char* pose, unsigned int stride, SumoAnimLerpFn lerp,
	unsigned int components, const unsigned int* window, const unsigned int* upTo)
{
	const SumoAnimDecodeFn decode = g_SumoAnimDecoders[type];
	for (unsigned int i = 0; i < count; ++i)
	{
		KeyFrameOutput keys;
		__declspec(align(16)) float a[4];
		__declspec(align(16)) float b[4];
		SumoAnimGetBracketingKeyframes(keys, access, frame, t, window, upTo);
		decode(a, keys.data[0], keys.bit[0], components, *access.formats);
		decode(b, keys.data[1], keys.bit[1], components, *access.formats);
		lerp(reinterpret_cast<float*>(pose + indices[i] * stride), a, b, keys.weights);
		const unsigned int keyCount = keys.keyCount;
		const unsigned int bits = g_SumoAnimStrides[access.type](*access.formats);
		access.firstBit += bits;
		access.lastBit += bits;
		access.keyMasks += access.maskBytes;
		++access.formats;
		access.firstFlagBit += access.flagCount;
		access.keyBit += bits * keyCount;
		access.keyFlagBit += access.flagCount * keyCount;
	}
}

template void EvaluateFrames<SlSimdMath::SlVector4>(unsigned int, KeyFrameAccess&, unsigned int, float, unsigned char,
	const unsigned short*, char*, unsigned int, SumoAnimLerpFn,
	unsigned int, const unsigned int*, const unsigned int*);
template void EvaluateFrames<float>(unsigned int, KeyFrameAccess&, unsigned int, float, unsigned char,
	const unsigned short*, char*, unsigned int, SumoAnimLerpFn,
	unsigned int, const unsigned int*, const unsigned int*);

// An animation's frame evaluated into a pose: each group's constant channels, then its
// animated channels from the frame's block (rotations slerped, translations and scales lerped,
// and with user floats those too).
void SumoAnimEvaluate(char* joints, float* floats, const SlAnimDataSumo* animation, const void* blockData,
	unsigned int frame, float t)
{
	const unsigned short* const block = static_cast<const unsigned short*>(blockData);
	const unsigned int constRotations = animation->m_constRotationCount;
	const unsigned int constTranslations = animation->m_constTranslationCount;
	const unsigned int constScales = animation->m_constScaleCount;
	const unsigned int constFloats = animation->m_constFloatCount;
	const unsigned int rotations = animation->m_rotationCount;
	const unsigned int translations = animation->m_translationCount;
	const unsigned int scales = animation->m_scaleCount;
	const unsigned int animatedFloats = animation->m_floatCount;
	const unsigned char* const types = animation->m_types;
	// the joint indices and formats of the eight groups, one after another
	const unsigned short* const constRotationIndices = reinterpret_cast<const unsigned short*>(animation->m_indices.Get());
	const unsigned short* const constTranslationIndices = constRotationIndices + constRotations;
	const unsigned short* const constScaleIndices = constTranslationIndices + constTranslations;
	const unsigned short* const constFloatIndices = constScaleIndices + constScales;
	const unsigned short* const rotationIndices = constFloatIndices + constFloats;
	const unsigned short* const translationIndices = rotationIndices + rotations;
	const unsigned short* const scaleIndices = translationIndices + translations;
	const unsigned short* const floatIndices = scaleIndices + scales;
	const unsigned int* const constRotationFormats = reinterpret_cast<const unsigned int*>(animation->m_formats.Get());
	const unsigned int* const constTranslationFormats = constRotationFormats + constRotations;
	const unsigned int* const constScaleFormats = constTranslationFormats + constTranslations;
	const unsigned int* const constFloatFormats = constScaleFormats + constScales;
	const unsigned int* const rotationFormats = constFloatFormats + constFloats;
	const unsigned int* const translationFormats = rotationFormats + rotations;
	const unsigned int* const scaleFormats = translationFormats + translations;
	const unsigned int* const floatFormats = scaleFormats + scales;
	// the constant values of the four groups
	const unsigned char* const constRotationValues = reinterpret_cast<const unsigned char*>(animation->m_constValues[0].Get());
	const unsigned char* const constTranslationValues = reinterpret_cast<const unsigned char*>(animation->m_constValues[1].Get());
	const unsigned char* const constScaleValues = reinterpret_cast<const unsigned char*>(animation->m_constValues[2].Get());
	const unsigned char* const constFloatValues = reinterpret_cast<const unsigned char*>(animation->m_constValues[3].Get());
	// the block: its first frame and frame count, then the groups' data, masks and flags
	const unsigned int blockFrames = block[1];
	const unsigned int maskBytes = (blockFrames + 7) >> 3;
	const unsigned char* const base = reinterpret_cast<const unsigned char*>(block);
	const unsigned char* const rotationMasks = base + block[10];
	const unsigned char* const translationMasks = rotationMasks + maskBytes * rotations;
	const unsigned char* const scaleMasks = translationMasks + maskBytes * translations;
	const unsigned char* const floatMasks = scaleMasks + maskBytes * scales;
	const unsigned char* const rotationFlags = base + block[0xF];
	const unsigned char* const translationFlags = rotationFlags + ((rotations + 7) >> 3);
	const unsigned char* const scaleFlags = translationFlags + ((translations + 7) >> 3);
	const unsigned char* const floatFlags = scaleFlags + ((scales + 7) >> 3);
	// each group's first-key, key and last-key data and its key flags; the last-key offsets are in a table (from the table itself)
	const unsigned char* const tables = base + block[0x10];
	const unsigned short* const lastOffsets = reinterpret_cast<const unsigned short*>(tables);
	const unsigned char* const rotationFirst = base + block[2];
	const unsigned char* const rotationKeys = base + block[6];
	const unsigned char* const rotationLast = tables + lastOffsets[2];
	const unsigned char* const rotationKeyFlags = base + block[0xB];
	const unsigned char* const translationFirst = base + block[3];
	const unsigned char* const translationKeys = base + block[7];
	const unsigned char* const translationLast = tables + lastOffsets[3];
	const unsigned char* const translationKeyFlags = base + block[0xC];
	const unsigned char* const scaleFirst = base + block[4];
	const unsigned char* const scaleKeys = base + block[8];
	const unsigned char* const scaleLast = tables + lastOffsets[4];
	const unsigned char* const scaleKeyFlags = base + block[0xD];
	const unsigned char* const floatFirst = base + block[5];
	const unsigned char* const floatKeys = base + block[9];
	const unsigned char* const floatLast = tables + lastOffsets[5];
	const unsigned char* const floatKeyFlags = base + block[0xE];
	frame -= block[0];
	unsigned int window[4];
	unsigned int upTo[4];
	SumoAnimGenerateBitMask(window, blockFrames);
	SumoAnimGenerateBitMask(upTo, frame);
	KeyFrameAccess access;
	SumoAnimEvaluateConstants(joints, 0x30, constRotations, constRotationIndices, constRotationValues,
		types[0], constRotationFormats, 4);
	access.firstData = rotationFirst;
	access.keyData = rotationKeys;
	access.lastData = rotationLast;
	access.keyMasks = rotationMasks;
	access.firstFlags = rotationFlags;
	access.keyFlags = rotationKeyFlags;
	access.flagCount = 1;
	access.firstFlagBit = 0;
	access.keyFlagBit = 0;
	access.firstBit = 0;
	access.keyBit = 0;
	access.lastBit = 0;
	access.maskBytes = maskBytes;
	access.formats = rotationFormats;
	access.type = types[0];
	EvaluateFrames<SlSimdMath::SlVector4>(rotations, access, frame, t, types[0], rotationIndices, joints, 0x30, SlerpQuaternion, 4, window, upTo);
	SumoAnimEvaluateConstants(joints + 0x10, 0x30, constTranslations, constTranslationIndices, constTranslationValues,
		types[1], constTranslationFormats, 3);
	access.firstData = translationFirst;
	access.keyData = translationKeys;
	access.lastData = translationLast;
	access.keyMasks = translationMasks;
	access.firstFlags = translationFlags;
	access.keyFlags = translationKeyFlags;
	access.flagCount = 3;
	access.firstFlagBit = 0;
	access.keyFlagBit = 0;
	access.firstBit = 0;
	access.keyBit = 0;
	access.lastBit = 0;
	access.maskBytes = maskBytes;
	access.formats = translationFormats;
	access.type = types[1];
	EvaluateFrames<SlSimdMath::SlVector4>(translations, access, frame, t, types[1], translationIndices, joints + 0x10, 0x30, LerpVector, 3, window, upTo);
	SumoAnimEvaluateConstants(joints + 0x20, 0x30, constScales, constScaleIndices, constScaleValues,
		types[2], constScaleFormats, 3);
	access.firstData = scaleFirst;
	access.keyData = scaleKeys;
	access.lastData = scaleLast;
	access.keyMasks = scaleMasks;
	access.firstFlags = scaleFlags;
	access.keyFlags = scaleKeyFlags;
	access.flagCount = 3;
	access.firstFlagBit = 0;
	access.keyFlagBit = 0;
	access.firstBit = 0;
	access.keyBit = 0;
	access.lastBit = 0;
	access.maskBytes = maskBytes;
	access.formats = scaleFormats;
	access.type = types[2];
	EvaluateFrames<SlSimdMath::SlVector4>(scales, access, frame, t, types[2], scaleIndices, joints + 0x20, 0x30, LerpVector, 3, window, upTo);
	if (floats != 0)
	{
		SumoAnimEvaluateConstants(reinterpret_cast<char*>(floats), 4, constFloats, constFloatIndices, constFloatValues,
			types[3], constFloatFormats, 1);
		access.firstData = floatFirst;
		access.keyData = floatKeys;
		access.lastData = floatLast;
		access.keyMasks = floatMasks;
		access.firstFlags = floatFlags;
		access.keyFlags = floatKeyFlags;
		access.flagCount = 1;
		access.firstFlagBit = 0;
		access.keyFlagBit = 0;
		access.firstBit = 0;
		access.keyBit = 0;
		access.lastBit = 0;
		access.maskBytes = maskBytes;
		access.formats = floatFormats;
		access.type = types[3];
		EvaluateFrames<float>(animatedFloats, access, frame, t, types[3], floatIndices, reinterpret_cast<char*>(floats), 4, LerpFloat, 1, window, upTo);
	}
}

// One packed float: without exponent bits a fixed-point fraction of the mantissa width
// (signed or not); otherwise a float rebuilt from its sign, biased exponent and mantissa.
static float SumoAnimDecodeFloat(unsigned int value, unsigned int mantissaBits, unsigned int exponentBits, bool isSigned)
{
	float result = 0.0f;
	if (exponentBits != 0)
	{
		int exponent = static_cast<int>(((value >> mantissaBits) & g_SumoAnimBitMasks[exponentBits]) + g_SumoAnimExponentBias[exponentBits]);
		unsigned int mantissa = g_SumoAnimBitMasks[mantissaBits] & value;
		if (mantissaBits <= 23)
		{
			mantissa <<= 23 - mantissaBits;
		}
		else
		{
			mantissa >>= mantissaBits - 23;
		}
		unsigned int sign = (value >> (exponentBits + mantissaBits)) & g_SumoAnimBitMasks[isSigned];
		if (exponent < 0)
		{
			sign = 0;
			exponent = 0;
			mantissa = 0;
		}
		else if (exponent >= 0x100)
		{
			exponent = 0xFF;
			mantissa = 0x7FFFFF;
		}
		const unsigned int bits = ((sign << 8 | static_cast<unsigned int>(exponent)) << 23) | mantissa;
		memcpy(&result, &bits, sizeof(result));
		return result;
	}
	if (mantissaBits == 0)
	{
		return result;
	}
	const float scale = static_cast<float>(g_SumoAnimBitMasks[mantissaBits]);
	if (isSigned)
	{
		int signedValue = static_cast<int>(value);
		if ((g_SumoAnimSignBit[mantissaBits] & value) != 0)
		{
			signedValue = static_cast<int>(g_SumoAnimSignExtend[mantissaBits] | value);
		}
		return static_cast<float>(signedValue) / scale;
	}
	return static_cast<float>(value) / scale;
}

// raw floats copied
unsigned int SumoAnimDecodeRaw(float* out, const unsigned char* data, unsigned int bit, unsigned int count, unsigned int)
{
	memcpy(out, data + (bit >> 3), count * 4);
	return count * 32;
}

// a 48-bit quaternion: three 15-bit components scaled about the middle, the fourth rebuilt at
// the index in the low two bits
void SumoAnimDecodeQuaternion48(float* out, unsigned int high, unsigned int low)
{
	if ((g_SumoAnimQuaternionInit & 1) == 0)
	{
		g_SumoAnimQuaternionInit |= 1;
		g_SumoAnimQuaternionScale = 23169.768f;
	}
	if ((g_SumoAnimQuaternionInit & 2) == 0)
	{
		g_SumoAnimQuaternionInit |= 2;
		g_SumoAnimQuaternionOffset = g_SumoAnimQuaternionScale / 1.4142135f;
	}
	const float a = (static_cast<float>(high & 0x7FFF) - g_SumoAnimQuaternionOffset) / g_SumoAnimQuaternionScale;
	const float b = (static_cast<float>(low >> 17) - g_SumoAnimQuaternionOffset) / g_SumoAnimQuaternionScale;
	const float c = (static_cast<float>((low >> 2) & 0x7FFF) - g_SumoAnimQuaternionOffset) / g_SumoAnimQuaternionScale;
	const float w = sqrtf(1.0f - a * a - b * b - c * c);
	switch (low & 3)
	{
	case 0:
		out[0] = w;
		out[1] = a;
		out[2] = b;
		out[3] = c;
		break;
	case 1:
		out[0] = a;
		out[1] = w;
		out[2] = b;
		out[3] = c;
		break;
	case 2:
		out[0] = a;
		out[1] = b;
		out[2] = w;
		out[3] = c;
		break;
	case 3:
		out[0] = a;
		out[1] = b;
		out[2] = c;
		out[3] = w;
		break;
	}
}

unsigned int SumoAnimDecodePackedQuaternion48(float* out, const unsigned char* data, unsigned int bit, unsigned int, unsigned int)
{
	const unsigned char* const bytes = data + (bit >> 3);
	const unsigned int low = (static_cast<unsigned int>(bytes[2]) << 24) | (static_cast<unsigned int>(bytes[3]) << 16)
		| (static_cast<unsigned int>(bytes[4]) << 8) | bytes[5];
	const unsigned int high = (static_cast<unsigned int>(bytes[0]) << 8) | bytes[1];
	SumoAnimDecodeQuaternion48(out, high, low);
	return 0x30;
}

// bit-packed floats: each component's width from its ten format bits (sign, exponent,
// mantissa), read most significant first from the bit position
unsigned int SumoAnimDecodeBitPacked(float* out, const unsigned char* data, unsigned int bit, unsigned int count, unsigned int format)
{
	unsigned int used = 0;
	for (unsigned int i = 0; i < count; ++i)
	{
		const unsigned int position = used + bit;
		const unsigned char* const bytes = data + (position >> 3);
		const unsigned int shift = 8 - (position & 7);
		const unsigned int isSigned = format >> 31;
		const unsigned int exponentBits = (format >> 27) & 0xF;
		const unsigned int mantissaBits = (format >> 22) & 0x1F;
		const unsigned int width = mantissaBits + exponentBits + isSigned;
		const unsigned int word = (static_cast<unsigned int>(bytes[1]) << 24) | (static_cast<unsigned int>(bytes[2]) << 16)
			| (static_cast<unsigned int>(bytes[3]) << 8) | bytes[4];
		const unsigned int aligned = (word >> shift) | (static_cast<unsigned int>(bytes[0]) << (32 - shift));
		const unsigned int value = (aligned >> (32 - width)) & ((1u << width) - 1);
		out[i] = SumoAnimDecodeFloat(value, mantissaBits, exponentBits, isSigned != 0);
		used += width;
		format <<= 10;
	}
	return used;
}

// three bit-packed components, the fourth (at the index in the format's low two bits) rebuilt
unsigned int SumoAnimDecodeBitPackedQuaternion(float* out, const unsigned char* data, unsigned int bit, unsigned int count, unsigned int format)
{
	const unsigned int used = SumoAnimDecodeBitPacked(out, data, bit, count, format);
	const float a = out[0];
	const float b = out[1];
	const float c = out[2];
	float length = a * a + b * b + c * c;
	if (1.0f < length)
	{
		length = 1.0f;
	}
	const float w = sqrtf(1.0f - length);
	switch (format & 3)
	{
	case 0:
		out[0] = w;
		out[1] = a;
		out[2] = b;
		out[3] = c;
		break;
	case 1:
		out[0] = a;
		out[1] = w;
		out[2] = b;
		out[3] = c;
		break;
	case 2:
		out[0] = a;
		out[1] = b;
		out[2] = w;
		out[3] = c;
		break;
	case 3:
		out[0] = a;
		out[1] = b;
		out[2] = c;
		out[3] = w;
		break;
	}
	return used;
}
