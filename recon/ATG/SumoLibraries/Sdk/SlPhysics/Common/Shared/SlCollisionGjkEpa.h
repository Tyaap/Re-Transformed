#pragma once
// Hand-written. The physics library's GJK / EPA convex solver (its own file in the original build,
// SlCollisionGJKEpa.cpp: a port of Bullet's btGjkEpa2): the pair of convex shapes it works on and
// the result of one solve. Known: the original's names (SlMinkowskiShapeDef::SetShapes,
// SlCollisionGjkEpa::SolveOverlaps and its Results), the layouts as SetShapes, SolveOverlaps and
// SlCollisionAlgorithmConvexConvex use them. Assumed: the member names (Bullet's, where it has them).
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

class SlCollShape;
class SlCollShapeConvex;

// two convex shapes as one Minkowski difference: their transforms into each other's space
class SlMinkowskiShapeDef
{
public:
	SlMinkowskiShapeDef() : m_pShape0(0), m_pShape1(0), m_pTransform0(0), m_pTransform1(0) {}

	// the two shapes (both their world transforms worked out) taken on
	void SetShapes(SlCollShape* shape0, SlCollShape* shape1);   // 0x0043E340 (the def arrives in EDI, shape1 in EAX)

	SlSimdMath::SlMatrix4 m_toShape0;                 // +0x00 shape 1's space into shape 0's
	SlSimdMath::SlMatrix4 m_toShape1;                 // +0x40 shape 0's directions into shape 1's (no translation)
	SlCollShape* m_pShape0;                           // +0x80
	SlCollShape* m_pShape1;                           // +0x84
	const SlSimdMath::SlMatrix4* m_pTransform0;       // +0x88 shape 0's world transform
	const SlSimdMath::SlMatrix4* m_pTransform1;       // +0x8C shape 1's world transform
};

class SlCollisionGjkEpa
{
public:
	enum
	{
		kStatus_Separated,
		kStatus_Penetrating,
		kStatus_GjkFailed,
		kStatus_EpaFailed
	};

	// one solve's result: the closest (or deepest) points on the two shapes, in world space
	struct Results
	{
		int m_status;                                   // +0x00
		SlSimdMath::SlVector4 m_witnesses[2];         // +0x10
		SlSimdMath::SlVector4 m_normal;               // +0x30
		float m_distance;                               // +0x40
	};

	// whether the shapes overlap (penetration depth and points worked out only when asked)
	static bool SolveOverlaps(const SlMinkowskiShapeDef& shapes, Results& results, unsigned int update);   // 0x00440790 (shapes in ECX, results in ESI)
};

// The solver's own classes (Bullet's names, the original's where it has them).

// the pair's Minkowski difference: a support point of shape 0 less one of shape 1 (in shape 0's space)
class MinkowskiDiff
{
public:
	// shape 0's support point along a direction in its space
	void Support0(const SlSimdMath::SlVector4& d, SlSimdMath::SlVector4& out) const;
	// shape 1's support point against a direction in shape 0's space, brought into shape 0's space
	void Support1(const SlSimdMath::SlVector4& d, SlSimdMath::SlVector4& out) const;
	// their difference
	void Support(const SlSimdMath::SlVector4& d, SlSimdMath::SlVector4& out) const;   // 0x0043E5A0 (this in ESI, d in EDI)

	const SlMinkowskiShapeDef* m_pDef;
};

// GJK: the simplex of the difference nearest the origin
class GJK
{
public:
	// a vertex: its search direction and its support point
	struct sSV
	{
		sSV() {}
		SlSimdMath::SlVector4 d;
		SlSimdMath::SlVector4 w;
	};

	struct sSimplex
	{
		sSV* c[4];
		float p[4];
		unsigned int rank;
	};

	enum eStatus
	{
		Valid,
		Inside,
		Failed
	};

	GJK()
	{
		Initialize();
	}

	void Initialize()
	{
		m_ray = SlSimdMath::SlVec(SlSimdMath::cZero);
		m_nfree = 0;
		m_status = Failed;
		m_current = 0;
		m_distance = 0.0f;
	}

	eStatus Evaluate(const MinkowskiDiff* shapearg, const SlSimdMath::SlVector4& guess);
	bool EncloseOrigin();

	void getsupport(const SlSimdMath::SlVector4& d, sSV& sv) const
	{
		sv.d = SlSimdMath::Normalise3(SlSimdMath::SlVec(d));
		m_shape->Support(sv.d, sv.w);
	}

	void removevertice(sSimplex& simplex)
	{
		m_free[m_nfree++] = simplex.c[--simplex.rank];
	}

	void appendvertice(sSimplex& simplex, const SlSimdMath::SlVector4& v);

	static float det(const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, const SlSimdMath::SlVector4& c);
	static float projectorigin(const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, float* w, unsigned int& m);
	static float projectorigin(const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, const SlSimdMath::SlVector4& c, float* w, unsigned int& m);
	static float projectorigin(const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, const SlSimdMath::SlVector4& c, const SlSimdMath::SlVector4& d, float* w, unsigned int& m);

	const MinkowskiDiff* m_shape;     // +0x00
	SlSimdMath::SlVector4 m_ray;                   // +0x10
	float m_distance;                   // +0x20
	sSimplex m_simplices[2];            // +0x24
	sSV m_store[4];                     // +0x70
	sSV* m_free[4];                     // +0xF0
	unsigned int m_nfree;               // +0x100
	unsigned int m_current;             // +0x104
	sSimplex* m_simplex;                // +0x108
	eStatus m_status;                   // +0x10C
};

// EPA: the hull of the difference grown from the GJK simplex to its face nearest the origin
class EPA
{
public:
	struct sFace
	{
		sFace() {}
		SlSimdMath::SlVector4 n;                   // +0x00
		float d;                        // +0x10
		float p;                        // +0x14
		GJK::sSV* c[3];                 // +0x18
		sFace* f[3];                    // +0x24
		sFace* l[2];                    // +0x30
		unsigned char e[3];             // +0x38
		unsigned char pass;             // +0x3B
	};

	struct sList
	{
		sList() : root(0), count(0) {}
		sFace* root;
		unsigned int count;
	};

	struct sHorizon
	{
		sHorizon() : cf(0), ff(0), nf(0) {}
		sFace* cf;
		sFace* ff;
		unsigned int nf;
	};

	enum eStatus
	{
		Valid,
		Touching,
		Degenerated,
		NonConvex,
		InvalidHull,
		OutOfFaces,
		OutOfVertices,
		AccuraryReached,
		FallBack,
		Failed
	};

	EPA()
	{
		Initialize();
	}

	static void bind(sFace* fa, unsigned int ea, sFace* fb, unsigned int eb)
	{
		fa->e[ea] = static_cast<unsigned char>(eb);
		fa->f[ea] = fb;
		fb->e[eb] = static_cast<unsigned char>(ea);
		fb->f[eb] = fa;
	}

	static void append(sList& list, sFace* face)
	{
		face->l[0] = 0;
		face->l[1] = list.root;
		if (list.root)
		{
			list.root->l[0] = face;
		}
		list.root = face;
		++list.count;
	}

	static void remove(sList& list, sFace* face);

	void Initialize();
	eStatus Evaluate(GJK& gjk, const SlSimdMath::SlVector4& guess);
	sFace* newface(GJK::sSV* a, GJK::sSV* b, GJK::sSV* c, bool forced);
	sFace* findbest();
	bool expand(unsigned int pass, GJK::sSV* w, sFace* f, unsigned int e, sHorizon& horizon);

	eStatus m_status;                   // +0x00
	GJK::sSimplex m_result;             // +0x04
	SlSimdMath::SlVector4 m_normal;                // +0x30
	float m_depth;                      // +0x40
	GJK::sSV m_sv_store[32];            // +0x50
	sFace m_fc_store[64];               // +0x450
	unsigned int m_nextsv;              // +0x1450
	sList m_hull;                       // +0x1454
	sList m_stock;                      // +0x145C
};
