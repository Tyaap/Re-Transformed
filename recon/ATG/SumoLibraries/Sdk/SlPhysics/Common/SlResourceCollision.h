#pragma once
// Hand-written (docs/Overrides.csv: hand). A collision resource (resource type "SlResourceCollision")
// as SeDefinitionCollisionNode finds it by its id and SeInstanceCollisionNode::CreateShape
// reads it: the shape's type and its description, whose layout the type gives:
//   0 a collision mesh (the description is the mesh resource),
//   1 a box (its half extents),
//   3 a sphere (its radius),
//   4 a cylinder along y (its half height, then its radius),
//   5 a group (a count, then the children's transforms, types and descriptions).
// Type 2 makes no shape.
//
// Known: the offsets the code reads. Assumed: every name; the header before the shape (0x18 bytes)
// is not read by this code. Not verified against the running game.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"

class SlResourceMesh;

struct SlCollisionBoxDesc
{
	float m_halfExtents[3];
};

struct SlCollisionSphereDesc
{
	float m_radius;
};

struct SlCollisionCylinderDesc
{
	float m_halfHeight;
	float m_radius;
};

struct SlCollisionGroupDesc
{
	unsigned int m_count;
	const SlSimdMath::SlMatrix4* m_pTransforms;   // +0x04, one per child
	const int* m_pTypes;                            // +0x08
	void* const* m_pShapes;                         // +0x0C the children's descriptions
};

class SlResourceCollision
{
public:
	enum
	{
		kShape_Mesh = 0,
		kShape_Box = 1,
		kShape_Sphere = 3,
		kShape_Cylinder = 4,
		kShape_Group = 5
	};

	unsigned int m_header[6];           // +0x00 the resource header (not read here)
	int m_shapeType;                    // +0x18
	void* m_pShapeData;                 // +0x1C
};
