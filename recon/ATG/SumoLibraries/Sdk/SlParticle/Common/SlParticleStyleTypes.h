#pragma once
// Hand-written. The blocks a particle style is made of, shared by the library style (SlParticleStyle) and the
// editor node that fills it (SeDefinitionParticleStyleNode).
// Known from the PC binary:
// - SlParticleStyleBasics (0x50) is the first block of both SlParticleStyle and the node. Both constructors
// build it the same way (scale and colour one, no randomness, a lifetime of one, no flags, the fill
// 0xADADADAD); the node's UpdateStyle copies it with the assignment, which copies the three flag bits and
// the rest of the flags word one by one and then the word itself (the members of an anonymous union);
// - SlParticleStyleParams (0x70): constructor and assignment (the same pattern for the flag bits: three
// single bits, three 8-bit fields, two bits, three unused bits); the editor attributes name the bits
// (SeParticleStyle_Attributes.cpp) and the emitter reads the tile grid from bits 11 and 19;
// - SeParticleStyleRenderParams (0x60, in the node): constructor; the texture resource the node resolved,
// then the render settings the editor attributes name; the library style points at it;
// - SeParticleNodeRef (0x2C, in the node): a node the style uses, its name hash and its name; setting it to a
// node takes the node's name and FNV-1 hash ("NoName" for an unnamed node); the last 8 bytes are never touched.
// Guessed: the names of the four block types and of the unknown members.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <xmmintrin.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlCore/Common/SlStringT.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"

namespace SlSimdMath { class SlVector4; }

class SeDefinitionNode;
class SlTexture;

class SlParticleStyleBasics
{
public:
	SlParticleStyleBasics()
	{
		m_lifetime = 1.0f;
		m_lifetimeRandom = 0.0f;
		m_lockFlags = 0;
		const __m128 one = _mm_set1_ps(1.0f);
		const __m128 zero = _mm_setzero_ps();
		SlSimdMath::SlVec(one).Store(m_scale);
		SlSimdMath::SlVec(zero).Store(m_scaleRandom);
		SlSimdMath::SlVec(one).Store(m_colour);
		SlSimdMath::SlVec(zero).Store(m_colourRandom);
		m_unknown4C = 0xADADADAD;
	}
	SlParticleStyleBasics& operator=(const SlParticleStyleBasics& other);  // 0x005235E0

	SlSimdMath::SlVector4 m_scale;            // +0x0
	SlSimdMath::SlVector4 m_scaleRandom;      // +0x10
	SlSimdMath::SlVector4 m_colour;           // +0x20
	SlSimdMath::SlVector4 m_colourRandom;     // +0x30
	float m_lifetime;                           // +0x40
	float m_lifetimeRandom;                     // +0x44
	union                                       // +0x48
	{
		struct
		{
			unsigned int m_lockScaleAxes : 1;
			unsigned int m_lockColourChannels : 1;
			unsigned int m_asHsv : 1;
			unsigned int m_reservedLockBits : 29;
		};
		unsigned int m_lockFlags;
	};
	unsigned int m_unknown4C;                  // +0x4C
};

// m_uvMode values; enumerator names from the UVMode attribute enum strings (SeParticleStyle_Attributes),
// Guessed: the type name
enum SlParticleUVMode
{
	SlParticleUVMode_Static,
	SlParticleUVMode_Random,
	SlParticleUVMode_PerFrameRandom,
	SlParticleUVMode_Lifetime,
	SlParticleUVMode_Bounce,
};

// m_alphaMode / m_scaleMode values; enumerator names from the Alpha_Mode / Scale_Mode attribute enum strings,
// Guessed: the type name. The odd modes fade from value A to B, the even ones from B to A.
enum SlParticleFadeMode
{
	SlParticleFadeMode_None,
	SlParticleFadeMode_LinearIn,
	SlParticleFadeMode_LinearOut,
	SlParticleFadeMode_SCurveIn,
	SlParticleFadeMode_SCurveOut,
	SlParticleFadeMode_WaveInOut,
	SlParticleFadeMode_WaveOutIn,
	SlParticleFadeMode_ZeroABZero,
};

// m_blendOp values (SeInstanceParticleSystemNode::SetRenderStateBlend); enumerator names from the Render_Blend_Op
// attribute enum strings, Guessed: the type name.
enum SlParticleBlendOp
{
	SlParticleBlendOp_Mod,
	SlParticleBlendOp_Add,
	SlParticleBlendOp_Sub,
	SlParticleBlendOp_Mul,
	SlParticleBlendOp_ModAlphaAdd,
	SlParticleBlendOp_Src,
};

// m_backfaceCulling values; enumerator names from the Backface_Culling attribute enum strings, Guessed: the type name.
enum SlParticleBackfaceCulling
{
	SlParticleBackfaceCulling_Normal,
	SlParticleBackfaceCulling_Inverted,
	SlParticleBackfaceCulling_Off,
};

// m_faceMode values (SeInstanceParticleSystemNode's draw family, the velocity stretch); enumerator names from the
// FaceMode attribute enum strings, Guessed: the type name.
enum SlParticleFaceMode
{
	SlParticleFaceMode_Camera,
	SlParticleFaceMode_Velocity,
	SlParticleFaceMode_FlatXZ,
	SlParticleFaceMode_LockY,
	SlParticleFaceMode_PlaneVel,
};

// m_materialMode values (the draw technique); enumerator names from the MaterialMode attribute enum strings,
// Guessed: the type name.
enum SlParticleMaterialMode
{
	SlParticleMaterialMode_Plain,
	SlParticleMaterialMode_ScreenRGB,
	SlParticleMaterialMode_SoftParticles,
	SlParticleMaterialMode_Refraction,
};

class SlParticleStyleParams
{
public:
	SlParticleStyleParams();                                                // 0x005232E0
	SlParticleStyleParams& operator=(const SlParticleStyleParams& other);  // 0x00523660

	SlSimdMath::SlVector4 m_uvTilesRect;      // +0x0
	int m_uvMode;                               // +0x10
	float m_tileAnimStart;                      // +0x14
	float m_tileAnimDuration;                   // +0x18
	int m_alphaMode;                            // +0x1C
	float m_alphaFadeStart;                     // +0x20
	float m_alphaFadeDuration;                  // +0x24
	float m_alphaFadeValA;                      // +0x28
	float m_alphaFadeValB;                      // +0x2C
	int m_scaleMode;                            // +0x30
	float m_scaleFadeStart;                     // +0x34
	float m_scaleFadeDuration;                  // +0x38
	float m_scaleFadeValA;                      // +0x3C
	float m_scaleFadeValB;                      // +0x40
	float m_acceleration;                       // +0x44
	float m_scalePerSecond;                     // +0x48
	union                                       // +0x4C
	{
		struct
		{
			unsigned int m_tileAnimTimeAsLifetime : 1;
			unsigned int m_alphaFadeAsLifetime : 1;
			unsigned int m_scaleFadeAsLifetime : 1;
			unsigned int m_numTileAnimLoops : 8;   // tile animation loops (UV modes 3 / 4; guessed name)
			unsigned int m_numTilesX : 8;
			unsigned int m_numTilesY : 8;
			unsigned int m_alphaNoise : 1;
			unsigned int m_scaleNoise : 1;
			unsigned int m_unknownBit29 : 3;
		};
		unsigned int m_flags;
	};
	float m_alphaNoiseBase;                     // +0x50
	float m_alphaNoiseRange;                    // +0x54
	float m_alphaNoiseSpeed;                    // +0x58
	float m_scaleNoiseBase;                     // +0x5C
	float m_scaleNoiseRange;                    // +0x60
	float m_scaleNoiseSpeed;                    // +0x64
	float m_rotOffsetX;                         // +0x68
	float m_rotOffsetY;                         // +0x6C
};

class SeParticleStyleRenderParams
{
public:
	SeParticleStyleRenderParams();              // 0x00523790

	SeWeakPtr<SlTexture > m_texture;       // +0x0
	union                                       // +0x8 (the bits the editor attributes name)
	{
		unsigned int m_userDataFlags;
		struct
		{
			unsigned int m_blendOp : 4;             // "Render_Blend_Op"
			unsigned int m_faceMode : 4;            // "FaceMode"
			unsigned int m_depthWrite : 1;          // "DepthWrite"
			unsigned int m_alphaRef : 8;            // "AlphaRef"
			unsigned int m_screenRGB : 1;           // "ScreenRGB"
			unsigned int m_screenRGBAspect : 1;     // "ScreenRGBAspect"
			unsigned int m_softParticles : 1;       // "SoftParticles"
			unsigned int m_backfaceCulling : 2;     // "Backface_Culling"
			unsigned int m_tonemappingOff : 1;      // "Tonemapping Off"
			unsigned int m_litAndShadow : 1;        // "Lit & Shadow"
			unsigned int m_pixelShadow : 1;         // "Pixel-Shadow"
			unsigned int m_maxClipSizeDisabled : 1; // "MaxClipSizeDisabed"
			unsigned int m_materialMode : 4;        // "MaterialMode"
			unsigned int m_reservedBits : 2;
		} m_userData;
	};
	float m_velStretchMax;                      // +0xC
	SlSimdMath::SlVector4 m_colourAdd;        // +0x10
	SlSimdMath::SlVector4 m_colourMul;        // +0x20
	float m_screenRGBScX;                       // +0x30
	float m_screenRGBScY;                       // +0x34
	float m_softParticlesOffset;                // +0x38
	float m_softParticlesMultiply;              // +0x3C
	float m_clipNearStart;                      // +0x40
	float m_clipNearDist;                       // +0x44
	float m_clipFarStart;                       // +0x48
	float m_clipFarDist;                        // +0x4C
	float m_particleRefractionMul;              // +0x50
	float m_lightAmbientMul;                    // +0x54
	float m_lightMul;                           // +0x58
	float m_maxClipSize;                        // +0x5C
};

class SeParticleNodeRef
{
public:
	SeParticleNodeRef() : m_hash(0) {}
	void Set(SeDefinitionNode* node);         // 0x00523800

	// the node, its name hash and its name dropped (the node's constructor and loading)
	void Reset()
	{
		m_node = 0;
		m_hash = 0;
		m_name.Clear();
	}

	// a name without its hash yet (loaded from a file) gets it
	void UpdateHash()
	{
		if (m_name.m_pData != 0 && m_name.m_pData[0] != 0 && m_hash == 0)
		{
			m_hash = m_name.GetHash();
		}
	}

	SeWeakPtr<SeDefinitionNode > m_node;   // +0x0
	unsigned int m_hash;                        // +0x8
	SlStringT<char> m_name;                   // +0xC
};
