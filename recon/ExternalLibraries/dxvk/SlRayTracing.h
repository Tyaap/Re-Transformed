#pragma once
// Not in the original game: rays traced by the graphics card's ray tracing hardware (Vulkan ray queries, the same on AMD's,
// NVIDIA's and Intel's), in DXVK's command buffers. Only the 64-bit build has it, and only on a device made while it was
// chosen. The rays go through a scene of meshes, each kept on the GPU in a form fast to trace (an acceleration structure).

struct IDirect3DDevice9;
struct IDirect3DBaseTexture9;
struct IDirect3DTexture9;
struct IDirect3DVertexBuffer9;
class SlRayMesh;

enum SlRayPosition
{
	kSlRayPosition_Float3,
	kSlRayPosition_Half4,
};

// what a vertex adds to the look of the surface a ray meets
struct SlRayVertex
{
	float m_texCoords[2];
	unsigned int m_normal;        // x, y, z from the lowest byte, 127 for 1
	unsigned int m_colour;        // red, green, blue from the lowest byte, 255 for 1
};

struct SlRayMeshSource
{
	const void* m_pPositions;     // the first vertex's position; 0 when the vertices move (SlRayMove)
	unsigned int m_format;        // SlRayPosition
	unsigned int m_offset;        // of the position in a vertex that moves
	unsigned int m_stride;
	unsigned int m_vertexCount;
	const void* m_pIndices;
	unsigned int m_indexSize;     // 2 or 4 bytes
	unsigned int m_indexCount;    // three a triangle
	const SlRayVertex* m_pLook;   // of each vertex, for a texture with holes and for what is reflected; 0 without
	float m_texCoordsPerUnit;     // how far the texture coordinates go over one unit of it, on average
};

enum SlRayKind
{
	kSlRayKind_Sun = 1,           // it casts shadows
	kSlRayKind_Around = 2,        // it is drawn, and keeps light from all around from what is near it
	kSlRayKind_Mirror = 4,        // it is drawn, and reflected
	kSlRayKind_Still = 8,         // it is drawn, and light bounces off it: not what moves, the light would waver where it passes
	kSlRayKind_StillSun = 16,     // it casts shadows, and doesn't move either
};

// one mesh somewhere in the scene
struct SlRayInstance
{
	SlRayMesh* m_pMesh;
	float m_transform[12];        // three rows, for column vectors
	bool m_mirrored;              // the transform turns the triangles over
	bool m_twoSided;              // its triangles stop the sun's light whichever way they face
	IDirect3DTexture9* m_pTexture;  // nothing is there where its alpha is below m_threshold; 0: without holes
	bool m_clamped;               // the texture's edges go on beyond it, instead of the texture repeating
	float m_threshold;
	float m_texTransform[6];      // two rows, for (u, v, 1)
	unsigned int m_kinds;         // SlRayKind: the rays it is there for
	// for what is reflected:
	IDirect3DTexture9* m_pColour; // its colour, times the one below; 0: only that
	bool m_colourClamped;
	bool m_colourSrgb;
	float m_colour[3];
	IDirect3DTexture9* m_pPaint;  // a car's: its colour by the way it faces, and m_pColour lies over that as far as its alpha says; 0: none
	bool m_paintSphere;           // the texture is a picture of a ball, else it goes from what faces the eye to what is seen from the side
	bool m_unlit;                 // it is as bright as that, whatever the light
};

// a mesh whose vertices have moved
struct SlRayMove
{
	SlRayMesh* m_pMesh;
	IDirect3DVertexBuffer9* m_pVertices;
};

// The scene a view is of, and the sun's shadows on what it shows: for each pixel of the mask 1 where its surface sees the sun, 0 where a mesh is
// between them. A mesh's triangles stop light only where they face it, as the shadow maps' do.
struct SlRayView
{
	IDirect3DTexture9* m_pDepth;  // the scene's depth
	IDirect3DTexture9* m_pNormals;  // the scene's, along the view's axes, from 0 to 1
	IDirect3DTexture9* m_pMask;   // a render target of the same size; 0: no shadows, only the scene for the occlusion
	unsigned int m_width;
	unsigned int m_height;
	float m_eye[3];
	float m_right[3];             // the direction through a pixel, going one unit along the view: forward + x right + y up,
	float m_up[3];                // x and y from -1 to 1 over the picture
	float m_forward[3];
	float m_depthScale[2];        // the distance along the view: [1] / (depth - [0])
	float m_light[3];             // towards the sun
	float m_softness;             // the sun's radius in the sky, as a tangent: how fast edges widen; 0: sharp edges
	const SlRayInstance* m_pInstances;
	unsigned int m_instanceCount;
	const SlRayMove* m_pMoves;
	unsigned int m_moveCount;
};

// How much of the light from all around reaches what the same view shows (ambient occlusion): for each pixel of the target a
// noisy share, the same noise every 4 by 4 pixels, to be blurred over as many. Goes by the last SlRayTracing_DrawView.
struct SlRayOcclusion
{
	IDirect3DTexture9* m_pNormals;  // the scene's, along the view's axes, from 0 to 1
	IDirect3DTexture9* m_pTarget;   // a render target of the view's size
	float m_radius;                 // only what is this near counts, less the farther it is
	unsigned int m_quality;         // 1 to 3: 1, 2 or 4 rays a pixel
};

// a light in the scene, which shines from a point: as far as m_fade[0] in full, then less and less over m_fade[1] by the power m_fade[2],
// and by the power m_cone[2] of how far the cosine of the angle from its direction is over m_cone[0], times m_cone[1]
struct SlRayLamp
{
	float m_position[3];
	float m_direction[3];
	float m_colour[3];
	float m_fade[3];
	float m_cone[3];
	unsigned int m_still;           // it stays as it is, and its light bounces: with the others' the light would waver
};

// what lights the scene: the sun, the light from all around, the light in three volumes and the lamps
struct SlRayLights
{
	float m_sun[3];
	float m_ambient[3];
	IDirect3DBaseTexture9* m_pBounced[3];  // 0: none
	float m_bounced[3];             // what they are times
	float m_bouncedFrom[3];         // the box they are of
	float m_bouncedTo[3];
	const SlRayLamp* m_pLamps;
	unsigned int m_lampCount;
	bool m_lampShadows;             // what is in the way of a lamp's light keeps it away
};

// What the same view shows is reflected: for each second pixel both ways the colour of what its ray meets and how far away
// that is, 0 where it meets nothing, -1 where there is no ray. As the scene shows it where it does; else lit as the scene is,
// with the light in the probes of SlRayBounced, when they were drawn, instead of the volumes'. Goes by the last SlRayTracing_DrawView.
struct SlRayReflections
{
	IDirect3DTexture9* m_pRays;     // the way each pixel's ray goes, and how far along the view the pixel is; 0: no ray
	IDirect3DTexture9* m_pColour;   // the scene
	IDirect3DTexture9* m_pTarget;   // a render target half as wide and high, rounded up
	SlRayLights m_lights;
};

// What the same view shows on what shines, drawn into its picture: what each pixel's ray meets, as for the water, in place of what the
// materials' cube maps have there. Where it meets nothing those stay. Goes by the last SlRayTracing_DrawView.
struct SlRayShine
{
	IDirect3DTexture9* m_pShine;    // the rays, the cube maps' colours and how much they count (SlRayTracedShine.h)
	IDirect3DTexture9* m_pTarget;   // the lit scene, a 16 bit float render target of the view's size
	SlRayLights m_lights;
};

// The light of lamps, added to the picture of the same view as far as nothing is between them and what they light. How they light it is the
// game's: it has drawn that into a picture of its own. Goes by the last SlRayTracing_DrawView.
struct SlRayLampLight
{
	IDirect3DTexture9* m_pTarget;   // the scene with the other light in it, a 16 bit float render target of the view's size
	IDirect3DTexture9* m_pNormals;  // along the view's axes, from 0 to 1
	IDirect3DTexture9* m_pLight;    // the lamps' light without shadows
	SlRayLights m_lights;           // only the lamps
};

// The light the scene gives itself, added to the picture of the same view. It is kept in probes, on kLevels grids around the camera of
// kAcross x kHigh x kAcross cells, each grid's farther apart; the rays of some of them are traced for each picture. Where a grid's probe is
// stays the same while the camera moves, so that only the cells that come into it are new.
struct SlRayProbe
{
	unsigned int m_index;           // the grid's first + (z * kHigh + y) * kAcross + x, each the cell's modulo the grid's size
	enum { kHow_Always, kHow_Fresh, kHow_IfNear };
	unsigned int m_how;             // kHow_Fresh: nothing is known there yet; kHow_IfNear: only when something was near it the last time
};
struct SlRayBounced
{
	enum { kViews = 4, kLevels = 3, kAcross = 32, kHigh = 16, kProbes = kAcross * kHigh * kAcross };
	IDirect3DTexture9* m_pTarget;   // the scene with the other light in it, a 16 bit float render target of the view's size
	IDirect3DTexture9* m_pNormals;  // along the view's axes, from 0 to 1, and how sharp the shine is
	IDirect3DTexture9* m_pColour;   // the surfaces' colours' square roots, and how much they shine
	float m_diffuse[4];             // what the volumes are times; the fourth how much the colours count
	float m_specular[4];
	SlRayLights m_lights;
	float m_sky[4][3];              // where a ray meets nothing: [0] + [1] x + [2] y + [3] z of its direction
	unsigned int m_view;            // whose probes, less than kViews
	bool m_empty;                   // what is in them no longer counts
	int m_corners[kLevels][3];      // the first cells of the grids
	const SlRayProbe* m_pProbes;    // those to trace
	unsigned int m_probeCount;
	unsigned int m_quality;         // 1: worked out for a quarter of the pixels, and for the others where those around them don't tell; 2: for all
	float m_settle;                 // the part of the way from the light shown to what was traced last that it goes now
};
// (how far apart each level's probes are)
extern const float g_SlRayTracing_probeSpacing[SlRayBounced::kLevels];

// what the last picture took, for the test log
struct SlRayStats
{
	unsigned int m_meshes;        // made and not released
	unsigned int m_triangles;     // in them
	unsigned int m_kilobytes;     // of their acceleration structures
	unsigned int m_instances;
	unsigned int m_built;         // meshes built in all
};
// and the GPU's time over the pictures since the last call, in ms each: the meshes built, the scene, the shadows' rays,
// their soft edges, the occlusion, the reflections, the bounced light, what shines, the lamps, the water's shadows
void SlRayTracing_TakeTimes(double times[10]);
extern SlRayStats g_SlRayTracing_stats;

// before the Vulkan device is made: whether it is to trace rays
void SlRayTracing_Choose(bool wanted);
bool SlRayTracing_IsChosen();
bool SlRayTracing_IsAvailable();

// (0 when it can't be made)
SlRayMesh* SlRayTracing_CreateMesh(IDirect3DDevice9* device, const SlRayMeshSource& source);
void SlRayTracing_ReleaseMesh(SlRayMesh*& mesh);

// false when it can't: the mask is left as it was
bool SlRayTracing_DrawView(IDirect3DDevice9* device, const SlRayView& view);
bool SlRayTracing_DrawOcclusion(IDirect3DDevice9* device, const SlRayOcclusion& occlusion);
bool SlRayTracing_DrawReflections(IDirect3DDevice9* device, const SlRayReflections& reflections);
bool SlRayTracing_DrawBounced(IDirect3DDevice9* device, const SlRayBounced& bounced);
bool SlRayTracing_DrawShine(IDirect3DDevice9* device, const SlRayShine& shine);
bool SlRayTracing_DrawLamps(IDirect3DDevice9* device, const SlRayLampLight& light);
// how much of the sun shines on water: rays as SlRayReflections::m_pRays, the target a one or more channel render target of the view's size
bool SlRayTracing_DrawWater(IDirect3DDevice9* device, IDirect3DTexture9* rays, IDirect3DTexture9* target);
