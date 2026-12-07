// The GJK / EPA convex solver (a port of Bullet's btGjkEpa2). SetShapes keeps the two shapes and
// their world transforms and works out the transforms between them: shape 1's space into shape 0's,
// and shape 0's directions into shape 1's (its translation row reset). SolveOverlaps runs GJK on the
// pair's Minkowski difference (in shape 0's space) from the line between the two centres; when the
// difference holds the origin and the depth is wanted, EPA grows the GJK simplex into a hull and
// reports its face nearest the origin: the depth, the normal and the deepest point of shape 0.
// The GJK / EPA names are Bullet's (the original's where it has them). Static tables are kept as locals,
// except projectorigin's 4-vertex index table.
// EncloseOrigin's rank-2/3 "0 < x" tests keep their zero; SolveOverlaps' zero for
// the first compare stays there until it is stored to m_distance.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "SlCollisionGjkEpa.h"
#include "SlCollisionGlobalsClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

using SlSimdMath::SlVec;
using SlSimdMath::SlVector4;

// (the Bullet tolerances: some are float constants compared as doubles)
static const double GJK_MIN_DISTANCE = 1e-4f;
static const double GJK_DUPLICATED_EPS = 1e-4f;
static const float EPA_INSIDE_EPS = 0.01f;
static const float EPA_PLANE_EPS = 1e-5f;

static inline float Dot(const SlVec& a, const SlVec& b)
{
	return SlSimdMath::Dot3(a, b).X();
}

static inline float LengthSq(const SlVec& a)
{
	return SlSimdMath::Dot3(a, a).X();
}

static inline float Length(const SlVec& a)
{
	return SlSimdMath::Sqrt(SlSimdMath::Dot3(a, a)).X();
}

static inline SlVec Cross(const SlVec& a, const SlVec& b)
{
	return SlSimdMath::Cross3(a, b);
}

static inline SlVec Negate(const SlVec& a)
{
	return a * SlSimdMath::SlVec(SlSimdMath::cMinusOne);
}

static inline float Min(float a, float b)
{
	return a < b ? a : b;
}

static inline float Max(float a, float b)
{
	return a > b ? a : b;
}

inline void MinkowskiDiff::Support0(const SlSimdMath::SlVector4& d, SlSimdMath::SlVector4& out) const
{
	static_cast<const SlCollShapeConvex*>(m_pDef->m_pShape0)->GetLocalSupporVert(d, out);
}

inline void MinkowskiDiff::Support1(const SlSimdMath::SlVector4& d, SlSimdMath::SlVector4& out) const
{
	const SlVector4 direction = SlSimdMath::TransformNormal(SlSimdMath::SlVec(SlSimdMath::cMinusOne) * SlVec(d), m_pDef->m_toShape1);
	SlVector4 vertex;
	static_cast<const SlCollShapeConvex*>(m_pDef->m_pShape1)->GetLocalSupporVert(direction, vertex);
	out = SlSimdMath::TransformPoint(SlSimdMath::SlVec(vertex), m_pDef->m_toShape0);
}

void MinkowskiDiff::Support(const SlSimdMath::SlVector4& d, SlSimdMath::SlVector4& out) const
{
	SlVector4 vertex0;
	SlVector4 vertex1;
	Support0(d, vertex0);
	Support1(d, vertex1);
	(SlSimdMath::SlVec(vertex0) - SlSimdMath::SlVec(vertex1)).Store(out);
}

void GJK::appendvertice(sSimplex& simplex, const SlSimdMath::SlVector4& v)
{
	simplex.p[simplex.rank] = 0.0f;
	simplex.c[simplex.rank] = m_free[--m_nfree];
	getsupport(v, *simplex.c[simplex.rank++]);
}

GJK::eStatus GJK::Evaluate(const MinkowskiDiff* shapearg, const SlSimdMath::SlVector4& guess)
{
	unsigned int iterations = 0;
	float sqdist = 0.0f;
	float alpha = 0.0f;
	SlVector4 lastw[4];
	unsigned int clastw = 0;
	// the solver
	m_free[0] = &m_store[0];
	m_free[1] = &m_store[1];
	m_free[2] = &m_store[2];
	m_free[3] = &m_store[3];
	m_nfree = 4;
	m_current = 0;
	m_status = Valid;
	m_shape = shapearg;
	m_distance = 0.0f;
	// the first simplex
	m_simplices[0].rank = 0;
	m_ray = SlVec(guess);
	const float sqrl = LengthSq(SlSimdMath::SlVec(m_ray));
	SlVector4 first;
	if (sqrl > 0.0f)
	{
		first = Negate(SlSimdMath::SlVec(m_ray));
	}
	else
	{
		first = SlSimdMath::SlVec(g_SlVector4_XAxis);
	}
	appendvertice(m_simplices[0], first);
	m_simplices[0].p[0] = 1.0f;
	m_ray = m_simplices[0].c[0]->w;
	sqdist = sqrl;
	lastw[0] = m_ray;
	lastw[1] = m_ray;
	lastw[2] = m_ray;
	lastw[3] = m_ray;
	// the loop
	do
	{
		const unsigned int next = 1 - m_current;
		sSimplex& cs = m_simplices[m_current];
		sSimplex& ns = m_simplices[next];
		// the origin is in the simplex
		const float rl = Length(SlSimdMath::SlVec(m_ray));
		if (rl < GJK_MIN_DISTANCE)
		{
			m_status = Inside;
			break;
		}
		// a new support point
		appendvertice(cs, Negate(SlSimdMath::SlVec(m_ray)));
		const SlVector4& w = cs.c[cs.rank - 1]->w;
		bool found = false;
		for (unsigned int i = 0; i < 4; ++i)
		{
			if (LengthSq(SlSimdMath::SlVec(w) - SlSimdMath::SlVec(lastw[i])) < GJK_DUPLICATED_EPS)
			{
				found = true;
				break;
			}
		}
		if (found)
		{
			// the same point again
			removevertice(m_simplices[m_current]);
			break;
		}
		lastw[clastw = (clastw + 1) & 3] = w;
		// no further to go
		const float omega = Dot(SlSimdMath::SlVec(m_ray), SlSimdMath::SlVec(w)) / rl;
		alpha = Max(omega, alpha);
		if (((rl - alpha) - g_CollisionGlobals.m_gjkTolerance * rl) <= 0.0)
		{
			removevertice(m_simplices[m_current]);
			break;
		}
		// the simplex's point nearest the origin
		float weights[4];
		unsigned int mask = 0;
		switch (cs.rank)
		{
		case 2:
			sqdist = projectorigin(cs.c[0]->w, cs.c[1]->w, weights, mask);
			break;
		case 3:
			sqdist = projectorigin(cs.c[0]->w, cs.c[1]->w, cs.c[2]->w, weights, mask);
			break;
		case 4:
			sqdist = projectorigin(cs.c[0]->w, cs.c[1]->w, cs.c[2]->w, cs.c[3]->w, weights, mask);
			break;
		}
		if (sqdist >= 0.0f)
		{
			// the vertices that make it the next simplex
			ns.rank = 0;
			m_ray = SlSimdMath::SlVec(g_SlVector4_Zero);
			m_current = next;
			for (unsigned int i = 0, ni = cs.rank; i < ni; ++i)
			{
				if (mask & (1 << i))
				{
					ns.c[ns.rank] = cs.c[i];
					ns.p[ns.rank++] = weights[i];
					m_ray = SlSimdMath::SlVec(m_ray) + SlSimdMath::SlVec(cs.c[i]->w) * weights[i];
				}
				else
				{
					m_free[m_nfree++] = cs.c[i];
				}
			}
			if (mask == 15)
			{
				m_status = Inside;
			}
		}
		else
		{
			removevertice(m_simplices[m_current]);
			break;
		}
		m_status = (++iterations < static_cast<unsigned int>(g_CollisionGlobals.m_gjkMaxIterations)) ? m_status : Failed;
	} while (m_status == Valid);
	m_simplex = &m_simplices[m_current];
	switch (m_status)
	{
	case Valid:
		m_distance = Length(SlSimdMath::SlVec(m_ray));
		break;
	case Inside:
		m_distance = 0.0f;
		break;
	}
	return m_status;
}

bool GJK::EncloseOrigin()
{
	switch (m_simplex->rank)
	{
	case 1:
		for (unsigned int i = 0; i < 3; ++i)
		{
			SlVector4 axis = g_SlVector4_Zero;
			axis[i] = 1.0f;
			appendvertice(*m_simplex, axis);
			if (EncloseOrigin())
			{
				return true;
			}
			removevertice(*m_simplex);
			appendvertice(*m_simplex, Negate(SlSimdMath::SlVec(axis)));
			if (EncloseOrigin())
			{
				return true;
			}
			removevertice(*m_simplex);
		}
		break;
	case 2:
	{
		const SlVector4 d = SlVec(m_simplex->c[1]->w) - SlVec(m_simplex->c[0]->w);
		for (unsigned int i = 0; i < 3; ++i)
		{
			SlVector4 axis = g_SlVector4_Zero;
			axis[i] = 1.0f;
			const SlVector4 p = Cross(SlVec(d), SlVec(axis));
			if (0.0f < LengthSq(SlSimdMath::SlVec(p)))
			{
				appendvertice(*m_simplex, p);
				if (EncloseOrigin())
				{
					return true;
				}
				removevertice(*m_simplex);
				appendvertice(*m_simplex, Negate(SlSimdMath::SlVec(p)));
				if (EncloseOrigin())
				{
					return true;
				}
				removevertice(*m_simplex);
			}
		}
	}
	break;
	case 3:
	{
		const SlVector4 n = Cross(SlVec(m_simplex->c[1]->w) - SlVec(m_simplex->c[0]->w),
			SlSimdMath::SlVec(m_simplex->c[2]->w) - SlSimdMath::SlVec(m_simplex->c[0]->w));
		if (LengthSq(SlSimdMath::SlVec(n)) > 0.0f)
		{
			appendvertice(*m_simplex, n);
			if (EncloseOrigin())
			{
				return true;
			}
			removevertice(*m_simplex);
			appendvertice(*m_simplex, Negate(SlSimdMath::SlVec(n)));
			if (EncloseOrigin())
			{
				return true;
			}
			removevertice(*m_simplex);
		}
	}
	break;
	case 4:
	{
		const SlVector4 d0 = SlVec(m_simplex->c[0]->w) - SlVec(m_simplex->c[3]->w);
		const SlVector4 d1 = SlVec(m_simplex->c[1]->w) - SlVec(m_simplex->c[3]->w);
		const SlVector4 d2 = SlVec(m_simplex->c[2]->w) - SlVec(m_simplex->c[3]->w);
		if (fabsf(det(d0, d1, d2)) > 0.0f)
		{
			return true;
		}
	}
	break;
	}
	return false;
}

float GJK::det(const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, const SlSimdMath::SlVector4& c)
{
	const float ax = a.X(), ay = a.Y(), az = a.Z();
	const float bx = b.X(), by = b.Y(), bz = b.Z();
	const float cx = c.X(), cy = c.Y(), cz = c.Z();
	return ay * bz * cx + az * bx * cy - ax * bz * cy - ay * bx * cz + ax * by * cz - az * by * cx;
}

float GJK::projectorigin(const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, float* w, unsigned int& m)
{
	const SlVec d = SlVec(b) - SlVec(a);
	const float l = LengthSq(d);
	if (l > 0.0f)
	{
		const float t = -Dot(SlVec(a), d) / l;
		if (t >= 1.0f)
		{
			w[0] = 0.0f;
			w[1] = 1.0f;
			m = 2;
			return LengthSq(SlVec(b));
		}
		else if (t <= 0.0f)
		{
			w[0] = 1.0f;
			w[1] = 0.0f;
			m = 1;
			return LengthSq(SlVec(a));
		}
		else
		{
			w[0] = 1.0f - (w[1] = t);
			m = 3;
			return LengthSq(t * d + SlVec(a));
		}
	}
	return -1.0f;
}

float GJK::projectorigin(const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, const SlSimdMath::SlVector4& c, float* w, unsigned int& m)
{
	const unsigned int imd3[] = { 1, 2, 0 };
	const SlSimdMath::SlVector4* vt[] = { &a, &b, &c };
	const SlVector4 dl[] = { SlVec(a) - SlVec(b), SlVec(b) - SlVec(c), SlVec(c) - SlVec(a) };
	const SlVector4 n = Cross(SlVec(dl[0]), SlVec(dl[1]));
	const float l = LengthSq(SlSimdMath::SlVec(n));
	if (l > 0.0f)
	{
		float mindist = -1.0f;
		float subw[2] = { 0.0f, 0.0f };
		unsigned int subm = 0;
		for (unsigned int i = 0; i < 3; ++i)
		{
			if (Dot(SlVec(*vt[i]), Cross(SlVec(dl[i]), SlVec(n))) > 0.0f)
			{
				const unsigned int j = imd3[i];
				const float subd = projectorigin(*vt[i], *vt[j], subw, subm);
				if (mindist < 0.0f || subd < mindist)
				{
					mindist = subd;
					m = static_cast<unsigned int>(((subm & 1) ? 1 << i : 0) + ((subm & 2) ? 1 << j : 0));
					w[i] = subw[0];
					w[j] = subw[1];
					w[imd3[j]] = 0.0f;
				}
			}
		}
		if (mindist < 0.0f)
		{
			const float d = Dot(SlVec(a), SlVec(n));
			const float s = 1.0f / sqrtf(l);
			const SlVec p = SlVec(n) * (d / l);
			mindist = LengthSq(p);
			m = 7;
			w[0] = Length(Cross(SlVec(dl[1]), SlVec(b) - p)) * s;
			w[1] = Length(Cross(SlVec(dl[2]), SlVec(c) - p)) * s;
			w[2] = 1.0f - (w[0] + w[1]);
		}
		return mindist;
	}
	return -1.0f;
}

float GJK::projectorigin(const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, const SlSimdMath::SlVector4& c, const SlSimdMath::SlVector4& d, float* w, unsigned int& m)
{
	static const unsigned int imd3[] = { 1, 2, 0 };
	const SlSimdMath::SlVector4* vt[] = { &a, &b, &c, &d };
	const SlVector4 dl[] = { SlVec(a) - SlVec(d), SlVec(b) - SlVec(d), SlVec(c) - SlVec(d) };
	const float vl = det(dl[0], dl[1], dl[2]);
	const bool ng = (vl * Dot(SlVec(a), Cross(SlVec(b) - SlVec(c), SlVec(a) - SlVec(b)))) <= 0.0;
	if (ng && fabsf(vl) > 0.0f)
	{
		float mindist = -1.0f;
		float subw[3] = { 0.0f, 0.0f, 0.0f };
		unsigned int subm = 0;
		for (unsigned int i = 0; i < 3; ++i)
		{
			const unsigned int j = imd3[i];
			const float s = vl * Dot(SlVec(d), Cross(SlVec(dl[i]), SlVec(dl[j])));
			if (s > 0.0f)
			{
				const float subd = projectorigin(*vt[i], *vt[j], d, subw, subm);
				if (mindist < 0.0f || subd < mindist)
				{
					mindist = subd;
					m = static_cast<unsigned int>((subm & 1 ? 1 << i : 0) + (subm & 2 ? 1 << j : 0) + (subm & 4 ? 8 : 0));
					w[i] = subw[0];
					w[j] = subw[1];
					w[imd3[j]] = 0.0f;
					w[3] = subw[2];
				}
			}
		}
		if (mindist < 0.0f)
		{
			mindist = 0.0f;
			m = 15;
			w[0] = det(c, b, d) / vl;
			w[1] = det(a, c, d) / vl;
			w[2] = det(b, a, d) / vl;
			w[3] = 1.0f - (w[0] + w[1] + w[2]);
		}
		return mindist;
	}
	return -1.0f;
}

void EPA::remove(sList& list, sFace* face)
{
	if (face->l[1])
	{
		face->l[1]->l[0] = face->l[0];
	}
	if (face->l[0])
	{
		face->l[0]->l[1] = face->l[1];
	}
	if (face == list.root)
	{
		list.root = face->l[1];
	}
	--list.count;
}

void EPA::Initialize()
{
	m_status = Failed;
	m_normal = SlSimdMath::SlVec(g_SlVector4_Zero);
	m_depth = 0.0f;
	m_nextsv = 0;
	for (unsigned int i = 0; i < 64; ++i)
	{
		append(m_stock, &m_fc_store[64 - i - 1]);
	}
}

EPA::eStatus EPA::Evaluate(GJK& gjk, const SlSimdMath::SlVector4& guess)
{
	GJK::sSimplex& simplex = *gjk.m_simplex;
	if (simplex.rank > 1 && gjk.EncloseOrigin())
	{
		// the hull's faces back to the stock
		while (m_hull.root)
		{
			sFace* f = m_hull.root;
			remove(m_hull, f);
			append(m_stock, f);
		}
		m_status = Valid;
		m_nextsv = 0;
		// the simplex turned to face outwards
		if (GJK::det(SlVector4(SlVec(simplex.c[0]->w) - SlVec(simplex.c[3]->w)),
			SlVector4(SlVec(simplex.c[1]->w) - SlVec(simplex.c[3]->w)),
			SlVector4(SlVec(simplex.c[2]->w) - SlVec(simplex.c[3]->w))) < 0.0f)
		{
			GJK::sSV* const c = simplex.c[0];
			simplex.c[0] = simplex.c[1];
			simplex.c[1] = c;
			const float p = simplex.p[0];
			simplex.p[0] = simplex.p[1];
			simplex.p[1] = p;
		}
		// the first hull
		sFace* tetra[] = { newface(simplex.c[0], simplex.c[1], simplex.c[2], true),
						  newface(simplex.c[1], simplex.c[0], simplex.c[3], true),
						  newface(simplex.c[2], simplex.c[1], simplex.c[3], true),
						  newface(simplex.c[0], simplex.c[2], simplex.c[3], true) };
		if (m_hull.count == 4)
		{
			sFace* best = findbest();
			sFace outer = *best;
			unsigned int pass = 0;
			unsigned int iterations = 0;
			bind(tetra[0], 0, tetra[1], 0);
			bind(tetra[0], 1, tetra[2], 0);
			bind(tetra[0], 2, tetra[3], 0);
			bind(tetra[1], 1, tetra[3], 2);
			bind(tetra[1], 2, tetra[2], 1);
			bind(tetra[2], 2, tetra[3], 1);
			m_status = Valid;
			for (; iterations < static_cast<unsigned int>(g_CollisionGlobals.m_epaMaxIterations); ++iterations)
			{
				if (m_nextsv < 32)
				{
					sHorizon horizon;
					GJK::sSV* w = &m_sv_store[m_nextsv++];
					bool valid = true;
					best->pass = static_cast<unsigned char>(++pass);
					gjk.getsupport(best->n, *w);
					const float wdist = Dot(SlSimdMath::SlVec(best->n), SlSimdMath::SlVec(w->w)) - best->d;
					if (wdist > g_CollisionGlobals.m_epaTolerance)
					{
						for (unsigned int j = 0; j < 3 && valid; ++j)
						{
							valid &= expand(pass, w, best->f[j], best->e[j], horizon);
						}
						if (valid && horizon.nf >= 3)
						{
							bind(horizon.cf, 1, horizon.ff, 2);
							remove(m_hull, best);
							append(m_stock, best);
							best = findbest();
							if (best->p >= outer.p)
							{
								outer = *best;
							}
						}
						else
						{
							m_status = InvalidHull;
							break;
						}
					}
					else
					{
						m_status = AccuraryReached;
						break;
					}
				}
				else
				{
					m_status = OutOfVertices;
					break;
				}
			}
			const SlVec projection = SlVec(outer.n) * outer.d;
			m_normal = outer.n;
			m_depth = outer.d;
			m_result.rank = 3;
			m_result.c[0] = outer.c[0];
			m_result.c[1] = outer.c[1];
			m_result.c[2] = outer.c[2];
			m_result.p[0] = Length(Cross(SlSimdMath::SlVec(outer.c[1]->w) - projection, SlSimdMath::SlVec(outer.c[2]->w) - projection));
			m_result.p[1] = Length(Cross(SlSimdMath::SlVec(outer.c[2]->w) - projection, SlSimdMath::SlVec(outer.c[0]->w) - projection));
			m_result.p[2] = Length(Cross(SlSimdMath::SlVec(outer.c[0]->w) - projection, SlSimdMath::SlVec(outer.c[1]->w) - projection));
			const float sum = m_result.p[0] + m_result.p[1] + m_result.p[2];
			m_result.p[0] /= sum;
			m_result.p[1] /= sum;
			m_result.p[2] /= sum;
			return m_status;
		}
	}
	// the fall back: no depth along the guess
	m_status = FallBack;
	m_normal = Negate(SlVec(guess));
	const float nl = Length(SlSimdMath::SlVec(m_normal));
	if (nl > 0.0f)
	{
		m_normal = SlSimdMath::Normalise3(SlSimdMath::SlVec(m_normal));
	}
	else
	{
		m_normal = SlSimdMath::SlVec(g_SlVector4_XAxis);
	}
	m_depth = 0.0f;
	m_result.rank = 1;
	m_result.c[0] = simplex.c[0];
	m_result.p[0] = 1.0f;
	return m_status;
}

EPA::sFace* EPA::newface(GJK::sSV* a, GJK::sSV* b, GJK::sSV* c, bool forced)
{
	if (m_stock.root)
	{
		sFace* face = m_stock.root;
		remove(m_stock, face);
		append(m_hull, face);
		face->pass = 0;
		face->c[0] = a;
		face->c[1] = b;
		face->c[2] = c;
		face->n = Cross(SlSimdMath::SlVec(b->w) - SlSimdMath::SlVec(a->w), SlSimdMath::SlVec(c->w) - SlSimdMath::SlVec(a->w));
		const float l = Length(SlSimdMath::SlVec(face->n));
		const bool v = l > g_CollisionGlobals.m_epaTolerance;
		const float scale = v ? 1.0f / l : 1.0f;
		face->p = Min(Min(Dot(SlSimdMath::SlVec(a->w), Cross(SlSimdMath::SlVec(face->n), SlSimdMath::SlVec(a->w) - SlSimdMath::SlVec(b->w))),
			Dot(SlSimdMath::SlVec(b->w), Cross(SlSimdMath::SlVec(face->n), SlSimdMath::SlVec(b->w) - SlSimdMath::SlVec(c->w)))),
			Dot(SlSimdMath::SlVec(c->w), Cross(SlSimdMath::SlVec(face->n), SlSimdMath::SlVec(c->w) - SlSimdMath::SlVec(a->w)))) * scale;
		face->p = face->p >= -EPA_INSIDE_EPS ? 0.0f : face->p;
		if (v)
		{
			face->d = Dot(SlSimdMath::SlVec(a->w), SlSimdMath::SlVec(face->n)) * scale;
			face->n = SlSimdMath::SlVec(face->n) * scale;
			if (forced || face->d >= -EPA_PLANE_EPS)
			{
				return face;
			}
			m_status = NonConvex;
		}
		else
		{
			m_status = Degenerated;
		}
		remove(m_hull, face);
		append(m_stock, face);
		return 0;
	}
	m_status = OutOfFaces;
	return 0;
}

EPA::sFace* EPA::findbest()
{
	sFace* minf = m_hull.root;
	float mind = minf->d * minf->d;
	float maxp = minf->p;
	for (sFace* f = minf->l[1]; f; f = f->l[1])
	{
		const float sqd = f->d * f->d;
		if (f->p >= maxp && sqd < mind)
		{
			minf = f;
			mind = sqd;
			maxp = f->p;
		}
	}
	return minf;
}

bool EPA::expand(unsigned int pass, GJK::sSV* w, sFace* f, unsigned int e, sHorizon& horizon)
{
	const unsigned int i1m3[] = { 1, 2, 0 };
	const unsigned int i2m3[] = { 2, 0, 1 };
	if (f->pass != pass)
	{
		const unsigned int e1 = i1m3[e];
		if ((Dot(SlSimdMath::SlVec(f->n), SlSimdMath::SlVec(w->w)) - f->d) < -static_cast<double>(EPA_PLANE_EPS))
		{
			sFace* nf = newface(f->c[e1], f->c[e], w, false);
			if (nf)
			{
				bind(nf, 0, f, e);
				if (horizon.cf)
				{
					bind(horizon.cf, 1, nf, 2);
				}
				else
				{
					horizon.ff = nf;
				}
				horizon.cf = nf;
				++horizon.nf;
				return true;
			}
		}
		else
		{
			const unsigned int e2 = i2m3[e];
			f->pass = static_cast<unsigned char>(pass);
			if (expand(pass, w, f->f[e1], f->e[e1], horizon) && expand(pass, w, f->f[e2], f->e[e2], horizon))
			{
				remove(m_hull, f);
				append(m_stock, f);
				return true;
			}
		}
	}
	return false;
}

void SlMinkowskiShapeDef::SetShapes(SlCollShape* shape0, SlCollShape* shape1)
{
	using SlSimdMath::SlVec;
	m_pShape0 = shape0;
	m_pShape1 = shape1;
	m_pTransform0 = &shape0->m_worldTransform;
	m_pTransform1 = &shape1->m_worldTransform;
	const SlSimdMath::SlMatrix4& inverse1 = shape1->GetInverseWorldTransform();
	SlSimdMath::MultiplyN(shape0->m_worldTransform, SlSimdMath::SlMatN(SlVec(inverse1.row[0]), SlVec(inverse1.row[1]),
		SlVec(inverse1.row[2]), SlVec(inverse1.row[3]))).Store(&m_toShape1.row[0].X());
	SlSimdMath::SlVec(g_SlVector4_Origin).Store(m_toShape1.row[3]);
	const SlSimdMath::SlMatrix4& inverse0 = shape0->GetInverseWorldTransform();
	SlSimdMath::MultiplyN(*m_pTransform1, SlSimdMath::SlMatN(SlVec(inverse0.row[0]), SlVec(inverse0.row[1]),
		SlVec(inverse0.row[2]), SlVec(inverse0.row[3]))).Store(&m_toShape0.row[0].X());
}

bool SlCollisionGjkEpa::SolveOverlaps(const SlMinkowskiShapeDef& shapes, Results& results, unsigned int update)
{
	SlSimdMath::SlVec(SlSimdMath::cZero).Store(results.m_witnesses[0]);
	SlSimdMath::SlVec(SlSimdMath::cZero).Store(results.m_witnesses[1]);
	results.m_status = kStatus_Separated;
	// the first search direction: along the line between the two centres, towards shape 0
	const SlVec delta = SlVec(shapes.m_pTransform1->row[3]) - SlVec(shapes.m_pTransform0->row[3]);
	SlVector4 guess;
	const float distanceSq = LengthSq(delta);
	if (distanceSq > 0.0f)
	{
		guess = Negate(SlSimdMath::Normalise3(delta));
	}
	else
	{
		guess = Negate(SlSimdMath::SlVec(g_SlVector4_XAxis));
	}
	MinkowskiDiff shape;
	shape.m_pDef = &shapes;
	GJK gjk;
	switch (gjk.Evaluate(&shape, guess))
	{
	case GJK::Inside:
	{
		if (update == 0)
		{
			return true;
		}
		EPA epa;
		if (epa.Evaluate(gjk, guess) != EPA::Failed)
		{
			// shape 0's deepest point, from the weights of the nearest face's vertices
			SlVector4 w0 = SlSimdMath::SlVec(SlSimdMath::cZero);
			for (unsigned int i = 0; i < epa.m_result.rank; ++i)
			{
				SlVector4 vertex;
				shape.Support0(epa.m_result.c[i]->d, vertex);
				w0 = SlSimdMath::SlVec(w0) + SlSimdMath::SlVec(vertex) * epa.m_result.p[i];
			}
			results.m_status = kStatus_Penetrating;
			SlSimdMath::TransformPoint(SlSimdMath::SlVec(w0), *shapes.m_pTransform0).Store(results.m_witnesses[0]);
			SlSimdMath::TransformPoint(SlSimdMath::SlVec(w0) - epa.m_depth * SlSimdMath::SlVec(epa.m_normal), *shapes.m_pTransform0).Store(results.m_witnesses[1]);
			Negate(SlSimdMath::SlVec(epa.m_normal)).Store(results.m_normal);
			results.m_distance = epa.m_depth;
			return true;
		}
		results.m_status = kStatus_EpaFailed;
	}
	break;
	case GJK::Failed:
		results.m_status = kStatus_GjkFailed;
		break;
	}
	return false;
}
