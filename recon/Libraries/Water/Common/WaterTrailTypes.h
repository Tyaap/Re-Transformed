#pragma once
// Hand-written: a boat's trail on the water. The render node (+0x70) draws it, the segments (a list
// of pool blocks, 0x30 cross-sections each) hold the ribbon, and the render thread fills them from
// tasks. The layout is known from the trail functions.
// Guessed: the names of the segment's five per-cross-section arrays.
#include "SlRender/Common/SlMaterial2.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "Water13Quad.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <xmmintrin.h>

class WaterTrail;

namespace SlSimdMath { class SlVector4; }

class BoatPhysics;
class Water13Simulation;
class SlRenderContext;
class WaterRenderNode;
class WaterTrailDefinitionNode;

const unsigned int kWaterTrailSegmentRows = 0x30;

#include "Libraries/Water/PcDx9/Water13Renderable_Platform.h"

struct WaterTrailSegment
{
	WaterTrailSegment();
	void Reset(const ::Water13Simulation* simulation);
	void Attach(WaterTrailSegment* previous);

	SlSimdMath::SlVector4 m_boundsMin;            // +0x000
	SlSimdMath::SlVector4 m_boundsMax;            // +0x010
	SlSimdMath::SlVector4 m_positions[kWaterTrailSegmentRows]; // +0x020
	SlSimdMath::SlVector4 m_velocities[kWaterTrailSegmentRows]; // +0x320
	SlSimdMath::SlVector4 m_lengths[kWaterTrailSegmentRows]; // +0x620 w: the ribbon's length so far
	SlSimdMath::SlVector4 m_colours[kWaterTrailSegmentRows]; // +0x920
	SlSimdMath::SlVector4 m_extras[kWaterTrailSegmentRows]; // +0xC20
	// +0xF20 what the splashes on the water are given (Water13Splash::Apply): m_cullSphere x, z
	// centre, w the squared radius; m_count the cross-sections in use; m_pPositions and
	// m_pBulges on the render thread's stack, while filling
	Water13Renderable_Platform::SimulationJobData m_job;
	const ::Water13Simulation* m_pSimulation;       // +0xF40 the water it lies on
	WaterTrailSegment* m_pNext;                     // +0xF44
	char m_unknownF48[0x8];
};

// what a water test hands back about the surface hit: a trail point there, and the water it lies on
struct __declspec(align(16)) WaterSurfaceSample
{
	Water13GridCell m_point;                      // +0x00
	::Water13Simulation* m_pSimulation;             // +0x50
};

// what a boat hands its trail each update: the two pairs of hull points and how it moves
struct __declspec(align(16)) WaterTrailEmitData
{
	Water13GridCell m_nearLeft;                   // +0x000
	Water13GridCell m_nearRight;                  // +0x050
	Water13GridCell m_farLeft;                    // +0x0A0
	Water13GridCell m_farRight;                   // +0x0F0
	::Water13Simulation* m_pSimulation;             // +0x140
	float m_speed;                                  // +0x144
	float m_sideSpeed;                              // +0x148
	float m_foam;                                   // +0x14C
	unsigned int m_active;                          // +0x150
	char m_unknown154[0xC];
};

// a vertex of the trail's ribbon, as the fill writes it
struct WaterTrailVertex
{
	float m_position[4];                            // +0x00
	float m_tangent[4];                             // +0x10
	float m_bitangent[4];                           // +0x20
	float m_extra[4];                               // +0x30
};

// the trail's render-thread part: where its ribbon lies in the shared render streams
struct WaterTrail_Platform
{
	explicit WaterTrail_Platform(class WaterTrail& trail);
	void BuildMesh(unsigned int& vertexCursor, unsigned int& indexCursor, WaterTrailVertex* vertices, unsigned short* indices);
	void Render(SlRenderContext& context);

	class WaterTrail* m_pOwner;                     // +0x00
	unsigned int m_vertexCount;                     // +0x04
	unsigned int m_firstVertex;                     // +0x08
	unsigned int m_firstIndex;                      // +0x0C
};

class WaterTrail
{
public:
	explicit WaterTrail(const char* tag);                           // 0x00462600
	~WaterTrail();                                                  // 0x004640E0

	static void OnCreateStaticData(SlRenderContext&, void*);    // 0x00462350
	static void OnDestroyStaticData(SlRenderContext&, void*);   // 0x00462510
	void Destroy();                                                 // 0x00462870
	void OnCreateTrail(SlRenderContext&, void*);                // 0x004628D0
	void OnDestroyTrail(SlRenderContext&, void*);               // 0x004629A0
	void DeleteTask(void*);                                        // 0x00462A90
	void Update(const BoatPhysics*, float);                      // 0x00462BB0
	void OnEmit(void*);                                            // 0x00462E40
	void OnUpdate(void*);                                          // 0x00463460
	void EndSegment(void*);                                        // 0x004634E0

	SlSimdMath::SlVector4 m_lastLeft;             // +0x00 of the last finished cross-section
	SlSimdMath::SlVector4 m_lastRight;            // +0x10
	SlSimdMath::SlVector4 m_lastCentre;           // +0x20
	SlSimdMath::SlVector4 m_lastAcross;           // +0x30 left to right, normalised
	char m_unknown40[0x10];
	unsigned int m_active;                          // +0x50
	float m_startAlpha;                             // +0x54
	float m_alphaSlope;                             // +0x58
	float m_lastAlpha;                              // +0x5C
	SePtr<WaterTrailDefinitionNode> m_pDefinition;          // +0x60
	WaterTrailSegment* m_pFirstSegment;           // +0x68
	WaterTrailSegment* m_pCurrentSegment;         // +0x6C
	SlSceneRef<WaterRenderNode> m_node;        // +0x70
	SlResPtr<SlMaterial2> m_pMaterial;         // +0x74
	::WaterTrail* m_pNext;                          // +0x78
	char m_unknown7C[0x4];
	WaterTrail_Platform m_platform;               // +0x80
	bool m_emitting;                                // +0x90
	char m_pad91[0x3];
	char m_unknown94[0xC];
};
