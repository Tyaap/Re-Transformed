#pragma once
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"
// Hand-written (docs/Overrides.csv: hand). The particle affectors of SlParticle: a definition
// (what an affector does, shared by the systems made from one particle system definition) and
// its instances (one per system instance, with the containers it works on this frame).
// Known: the vtables (the definition, basic, collision, turbulance and their instances), the class names (the original's vtables and destructors), the sizes (the
// allocations: definitions 0x80 / 0x90 / 0xA0 / 0xC0, instances 0x90 / 0xA0) and the members the
// constructors set and the code reads. Assumed: every member name (no symbol names them) and the
// meaning of the definition's tuning values. Not verified against the running game.
#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SePointerArray.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <xmmintrin.h>

namespace SlSimdMath { class SlVector4; }

class SlDefinitionParticleSystem;
class SlInstanceParticleSystem;
class SlInstanceParticleAffector;

// The values are the editor attributes' (SeParticleAffector_Attributes "Falloff_Mode",
// SeParticleAffector_Basic_Attributes "Force_Mode"). Guessed: the type names and the enumerator spelling.
enum SlParticleAffectorFalloffMode
{
	SlParticleAffectorFalloff_None = 0,     // NONE
	SlParticleAffectorFalloff_Default = 1,  // DEFAULT: by distance over the range
	SlParticleAffectorFalloff_DSqrd = 2     // DSQRD: by the distance squared
};

enum SlParticleAffectorForceMode
{
	SlParticleAffectorForce_Gravity = 0,    // GRAVITY
	SlParticleAffectorForce_Direction = 1,  // DIRECTION: along the affector's z axis
	SlParticleAffectorForce_Point = 2,      // POINT: away from the affector's position
	SlParticleAffectorForce_Twist = 3       // TWIST: about the affector's z axis
};

// An affector's tuning: a strength (with noise of an amplitude and speed) and how it falls off with
// distance (a kind, exponent and range). The editor node keeps a copy (SeDefinitionParticleAffectorNode
// +0xD0) that it copies whole into the definition. The falloff kind is left for the owner to set.
struct SlParticleAffectorTuning
{
	SlParticleAffectorTuning()
		: m_strength(1.0f), m_noiseAmplitude(0.0f), m_noiseSpeed(1.0f), m_falloffExponent(1.0f), m_range(1.0f), m_unknown18(1.0f),
		m_unknown1C(0xADADADAD)
	{
	}

	float m_strength;                       // +0x00
	float m_noiseAmplitude;                 // +0x04 (0: no noise)
	float m_noiseSpeed;                     // +0x08
	SlParticleAffectorFalloffMode m_falloff; // +0x0C
	float m_falloffExponent;                // +0x10
	float m_range;                          // +0x14 (the collision sphere's radius too)
	float m_unknown18;                     // +0x18
	unsigned int m_unknown1C;              // +0x1C
};

// An affector definition: its frame, its tuning, its type and the style bit of the containers it
// works on. The definition system lists it (m_pSystem's affectors).
class SlDefinitionParticleAffector
{
public:
	enum
	{
		kType_Basic = 0,
		kType_Collision = 1,
		kType_Turbulance = 2,
		kType_None = 3
	};

	SlDefinitionParticleAffector();                                 // 0x0061B7D0
	virtual ~SlDefinitionParticleAffector() {}                      // 0x005194A0 (deleting)
	virtual void Init() {}
	virtual void Shutdown() {}
	virtual SlInstanceParticleAffector* Instance(SlInstanceParticleSystem* system) = 0;
	void AddToSystem(SlDefinitionParticleSystem* system);       // 0x00529600 (inline)

	SlSimdMath::SlMatrix4 m_transform;    // +0x10
	SlParticleAffectorTuning m_tuning;    // +0x50
	int m_type;                             // +0x70 (kType_...)
	unsigned int m_styleBit;                // +0x74 (a bit of the styles' affector masks)
	SeWeakPtr<SlDefinitionParticleSystem> m_pSystem; // +0x78 (8 bytes) (the definition system listing it)
};

// A basic affector: a force of a kind (gravity, attraction...).
class SlDefinitionParticleAffector_Basic : public SlDefinitionParticleAffector
{
public:
	SlDefinitionParticleAffector_Basic();                           // 0x0061B860
	virtual SlInstanceParticleAffector* Instance(SlInstanceParticleSystem* system); // 0x0061BC60

	SlParticleAffectorForceMode m_kind;   // +0x80
	unsigned int m_unknown84;              // +0x84
	unsigned int m_unknown88;              // +0x88
	unsigned int m_unknown8C;              // +0x8C
};

// A collision affector: a shape (a plane bounded by a rectangle, or a sphere of m_range) and the
// response of the particles that hit it.
class SlDefinitionParticleAffector_Collision : public SlDefinitionParticleAffector
{
public:
	// m_shape / m_response values; enumerator names from the Collision_Shape / Collision_Type attribute enum
	// strings, type names guessed
	enum EShape
	{
		Shape_Sphere, Shape_Quad
	};
	enum EResponse
	{
		Response_Kill, Response_Reflect
	};
	SlDefinitionParticleAffector_Collision();                       // 0x005194E0
	virtual SlInstanceParticleAffector* Instance(SlInstanceParticleSystem* system);

	int m_shape;                            // +0x80
	int m_response;                         // +0x84
	float m_minX;                           // +0x88 (the plane's rectangle)
	float m_minY;                           // +0x8C
	float m_maxX;                           // +0x90
	float m_maxY;                           // +0x94
	unsigned int m_unknown98;              // +0x98
	unsigned int m_unknown9C;              // +0x9C
};

// A turbulance affector: a magnitude, the speed its noise offset moves at (added to the instance's
// velocity each update), a frequency and an offset (the instance's starting velocity) of the noise it
// adds (the editor's Magnitude, Speed, Frequency and Offset).
class SlDefinitionParticleAffector_Turbulance : public SlDefinitionParticleAffector
{
public:
	SlDefinitionParticleAffector_Turbulance();                      // 0x0061B8A0
	virtual SlInstanceParticleAffector* Instance(SlInstanceParticleSystem* system); // 0x0061BCA0

	SlSimdMath::SlVector4 m_magnitude;    // +0x80
	SlSimdMath::SlVector4 m_speed;        // +0x90
	SlSimdMath::SlVector4 m_frequency;    // +0xA0
	SlSimdMath::SlVector4 m_offset;       // +0xB0
};

// An affector of a system instance: its definition's frame (moved with the system), its system, the
// containers it works on this frame, whether it is on, the time of its noise and its strength this
// frame (the definition's, noisy, times m_scale).
class SlInstanceParticleAffector
{
public:
	SlInstanceParticleAffector();                                   // 0x0061BA80
	virtual ~SlInstanceParticleAffector() {}                        // 0x0061BB70 (deleting)
	virtual void Init(SlDefinitionParticleAffector* definition, SlInstanceParticleSystem* system); // 0x0061BBD0
	virtual void Update(float dt);                                  // 0x0061B8E0
	virtual void Shutdown();                                        // 0x0061BB30 (folded with the original's RemoveFromOwnerSystem; the nodes call it directly)
	virtual void Trigger();                                         // 0x0061BB00
	virtual void ResetVars();                                       // 0x0061BB20
	void AddToSystem(SlInstanceParticleSystem* system);         // 0x00529650 (inline)

	SlSimdMath::SlMatrix4 m_transform;    // +0x10
	SeWeakPtr<SlDefinitionParticleAffector> m_pDefinition; // +0x50 (8 bytes)
	SeWeakPtr<SlInstanceParticleSystem> m_pSystem; // +0x58 (8 bytes)
	SePointerArray m_containers;          // +0x60
	int m_enabled;                          // +0x80
	float m_time;                           // +0x84
	float m_scale;                          // +0x88
	float m_strength;                       // +0x8C
};

class SlInstanceParticleAffector_Basic : public SlInstanceParticleAffector
{
};

class SlInstanceParticleAffector_Collision : public SlInstanceParticleAffector
{
};

// A turbulance instance also moves its noise offset by a velocity.
class SlInstanceParticleAffector_Turbulance : public SlInstanceParticleAffector
{
public:
	SlInstanceParticleAffector_Turbulance()
	{
		SlSimdMath::SlVec(_mm_setzero_ps()).Store(m_velocity);
	}
	virtual void Update(float dt);                                  // 0x0061B9F0
	virtual void ResetVars();                                       // 0x0061BB50

	SlSimdMath::SlVector4 m_velocity;     // +0x90
};

#include "SlParticle/Common/SlParticleSystem.h"

// a definition affector joins a library system's list (once)
inline void SlDefinitionParticleAffector::AddToSystem(SlDefinitionParticleSystem* system)
{
	if (m_pSystem != 0)
	{
		return;
	}
	m_pSystem = system;
	m_pSystem->m_affectors.Add(this);
}

// an affector instance joins a system instance's list (once)
inline void SlInstanceParticleAffector::AddToSystem(SlInstanceParticleSystem* system)
{
	if (m_pSystem != 0)
	{
		return;
	}
	system->m_affectors.Add(this);
	m_pSystem = system;
}
