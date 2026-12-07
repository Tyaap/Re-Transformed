#pragma once
// Hand-written. The racer slowdown tuning (RacerSlowdownService.cpp): the weapon hit profiles by
// severity, the slow surface profiles, the position modifiers and the immunity durations. The setup
// (0x148 bytes) is one static object, RacerSlowdownService::defaultSetup, that every RacerSlowdownService
// points at. Known: the layout and the defaults (RacerSlowdownSetup::RacerSlowdownSetup, the Params
// constructors), the XML names (Serialise) and the nested class names. The per-vehicle blocks are indexed
// by the racer's drive mode (car, plane, boat). Assumed: the member names, m_blendRate (0.5, never read
// here) and that the second modifier block (only constructed) is a SlowdownModifier too. Not verified
// against the running game.

class SlXMLAttribute;

// a weapon hit's slowdown, by severity
class RacerSlowdownProfile
{
public:
	// the slowdown of one vehicle kind
	struct Params
	{
		Params();                                                   // 0x007BC6E0

		float m_decelRate;                                          // +0x0
		float m_blendRate;                                           // +0x4
		float m_duration;                                           // +0x8
		float m_minSpeedMPH;                                        // +0xC
	};

	RacerSlowdownProfile()
		: m_severity(0)
	{
	}

	void Serialise(SlXMLAttribute* parent, unsigned int flags);   // 0x007BC710

	int m_severity;                                                 // +0x0
	Params m_params[3];                                             // +0x4  car, plane, boat
};

// a slow surface's slowdown (the surface kinds 0..2)
class RacerSlowdownSurfaceProfile
{
public:
	// the slowdown of one vehicle kind
	struct Params
	{
		Params();                                                   // 0x007BC8D0

		float m_decelRate;                                          // +0x0
		float m_topSpeed;                                           // +0x4  miles per hour
	};

	RacerSlowdownSurfaceProfile()
		: m_surface(0)
	{
	}

	void Serialise(SlXMLAttribute* parent, unsigned int flags);   // 0x007BC8F0

	int m_surface;                                                  // +0x0
	Params m_params[3];                                             // +0x4  car, plane, boat
};

class RacerSlowdownSetup
{
public:
	// the weapon slowdown scale by race position: from the first place value to the last place
	// value, per vehicle kind
	class SlowdownModifier
	{
	public:
		struct Range
		{
			float m_first;                                          // +0x0
			float m_last;                                           // +0x4
		};

		SlowdownModifier()
		{
			m_vehicles[0].m_first = 1.0f;
			m_vehicles[0].m_last = 1.0f;
			m_vehicles[1].m_first = 1.0f;
			m_vehicles[1].m_last = 1.0f;
			m_vehicles[2].m_first = 1.0f;
			m_vehicles[2].m_last = 1.0f;
		}

		Range m_vehicles[3];                                        // +0x0  car, plane, boat
	};

	RacerSlowdownSetup();                                           // 0x007BCA30
	void SerialiseModifiers(SlXMLAttribute* parent, unsigned int flags, unsigned int vehicle, const char* name); // 0x007BD030
	void Serialise(SlXMLAttribute* parent, unsigned int flags);   // 0x007BD1B0

	RacerSlowdownProfile m_profiles[3];                           // +0x0   Light, Medium, Heavy
	RacerSlowdownSurfaceProfile m_surfaceProfiles[3];             // +0x9C
	unsigned int m_renderDebug;                                     // +0xF0
	float m_debugTextOriginX;                                       // +0xF4
	float m_debugTextOriginY;                                       // +0xF8
	SlowdownModifier m_modifiers;                                   // +0xFC
	SlowdownModifier m_unknown114;                                 // +0x114
	unsigned int m_applyModifiersToAI;                              // +0x12C
	unsigned int m_enableSlowdownTest;                              // +0x130
	float m_aIOnAIDuration;                                         // +0x134
	float m_aIOnHumanDuration;                                      // +0x138
	float m_humanOnAIDuration;                                      // +0x13C
	float m_humanOnHumanDuration;                                   // +0x140
	int m_slowdownProfileToTest;                                    // +0x144
};
