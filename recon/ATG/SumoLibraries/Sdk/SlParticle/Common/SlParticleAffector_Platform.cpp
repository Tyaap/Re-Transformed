#include "SlParticle/Common/SlParticleAffector_Platform.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlParticleAffectorClasses.h"
#include "SlParticleContainer.h"

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <math.h>

#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SlParticleAffector.h"
#include "SlParticle/Common/SlParticle.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"

namespace
{
	typedef SlSimdMath::SlVector4 Vec4;
	typedef SlParticleAffectorTaskData AffectorTaskData;

	const float kGravity = -9.8f;
	const float kMinCollisionStep = 0.008333334f;
}

// the falloff with distance over a range to a power (1 when there is no range)
SlSimdMath::SlVector4 GetFalloff(float distance, float range, float exponent)
{
	// one result (returned in place, no stack copy); the base clamped before it is rounded
	SlSimdMath::SlVector4 falloff;
	if (range > 0.0f)
	{
		const float f = 1.0f - distance / range > 0.0f ? 1.0f - distance / range : 0.0f;
		SlSimdMath::SlVec::Splat(static_cast<float>(pow(f, exponent))).Store(falloff);
	}
	else
	{
		SlSimdMath::SlVec(g_SlVector4_One).Store(falloff);
	}
	return falloff;
}

// where a ray (origin + t * direction) first meets a sphere; false when it misses
bool SlParticle_RaySphere(const SlSimdMath::SlVector4& origin, const SlSimdMath::SlVector4& centre, float radius, const SlSimdMath::SlVector4& direction, float* t)
{
	using namespace SlSimdMath;
	const SlVec d = SlVec(origin) - SlVec(centre);
	const float c = LengthSq3(d).X();
	const float a = LengthSq3(SlVec(direction)).X();
	const float b = Dot3(SlVec(direction), d).X() * 2.0f;
	const float discriminant = b * b - 4.0f * a * (c - radius * radius);
	if (discriminant < 0.0f)
	{
		return false;
	}
	if (discriminant > 0.0f)
	{
		if (t != 0)
		{
			const float q = 0.5f / a;
			const float root = sqrtf(discriminant);
			// the hits compared unrounded (the original keeps both on the x87 stack, no float locals)
			*t = q * (root - b) < q * (-b - root) ? q * (root - b) : q * (-b - root);
		}
		return true;
	}
	if (t != 0)
	{
		*t = b * 0.5f;
	}
	return true;
}

// the plane through three points (normal from the first two edges, then the distance)
void SlParticlePlane::FromPoints(const SlSimdMath::SlVector4& p0, const SlSimdMath::SlVector4& p1, const SlSimdMath::SlVector4& p2)
{
	using namespace SlSimdMath;
	const SlVec normal = Cross3(SlVec(p1) - SlVec(p0), SlVec(p2) - SlVec(p1));
	const SlVec unit = (1.0f / Sqrt(LengthSq3(normal)).X()) * normal;
	unit.Store(m_plane);
	SetW(unit, SlVec(g_SlVector4_Zero) - SplatX(Dot3(SlVec(p0), unit))).Store(m_plane);
}

// a point's signed distance from the plane, in every lane
void SlParticlePlane::Distance(const SlSimdMath::SlVector4& point, SlSimdMath::SlVector4* distance) const
{
	using namespace SlSimdMath;
	const SlVec d = SplatX(Dot3(SlVec(point), SlVec(m_plane)));
	d.Store(*distance);
	(SplatX(SplatW(SlVec(m_plane))) + d).Store(*distance);
}

// where a ray (from a point relative to the plane) meets it, coming from its front; false when
// it runs along it or away
int SlParticlePlane::RayIntersect(float* t, const SlSimdMath::SlVector4& origin, const SlSimdMath::SlVector4& direction) const
{
	using namespace SlSimdMath;
	const SlVec plane(m_plane);
	const SlVec approach = SplatX(Dot3(SlVec(g_SlVector4_Zero) - SlVec(direction), plane));
	const float closing = approach.X();
	if (closing < 1e-06f)
	{
		return 0;
	}
	*t = (SplatX(Dot3(SetW(SlVec(origin), SlVec(g_SlVector4_One)), plane)) / approach).X();
	return 1;
}

// the basic affector's task (data: the container, the affector): 1 when the buffer has no particles
unsigned int SlParticle_AffectorTask_Basic(void* data)
{
	using namespace SlSimdMath;
	const SlParticleContainer* const container = static_cast<const AffectorTaskData*>(data)->m_pContainer;
	const SlInstanceParticleAffector* const affector = static_cast<const AffectorTaskData*>(data)->m_pAffector;
	const float dt = container->m_dt;
	const SlDefinitionParticleAffector_Basic* const definition = static_cast<const SlDefinitionParticleAffector_Basic*>(affector->m_pDefinition.Get());
	const SlVec step(dt, dt, dt, 0.0f);
	const SlVec strength = SlVec::Splat(affector->m_strength);
	const SlParticleContainerBuffer& buffer = container->m_buffers[g_SlParticle_BufferIndex.Get()];
	if (buffer.m_streams[kStream_Age] == 0)
	{
		return 1;
	}
	const Vec4* const positions = static_cast<Vec4*>(buffer.m_streams[kStream_Position]);
	Vec4* const velocities = static_cast<Vec4*>(buffer.m_streams[kStream_Velocity]);
	Vec4* const end = velocities + buffer.m_count;
	const Vec4& centre = affector->m_transform.row[3];
	switch (definition->m_kind)
	{
	case SlParticleAffectorForce_Gravity:
	{
		const SlVec gravity = SlVec(0.0f, affector->m_strength * kGravity, 0.0f, 0.0f) * step;
		for (Vec4* v = velocities; v != end; ++v)
		{
			(gravity + SlVec(*v)).Store(*v);
		}
		return 0;
	}
	case SlParticleAffectorForce_Direction:
	{
		const SlVec force = SlVec(affector->m_transform.row[2]) * strength;
		switch (definition->m_tuning.m_falloff)
		{
		case SlParticleAffectorFalloff_None:
			for (Vec4* v = velocities; v != end; ++v)
			{
				(force * step + SlVec(*v)).Store(*v);
			}
			return 0;
		case SlParticleAffectorFalloff_Default:
		{
			const SlVec zero = SlVec::Zero();
			const Vec4* p = positions;
			for (Vec4* v = velocities; v != end; ++v, ++p)
			{
				const SlVec d = SetW(SlVec(*p) - SlVec(centre), SlVec(g_SlVector4_Zero));
				SlVec f = force;
				if ((MoveMask(CmpEq(zero, d)) & 7) != 7)
				{
					const Vec4 falloff = GetFalloff(SplatX(Sqrt(LengthSq3(d))).X(), definition->m_tuning.m_range, definition->m_tuning.m_falloffExponent);
					f = SlVec(falloff) * force;
				}
				(f * step + SlVec(*v)).Store(*v);
			}
			return 0;
		}
		case SlParticleAffectorFalloff_DSqrd:
		{
			const SlVec zero = SlVec::Zero();
			const Vec4* p = positions;
			for (Vec4* v = velocities; v != end; ++v, ++p)
			{
				const SlVec d = SetW(SlVec(*p) - SlVec(centre), SlVec(g_SlVector4_Zero));
				if ((MoveMask(CmpEq(zero, d)) & 7) != 7)
				{
					const SlVec inv = SplatX(InvLength(LengthSq3(d)));
					(inv * inv * force * step + SlVec(*v)).Store(*v);
				}
			}
			return 0;
		}
		default:
			return 0;
		}
	}
	case SlParticleAffectorForce_Point:
		switch (definition->m_tuning.m_falloff)
		{
		case SlParticleAffectorFalloff_None:
		{
			const SlVec zero = SlVec::Zero();
			const Vec4* p = positions;
			for (Vec4* v = velocities; v != end; ++v, ++p)
			{
				const SlVec d = SetW(SlVec(*p) - SlVec(centre), SlVec(g_SlVector4_Zero));
				if ((MoveMask(CmpEq(zero, d)) & 7) != 7)
				{
					const SlVec inv = SplatX(InvLength(LengthSq3(d)));
					(inv * d * strength * step + SlVec(*v)).Store(*v);
				}
			}
			return 0;
		}
		case SlParticleAffectorFalloff_Default:
		{
			const SlVec zero = SlVec::Zero();
			const Vec4* p = positions;
			for (Vec4* v = velocities; v != end; ++v, ++p)
			{
				const SlVec d = SetW(SlVec(*p) - SlVec(centre), SlVec(g_SlVector4_Zero));
				if ((MoveMask(CmpEq(zero, d)) & 7) != 7)
				{
					const SlVec inv = SplatX(InvLength(LengthSq3(d)));
					const Vec4 falloff = GetFalloff(SplatX(LengthSq3(d) * inv).X(), definition->m_tuning.m_range, definition->m_tuning.m_falloffExponent);
					(inv * d * SlVec(falloff) * strength * step + SlVec(*v)).Store(*v);
				}
			}
			return 0;
		}
		case SlParticleAffectorFalloff_DSqrd:
		{
			const SlVec zero = SlVec::Zero();
			const Vec4* p = positions;
			for (Vec4* v = velocities; v != end; ++v, ++p)
			{
				const SlVec d = SetW(SlVec(*p) - SlVec(centre), SlVec(g_SlVector4_Zero));
				if ((MoveMask(CmpEq(zero, d)) & 7) != 7)
				{
					const SlVec inv = SplatX(InvLength(LengthSq3(d)));
					(inv * inv * (inv * d) * strength * step + SlVec(*v)).Store(*v);
				}
			}
			return 0;
		}
		default:
			return 0;
		}
	case SlParticleAffectorForce_Twist:
	{
		const SlMat inverse = Inverse(SlMat(affector->m_transform));
		switch (definition->m_tuning.m_falloff)
		{
		case SlParticleAffectorFalloff_None:
		{
			const Vec4* p = positions;
			for (Vec4* v = velocities; v != end; ++v, ++p)
			{
				__declspec(align(16)) Vec4 local;
				TransformPoint(SlVec(*p), inverse).Store(local);
				__declspec(align(16)) Vec4 tangent;
				SlVec(-local.Y(), local.X(), 0.0f, 0.0f).Store(tangent);
				if (tangent.X() == 0.0f && tangent.Y() == 0.0f)
				{
					continue;
				}
				(Normalise3(TransformNormal(SlVec(tangent), affector->m_transform)) * strength * step + SlVec(*v)).Store(*v);
			}
			return 0;
		}
		case SlParticleAffectorFalloff_Default:
		{
			const SlVec zero = SlVec::Zero();
			const Vec4* p = positions;
			for (Vec4* v = velocities; v != end; ++v, ++p)
			{
				const SlVec position(*p);
				const SlVec d = SetW(position - SlVec(centre), SlVec(g_SlVector4_Zero));
				if ((MoveMask(CmpEq(zero, d)) & 7) != 7)
				{
					const Vec4 falloff = GetFalloff(SplatX(Sqrt(LengthSq3(d))).X(), definition->m_tuning.m_range, definition->m_tuning.m_falloffExponent);
					__declspec(align(16)) Vec4 local;
					TransformPoint(position, inverse).Store(local);
					const SlVec tangent = TransformNormal(SlVec(-local.Y(), local.X(), 0.0f, 0.0f), affector->m_transform);
					(Normalise3(tangent) * SlVec(falloff) * strength * step + SlVec(*v)).Store(*v);
				}
			}
			return 0;
		}
		case SlParticleAffectorFalloff_DSqrd:
		{
			const SlVec zero = SlVec::Zero();
			const Vec4* p = positions;
			for (Vec4* v = velocities; v != end; ++v, ++p)
			{
				const SlVec position(*p);
				const SlVec d = SetW(position - SlVec(centre), SlVec(g_SlVector4_Zero));
				if ((MoveMask(CmpEq(zero, d)) & 7) != 7)
				{
					const SlVec inv = SplatX(InvLength(LengthSq3(d)));
					const SlVec scale = inv * inv;
					__declspec(align(16)) Vec4 local;
					TransformPoint(position, inverse).Store(local);
					const SlVec tangent = TransformNormal(SlVec(-local.Y(), local.X(), 0.0f, 0.0f), affector->m_transform);
					(Normalise3(tangent) * scale * strength * step + SlVec(*v)).Store(*v);
				}
			}
			return 0;
		}
		default:
			return 0;
		}
	}
	default:
		return 0;
	}
}

// the collision affector's task (data: the container, the affector)
unsigned int SlParticle_AffectorTask_Collision(void* data)
{
	using namespace SlSimdMath;
	const SlParticleContainer* const container = static_cast<const AffectorTaskData*>(data)->m_pContainer;
	const SlInstanceParticleAffector* const affector = static_cast<const AffectorTaskData*>(data)->m_pAffector;
	const SlDefinitionParticleAffector_Collision* const definition = static_cast<const SlDefinitionParticleAffector_Collision*>(affector->m_pDefinition.Get());
	const SlParticleContainerBuffer& buffer = container->m_buffers[g_SlParticle_BufferIndex.Get()];
	const unsigned int count = buffer.m_count;
	if (count == 0 || buffer.m_streams[kStream_Age] == 0)
	{
		return 1;
	}
	float dt = container->m_dt;
	if (dt <= kMinCollisionStep)
	{
		dt = kMinCollisionStep;
	}
	const SlVec dtv(dt, dt, dt, 0.0f);
	const Vec4& centre = affector->m_transform.row[3];
	Vec4* const positions = static_cast<Vec4*>(buffer.m_streams[kStream_Position]);
	Vec4* const end = positions + count;
	switch (definition->m_shape)
	{
	case SlDefinitionParticleAffector_Collision::Shape_Sphere: // a sphere of the tuning range about the centre
		switch (definition->m_response)
		{
		case SlDefinitionParticleAffector_Collision::Response_Kill: // kill the particles inside
		{
			const SlVec radius = SlVec::Splat(definition->m_tuning.m_range);
			Vec4* age = static_cast<Vec4*>(buffer.m_streams[kStream_Age]);
			for (const Vec4* p = positions; p != end; ++p, ++age)
			{
				if ((MoveMask(CmpLe(SplatX(Sqrt(LengthSq3(SlVec(*p) - SlVec(centre)))), radius)) & 7) == 7)
				{
					CopyYToX(SlVec(*age)).Store(*age);
				}
			}
			return 0;
		}
		case SlDefinitionParticleAffector_Collision::Response_Reflect: // bounce off the surface
		{
			const SlVec restitution = SlVec::Splat(affector->m_strength);
			Vec4* v = static_cast<Vec4*>(buffer.m_streams[kStream_Velocity]);
			for (Vec4* p = positions; p != end; ++p, ++v)
			{
				float t = -1.0f;
				__declspec(align(16)) Vec4 move;
				(dtv * SlVec(*v)).Store(move);
				if (!SlParticle_RaySphere(*p, centre, definition->m_tuning.m_range, move, &t) || t < -1e-06f || !(t < 1.000001f))
				{
					continue;
				}
				const SlVec position = SlVec::Splat(t) * SlVec(move) + SlVec(*p);
				position.Store(*p);
				const SlVec normal = Normalise3(SetW(position - SlVec(centre), SlVec(g_SlVector4_Zero)));
				const SlVec velocity(*v);
				const SlVec direction = Normalise3(velocity);
				const SlVec reflected = direction - Dot3Splat(direction, normal) * normal * SlVec(cTwo);
				SetW(SplatX(Sqrt(LengthSq3(velocity))) * restitution * reflected, velocity).Store(*v);
				(SlVec::Splat(1.0f - t) * SplatX(Sqrt(LengthSq3(SlVec(move)))) * reflected + SlVec(*p)).Store(*p);
			}
			return 0;
		}
		default:
			return 0;
		}
	case SlDefinitionParticleAffector_Collision::Shape_Quad: // the plane of the affector's x and y axes, optionally only a rectangle of it
		switch (definition->m_response)
		{
		case SlDefinitionParticleAffector_Collision::Response_Kill: // kill the particles behind it
		{
			SlParticlePlane plane;
			__declspec(align(16)) Vec4 p1;
			__declspec(align(16)) Vec4 p2;
			(SlVec(centre) + SlVec(affector->m_transform.row[0])).Store(p1);
			(SlVec(centre) + SlVec(affector->m_transform.row[1])).Store(p2);
			plane.FromPoints(centre, p1, p2);
			Vec4* age = static_cast<Vec4*>(buffer.m_streams[kStream_Age]);
			if (definition->m_minX < definition->m_maxX && definition->m_minY < definition->m_maxY)
			{
				const SlVec zero = SlVec::Zero();
				for (const Vec4* p = positions; p != end; ++p, ++age)
				{
					const SlVec position(*p);
					__declspec(align(16)) Vec4 point;
					SetW(position, SlVec(g_SlVector4_One)).Store(point);
					__declspec(align(16)) Vec4 distance;
					plane.Distance(point, &distance);
					const SlVec d(distance);
					if ((MoveMask(CmpLt(d, zero)) & 7) == 7)
					{
						const SlVec onPlane = position - SlVec(plane.m_plane) * d - SlVec(centre);
						__declspec(align(16)) Vec4 alongX;
						Dot3Splat(onPlane, SlVec(affector->m_transform.row[0])).Store(alongX);
						if (alongX.X() < definition->m_maxX && definition->m_minX < alongX.X())
						{
							__declspec(align(16)) Vec4 alongY;
							Dot3Splat(onPlane, SlVec(affector->m_transform.row[1])).Store(alongY);
							if (alongY.X() < definition->m_maxY && definition->m_minY < alongY.X())
							{
								CopyYToX(SlVec(*age)).Store(*age);
							}
						}
					}
				}
			}
			else
			{
				const SlVec planeVector(plane.m_plane);
				const SlVec w = SplatX(SplatW(planeVector));
				const SlVec zero = SlVec::Zero();
				for (const Vec4* p = positions; p != end; ++p, ++age)
				{
					if ((MoveMask(CmpLt(w + Dot3Splat(planeVector, SlVec(*p)), zero)) & 7) == 7)
					{
						CopyYToX(SlVec(*age)).Store(*age);
					}
				}
			}
			return 0;
		}
		case SlDefinitionParticleAffector_Collision::Response_Reflect: // bounce off it
		{
			const SlVec restitution = SlVec::Splat(affector->m_strength);
			SlParticlePlane plane;
			__declspec(align(16)) Vec4 p1;
			__declspec(align(16)) Vec4 p2;
			(SlVec(centre) + SlVec(affector->m_transform.row[0])).Store(p1);
			(SlVec(centre) + SlVec(affector->m_transform.row[1])).Store(p2);
			plane.FromPoints(centre, p1, p2);
			Vec4* v = static_cast<Vec4*>(buffer.m_streams[kStream_Velocity]);
			const bool rectangle = definition->m_minX < definition->m_maxX && definition->m_minY < definition->m_maxY;
			if (rectangle)
			{
				for (Vec4* p = positions; p != end; ++p, ++v)
				{
					float t = -1.0f;
					__declspec(align(16)) Vec4 move;
					__declspec(align(16)) Vec4 relative;
					(dtv * SlVec(*v)).Store(move);
					(SlVec(*p) - SlVec(centre)).Store(relative);
					if (plane.RayIntersect(&t, relative, move) == 0 || !(t > -1e-06f) || !(t <= 1.000001f))
					{
						continue;
					}
					const SlVec position = SlVec::Splat(t) * SlVec(move) + SlVec(*p);
					position.Store(*p);
					const SlVec onPlane = position - SlVec(centre);
					__declspec(align(16)) Vec4 alongX;
					Dot3Splat(onPlane, SlVec(affector->m_transform.row[0])).Store(alongX);
					if (!(alongX.X() < definition->m_maxX && definition->m_minX < alongX.X()))
					{
						continue;
					}
					__declspec(align(16)) Vec4 alongY;
					Dot3Splat(onPlane, SlVec(affector->m_transform.row[1])).Store(alongY);
					if (!(alongY.X() < definition->m_maxY && definition->m_minY < alongY.X()))
					{
						continue;
					}
					const float remaining = 1.0f - t;
					const SlVec normal(affector->m_transform.row[2]);
					const SlVec velocity(*v);
					const SlVec direction = Normalise3(velocity);
					const SlVec reflected = direction - Dot3Splat(direction, normal) * normal * SlVec(cTwo);
					SetW(SplatX(Sqrt(LengthSq3(velocity))) * restitution * reflected, velocity).Store(*v);
					(SlVec::Splat(remaining) * SplatX(Sqrt(LengthSq3(SlVec(move)))) * reflected + SlVec(*p)).Store(*p);
				}
			}
			else
			{
				for (Vec4* p = positions; p != end; ++p, ++v)
				{
					float t = -1.0f;
					__declspec(align(16)) Vec4 move;
					__declspec(align(16)) Vec4 relative;
					(dtv * SlVec(*v)).Store(move);
					(SlVec(*p) - SlVec(centre)).Store(relative);
					if (plane.RayIntersect(&t, relative, move) == 0 || !(t > -1e-06f) || !(t <= 1.000001f))
					{
						continue;
					}
					const float remaining = 1.0f - t;
					(SlVec::Splat(t) * SlVec(move) + SlVec(*p)).Store(*p);
					const SlVec normal(affector->m_transform.row[2]);
					const SlVec velocity(*v);
					const SlVec direction = Normalise3(velocity);
					const SlVec reflected = direction - Dot3Splat(direction, normal) * normal * SlVec(cTwo);
					SetW(SplatX(Sqrt(LengthSq3(velocity))) * restitution * reflected, velocity).Store(*v);
					(SlVec::Splat(remaining) * SplatX(Sqrt(LengthSq3(SlVec(move)))) * reflected + SlVec(*p)).Store(*p);
				}
			}
			return 0;
		}
		default:
			return 0;
		}
	default:
		return 0;
	}
}

// The turbulance affector's task (ms_AffectorThreadFuncs[2]): each particle samples a 3D value
// noise lattice (the four 256-entry tables, one per lane, hashed through the
// byte tables) at the definition's offset plus the instance's
// drifting velocity and position, minus its position scaled by the definition's
// frequency; the trilinear sample times the strength, the definition's amount
// and the frame time is added to the velocity.
extern const float g_SlParticle_NoiseTable1[256] = { 0.623529f, -0.231373f, -0.945098f, -0.858824f, -0.113725f, -0.011765f, 0.145098f, 0.294118f, -0.756863f, -0.403922f, 0.168627f, 0.364706f, -0.027451f, -0.584314f, 0.121569f, -0.780392f, 0.286275f, 0.756863f, 0.709804f, 0.427451f, -0.72549f, -0.537255f, 0.011765f, 0.513726f, 0.184314f, 0.937255f, 0.529412f, 0.270588f, 0.929412f, -0.176471f, -0.333333f, -0.2f, 0.960784f, -0.301961f, 0.113725f, 0.74902f, -0.239216f, -0.670588f, 0.035294f, 0.07451f, 0.098039f, -0.960784f, -0.866667f, -0.623529f, -0.592157f, 0.615686f, 0.278431f, 1.0f, -0.090196f, -1.0f, -0.576471f, 0.552941f, -0.905882f, -0.529412f, -0.419608f, 0.027451f, 0.796078f, -0.913725f, -0.6f, 0.545098f, -0.952941f, 0.694118f, -0.388235f, 0.160784f, 0.968627f, -0.796078f, 0.87451f, 0.137255f, 0.419608f, 0.466667f, 0.372549f, 0.129412f, 0.654902f, -0.372549f, -0.647059f, -0.341176f, -0.247059f, 0.317647f, 0.6f, 0.576471f, 0.34902f, 0.388235f, -0.552941f, -0.427451f, 0.341176f, 0.898039f, -0.803922f, 0.309804f, 0.827451f, -0.701961f, -0.396078f, 0.72549f, -0.411765f, 0.976471f, 0.921569f, -0.741176f, 0.403922f, -0.121569f, -0.694118f, 0.207843f, 0.019608f, 0.686275f, -0.058824f, -0.356863f, 0.105882f, -0.882353f, 0.670588f, -0.639216f, -0.505882f, -0.294118f, -0.819608f, 0.498039f, -0.223529f, -0.968627f, 0.678431f, -0.309804f, -0.898039f, 0.741176f, -0.364706f, -0.992157f, -0.317647f, 0.32549f, -0.788235f, 0.866667f, -0.137255f, 0.984314f, -0.74902f, -0.662745f, 0.490196f, -0.035294f, 0.231373f, 0.411765f, 0.639216f, -0.921569f, -0.435294f, -0.254902f, -0.07451f, -0.811765f, -0.184314f, -0.615686f, -0.976471f, 0.764706f, 0.819608f, 0.835294f, -0.262745f, 0.435294f, 0.647059f, -0.019608f, 0.584314f, -0.764706f, 0.443137f, -0.654902f, -0.568627f, 0.45098f, 0.521569f, 0.082353f, -0.521569f, -0.098039f, 0.568627f, -0.937255f, -0.513726f, -0.458824f, -0.270588f, 0.607843f, -0.835294f, 0.396078f, -0.32549f, -0.545098f, -0.490196f, 0.631373f, 0.215686f, 0.662745f, 0.47451f, 0.247059f, 0.780392f, -0.47451f, 0.505882f, 0.701961f, -0.192157f, 0.811765f, 0.458824f, 0.482353f, -0.482353f, -0.717647f, -0.152941f, 0.560784f, -0.443137f, -0.45098f, 0.262745f, -0.160784f, -0.380392f, 0.85098f, -0.129412f, -0.215686f, 0.152941f, -0.827451f, 0.223529f, 0.537255f, -0.772549f, -0.631373f, 0.717647f, 0.2f, 0.592157f, -0.286275f, -0.890196f, -0.105882f, -0.843137f, 0.239216f, 0.858824f, 0.882353f, 0.772549f, 0.192157f, -0.498039f, -0.709804f, 0.176471f, 0.890196f, -0.87451f, -0.168627f, -0.929412f, -0.05098f, 0.913725f, 0.356863f, 0.05098f, -0.678431f, -0.043137f, 0.301961f, -0.733333f, 0.043137f, 0.945098f, -0.207843f, 0.380392f, 0.333333f, -0.066667f, 0.843137f, -0.082353f, 0.992157f, 0.254902f, 0.066667f, -0.145098f, 0.952941f, 0.090196f, 0.058824f, -0.607843f, -0.278431f, -0.466667f, 0.733333f, -0.686275f, -0.85098f, 0.788235f, 0.905882f, 0.803922f, -0.984314f, -0.003922f, -0.560784f, -0.34902f, 0.003922f }; // 0x009F4A08
extern const float g_SlParticle_NoiseTable2[256] = { -0.137255f, 0.341176f, 0.623529f, 0.866667f, -0.301961f, 0.215686f, -0.686275f, -0.819608f, 0.537255f, -0.756863f, 0.843137f, 0.835294f, 0.254902f, -0.929412f, -0.733333f, -0.019608f, 0.2f, -0.560784f, 0.568627f, 0.701961f, -0.482353f, 0.521569f, -0.74902f, -0.882353f, 0.882353f, 0.105882f, 0.07451f, 0.113725f, -0.780392f, -0.270588f, -0.701961f, 0.74902f, -0.45098f, -0.968627f, -0.607843f, -0.623529f, -0.34902f, -0.215686f, -0.835294f, -0.647059f, -0.654902f, -0.466667f, -0.105882f, -0.772549f, 0.498039f, -0.505882f, 0.717647f, -0.490196f, -0.960784f, -0.984314f, 0.270588f, -0.803922f, 0.482353f, -0.921569f, 0.301961f, 0.764706f, -0.513726f, -0.662745f, 0.811765f, -0.035294f, -0.121569f, -0.207843f, 0.772549f, -0.552941f, -0.992157f, 0.427451f, 0.670588f, -0.388235f, 0.87451f, 0.858824f, -0.458824f, 0.129412f, 0.592157f, -0.309804f, -0.247059f, 0.639216f, -0.145098f, 0.803922f, 0.819608f, 0.435294f, 0.694118f, -0.741176f, -0.827451f, -0.866667f, -0.043137f, -0.576471f, -0.403922f, -0.905882f, 0.239216f, -0.843137f, -0.945098f, -0.717647f, -0.631373f, -0.372549f, -0.333333f, -0.160784f, 0.294118f, 0.137255f, 0.34902f, -0.952941f, 0.403922f, -0.223529f, -0.498039f, 0.584314f, -0.090196f, 0.913725f, -0.098039f, 0.027451f, -0.294118f, -0.811765f, -0.443137f, 0.411765f, 0.019608f, 0.098039f, 0.184314f, 0.309804f, 0.505882f, 0.419608f, -0.082353f, 0.066667f, -0.380392f, -0.192157f, -0.278431f, 0.741176f, 0.890196f, 0.929412f, -0.066667f, 0.396078f, -0.254902f, -0.32549f, -0.317647f, 0.898039f, -0.796078f, 0.168627f, 0.003922f, 0.443137f, 0.207843f, 0.560784f, 0.631373f, -0.364706f, -0.678431f, -0.788235f, 0.145098f, -0.058824f, -0.419608f, -0.545098f, 0.529412f, 0.647059f, -0.113725f, 0.356863f, 0.654902f, 0.827451f, 0.905882f, -0.427451f, 0.458824f, 0.937255f, -0.2f, 0.945098f, -0.568627f, 0.968627f, 0.545098f, 0.976471f, 0.05098f, -0.435294f, 0.921569f, 0.72549f, 0.035294f, 0.984314f, 0.364706f, -0.184314f, 0.333333f, 0.090196f, -0.639216f, -0.152941f, -0.176471f, 0.176471f, -0.584314f, -0.898039f, -0.976471f, 0.32549f, -0.521569f, 0.043137f, -0.937255f, -0.537255f, -0.286275f, 0.160784f, -0.129412f, 0.247059f, 0.733333f, 0.058824f, 0.615686f, -0.231373f, 0.662745f, -0.47451f, 0.607843f, -0.396078f, -0.72549f, -0.670588f, -0.07451f, 0.223529f, 0.678431f, -0.592157f, 0.756863f, 0.788235f, 0.121569f, 0.952941f, 0.262745f, 0.960784f, 0.6f, -0.05098f, 0.796078f, -0.85098f, -0.341176f, 0.278431f, -0.011765f, -0.003922f, 0.192157f, 0.317647f, 0.513726f, 0.709804f, 0.576471f, 1.0f, 0.45098f, -1.0f, -0.709804f, 0.231373f, 0.152941f, -0.913725f, -0.529412f, 0.388235f, -0.168627f, 0.286275f, -0.239216f, 0.992157f, -0.027451f, -0.890196f, 0.466667f, 0.552941f, 0.082353f, -0.411765f, 0.011765f, -0.694118f, 0.686275f, 0.780392f, -0.356863f, 0.380392f, -0.262745f, 0.85098f, 0.47451f, -0.87451f, -0.764706f, 0.372549f, -0.615686f, 0.490196f, -0.858824f, -0.6f }; // 0x009F4E08
extern const float g_SlParticle_NoiseTable3[256] = { -0.843137f, -0.411765f, 0.490196f, -0.898039f, 0.576471f, 0.764706f, 0.843137f, -0.654902f, -0.066667f, 0.87451f, -0.929412f, 0.568627f, -0.552941f, -0.639216f, 0.066667f, -0.670588f, 0.058824f, -0.607843f, -0.309804f, -0.505882f, 0.356863f, -0.301961f, 0.372549f, 0.639216f, -0.247059f, 0.317647f, 0.090196f, -0.286275f, -0.090196f, -0.372549f, 0.082353f, -0.87451f, -0.270588f, -0.419608f, -0.647059f, 0.654902f, -0.976471f, 0.545098f, -0.819608f, -0.717647f, 0.160784f, -0.32549f, 0.678431f, -0.678431f, 0.819608f, 0.270588f, 0.286275f, -0.215686f, 0.027451f, 0.47451f, -0.686275f, 0.858824f, 0.866667f, 0.913725f, 0.145098f, 0.945098f, 0.905882f, -0.168627f, -0.388235f, -0.952941f, 0.827451f, 0.34902f, -0.105882f, -0.2f, 0.811765f, 0.011765f, -0.231373f, -0.992157f, -0.443137f, -0.835294f, -0.537255f, 0.176471f, -0.176471f, -0.47451f, -0.082353f, 0.411765f, 0.592157f, 0.07451f, -0.921569f, -0.152941f, -0.521569f, 0.247059f, -0.592157f, -0.945098f, -0.098039f, 0.607843f, -0.45098f, 0.396078f, -0.576471f, 0.623529f, 0.670588f, 0.772549f, -0.223529f, 0.647059f, 0.835294f, 0.278431f, -0.529412f, 0.498039f, -0.709804f, -0.788235f, -0.035294f, -0.294118f, 0.788235f, -0.72549f, -0.85098f, 0.85098f, -0.615686f, -0.011765f, 0.552941f, 0.968627f, -0.380392f, 0.615686f, 0.992157f, 0.215686f, 0.72549f, -0.858824f, -0.545098f, 0.364706f, -0.968627f, -0.866667f, 0.662745f, -0.560784f, 0.019608f, 0.890196f, 0.231373f, -0.184314f, 0.32549f, 0.960784f, 0.098039f, 0.137255f, 0.976471f, -0.631373f, -0.803922f, 0.207843f, 1.0f, -0.780392f, -0.145098f, -0.694118f, 0.05098f, 0.294118f, -0.733333f, -0.192157f, -0.129412f, 0.466667f, -0.317647f, 0.105882f, 0.435294f, 0.113725f, -0.584314f, 0.929412f, -0.34902f, -0.913725f, 0.984314f, -0.160784f, 0.756863f, -0.435294f, 0.341176f, 0.458824f, -0.003922f, -0.741176f, -0.427451f, -0.482353f, 0.529412f, 0.717647f, -0.458824f, -1.0f, -0.333333f, 0.537255f, -0.07451f, 0.952941f, -0.019608f, 0.419608f, -0.74902f, -0.623529f, 0.6f, -0.905882f, 0.2f, -0.764706f, -0.043137f, -0.937255f, 0.388235f, 0.45098f, 0.152941f, 0.223529f, -0.882353f, 0.694118f, 0.701961f, 0.780392f, -0.278431f, -0.490196f, 0.882353f, 0.192157f, 0.686275f, -0.262745f, 0.796078f, -0.113725f, 0.709804f, -0.254902f, -0.466667f, -0.772549f, -0.6f, -0.058824f, 0.168627f, -0.796078f, -0.984314f, -0.05098f, 0.521569f, 0.482353f, 0.741176f, 0.803922f, -0.121569f, 0.898039f, 0.921569f, 0.937255f, 0.003922f, 0.403922f, 0.333333f, 0.631373f, 0.121569f, 0.184314f, -0.356863f, -0.207843f, -0.890196f, -0.960784f, 0.380392f, -0.568627f, -0.811765f, -0.756863f, 0.505882f, 0.301961f, 0.254902f, -0.662745f, 0.427451f, 0.513726f, -0.137255f, 0.239216f, -0.364706f, -0.701961f, 0.262745f, -0.403922f, 0.309804f, 0.035294f, 0.443137f, 0.043137f, -0.341176f, -0.513726f, 0.733333f, -0.239216f, 0.74902f, -0.027451f, -0.396078f, -0.498039f, 0.584314f, 0.129412f, -0.827451f, 0.560784f }; // 0x009F5208
extern const unsigned char g_SlParticle_NoiseHashY[0x100] =
{
	0x9C, 0x4F, 0x58, 0x4A, 0xB5, 0xC2, 0xFE, 0x49, 0x18, 0xFF, 0x59, 0x00, 0x22, 0x3B, 0xF4, 0xA2,
	0x2E, 0x36, 0x06, 0x77, 0xB6, 0x6A, 0x7A, 0x24, 0xD0, 0x44, 0xD1, 0x4E, 0x35, 0x83, 0x91, 0x80,
	0x56, 0x23, 0x73, 0x3E, 0x13, 0x8D, 0x5E, 0x84, 0x96, 0x3D, 0xCD, 0x02, 0x39, 0xDE, 0x8F, 0x90,
	0xA3, 0x64, 0xE3, 0xC5, 0xE2, 0x53, 0x8E, 0x55, 0x5D, 0xBE, 0x46, 0xA4, 0x9A, 0x62, 0x15, 0x43,
	0x7E, 0x82, 0xD5, 0x0D, 0xD8, 0xC6, 0x92, 0xC7, 0xCB, 0x03, 0xE5, 0xE7, 0xB8, 0xEB, 0xAC, 0xED,
	0x11, 0x9D, 0x04, 0x8A, 0x7B, 0x42, 0xB9, 0xD3, 0x1A, 0x16, 0x52, 0xEE, 0x0F, 0x31, 0xB0, 0x76,
	0xF5, 0x3F, 0x6D, 0x99, 0xF7, 0xDB, 0x71, 0x01, 0x65, 0x29, 0x10, 0x33, 0x9E, 0x1D, 0x89, 0x69,
	0xEC, 0x74, 0xBD, 0xDD, 0x88, 0xB4, 0x6F, 0xE9, 0x3A, 0xB3, 0xCA, 0xD2, 0x7D, 0xC8, 0xCF, 0xA0,
	0x1B, 0x27, 0xBC, 0xEA, 0xB2, 0xE4, 0xF1, 0xF8, 0x0C, 0x2C, 0x30, 0x26, 0x68, 0xE1, 0x20, 0xE8,
	0x4D, 0x3C, 0x1F, 0x67, 0xD7, 0x8B, 0x08, 0x2B, 0x0B, 0xC0, 0x50, 0xC9, 0x38, 0x0E, 0x12, 0x17,
	0x78, 0x28, 0xA5, 0xD9, 0x0A, 0xEF, 0x75, 0xF9, 0x63, 0xFA, 0x6E, 0x5F, 0xA9, 0x1C, 0xAF, 0xDF,
	0x7F, 0x94, 0xB7, 0x32, 0xBB, 0xE0, 0x81, 0x7C, 0xF0, 0x4B, 0x66, 0x60, 0x57, 0xF2, 0x9F, 0xF3,
	0x98, 0xAB, 0x25, 0x4C, 0xAA, 0x21, 0x37, 0x34, 0x8C, 0x1E, 0xBF, 0x5C, 0x97, 0xC3, 0x61, 0x95,
	0xAD, 0x41, 0xCC, 0x47, 0x70, 0xC4, 0x40, 0xFB, 0x2F, 0x87, 0x05, 0x5B, 0xA8, 0x72, 0x2D, 0x6C,
	0xA7, 0xA1, 0x5A, 0xFC, 0xCE, 0x07, 0x79, 0x86, 0xA6, 0x9B, 0x85, 0x19, 0xE6, 0xD4, 0xC1, 0xDA,
	0xF6, 0xFD, 0x93, 0x54, 0xBA, 0x45, 0x51, 0x14, 0x09, 0xB1, 0xDC, 0xD6, 0x6B, 0x2A, 0x48, 0xAE,
};    // 0x009F5608
extern const unsigned char g_SlParticle_NoiseHashZ[256] = { 19, 125, 215, 234, 254, 111, 73, 255, 1, 209, 147, 52, 20, 80, 208, 157, 179, 40, 184, 98, 36, 155, 15, 7, 86, 102, 127, 72, 151, 100, 42, 163, 178, 197, 38, 189, 191, 68, 21, 112, 141, 207, 235, 134, 242, 44, 133, 202, 243, 48, 89, 201, 0, 247, 213, 96, 220, 173, 62, 43, 6, 25, 65, 166, 227, 120, 246, 26, 51, 124, 84, 182, 224, 172, 31, 206, 153, 37, 55, 159, 152, 99, 75, 186, 16, 2, 11, 129, 223, 140, 66, 244, 9, 118, 115, 70, 204, 56, 30, 17, 123, 194, 92, 33, 187, 169, 91, 94, 156, 203, 198, 160, 237, 161, 229, 101, 117, 122, 77, 231, 238, 69, 250, 218, 105, 121, 71, 64, 188, 5, 95, 144, 24, 3, 114, 143, 41, 180, 130, 195, 18, 132, 183, 217, 93, 67, 27, 126, 57, 8, 49, 60, 221, 181, 164, 35, 131, 13, 59, 168, 150, 175, 136, 29, 171, 113, 58, 230, 216, 116, 190, 225, 53, 145, 233, 148, 28, 85, 45, 158, 185, 47, 76, 97, 103, 196, 107, 90, 226, 88, 236, 78, 167, 222, 109, 239, 83, 240, 248, 50, 177, 81, 249, 128, 22, 251, 199, 162, 34, 205, 170, 149, 165, 228, 39, 232, 245, 212, 252, 54, 135, 176, 193, 4, 146, 12, 87, 219, 138, 110, 214, 139, 82, 104, 142, 63, 23, 137, 174, 108, 210, 154, 200, 74, 10, 79, 119, 241, 253, 192, 32, 61, 14, 211, 106, 46 }; // 0x009F5708

unsigned int SlParticle_AffectorTask_Turbulance(void* data)
{
	using namespace SlSimdMath;
	const SlParticleContainer* const container = static_cast<const AffectorTaskData*>(data)->m_pContainer;
	const SlInstanceParticleAffector_Turbulance* const affector = static_cast<const SlInstanceParticleAffector_Turbulance*>(static_cast<const AffectorTaskData*>(data)->m_pAffector);
	const SlDefinitionParticleAffector_Turbulance* const definition = static_cast<const SlDefinitionParticleAffector_Turbulance*>(affector->m_pDefinition.Get());
	const SlParticleContainerBuffer& buffer = container->m_buffers[g_SlParticle_BufferIndex.Get()];
	const unsigned int count = buffer.m_count;
	if (count == 0 || buffer.m_streams[kStream_Age] == 0)
	{
		return 1;
	}
	const Vec4* position = static_cast<Vec4*>(buffer.m_streams[kStream_Position]);
	Vec4* const velocities = static_cast<Vec4*>(buffer.m_streams[kStream_Velocity]);
	const float dt = container->m_dt;
	const SlVec scale = SlVec::Splat(affector->m_strength) * SlVec(definition->m_magnitude) * SlVec::Splat(dt);
	const SlVec offset = SlVec(definition->m_offset) + SlVec(affector->m_velocity) + SlVec(affector->m_transform.row[3]);
	for (Vec4* velocity = velocities; velocity != velocities + count; ++velocity, ++position)
	{
		Vec4 sample;
		(offset - SlVec(*position) * SlVec(definition->m_frequency)).Store(sample);
		const float floorX = static_cast<float>(floor(sample.X()));
		const float floorY = static_cast<float>(floor(sample.Y()));
		const float floorZ = static_cast<float>(floor(sample.Z()));
		const float fx = sample.X() - floorX;
		const float fy = sample.Y() - floorY;
		const float fz = sample.Z() - floorZ;
		const int x0 = static_cast<int>(floorX);
		const int x1 = static_cast<int>(floorX + 1.0f);
		const int y0 = static_cast<int>(floorY);
		const int y1 = static_cast<int>(floorY + 1.0f);
		const int z0 = static_cast<int>(floorZ);
		const int z1 = static_cast<int>(floorZ + 1.0f);
		const int h00 = z0 + y0 + g_SlParticle_NoiseHashY[y0 & 0xFF] + g_SlParticle_NoiseHashZ[z0 & 0xFF];
		const int h10 = z0 + y1 + g_SlParticle_NoiseHashY[y1 & 0xFF] + g_SlParticle_NoiseHashZ[z0 & 0xFF];
		const int h11 = z1 + y1 + g_SlParticle_NoiseHashY[y1 & 0xFF] + g_SlParticle_NoiseHashZ[z1 & 0xFF];
		const int h01 = z1 + y0 + g_SlParticle_NoiseHashY[y0 & 0xFF] + g_SlParticle_NoiseHashZ[z1 & 0xFF];
		const unsigned int i000 = (x0 + h00) & 0xFF;
		const unsigned int i100 = (x1 + h00) & 0xFF;
		const unsigned int i010 = (x0 + h10) & 0xFF;
		const unsigned int i110 = (x1 + h10) & 0xFF;
		const unsigned int i001 = (x0 + h01) & 0xFF;
		const unsigned int i101 = (x1 + h01) & 0xFF;
		const unsigned int i011 = (x0 + h11) & 0xFF;
		const unsigned int i111 = (x1 + h11) & 0xFF;
		const SlVec l000(g_SlParticle_NoiseTable[i000], g_SlParticle_NoiseTable1[i000], g_SlParticle_NoiseTable2[i000], g_SlParticle_NoiseTable3[i000]);
		const SlVec l100(g_SlParticle_NoiseTable[i100], g_SlParticle_NoiseTable1[i100], g_SlParticle_NoiseTable2[i100], g_SlParticle_NoiseTable3[i100]);
		const SlVec l010(g_SlParticle_NoiseTable[i010], g_SlParticle_NoiseTable1[i010], g_SlParticle_NoiseTable2[i010], g_SlParticle_NoiseTable3[i010]);
		const SlVec l110(g_SlParticle_NoiseTable[i110], g_SlParticle_NoiseTable1[i110], g_SlParticle_NoiseTable2[i110], g_SlParticle_NoiseTable3[i110]);
		const SlVec l001(g_SlParticle_NoiseTable[i001], g_SlParticle_NoiseTable1[i001], g_SlParticle_NoiseTable2[i001], g_SlParticle_NoiseTable3[i001]);
		const SlVec l101(g_SlParticle_NoiseTable[i101], g_SlParticle_NoiseTable1[i101], g_SlParticle_NoiseTable2[i101], g_SlParticle_NoiseTable3[i101]);
		const SlVec l011(g_SlParticle_NoiseTable[i011], g_SlParticle_NoiseTable1[i011], g_SlParticle_NoiseTable2[i011], g_SlParticle_NoiseTable3[i011]);
		const SlVec l111(g_SlParticle_NoiseTable[i111], g_SlParticle_NoiseTable1[i111], g_SlParticle_NoiseTable2[i111], g_SlParticle_NoiseTable3[i111]);
		const SlVec front = Lerp(Lerp(l000, l100, fx), Lerp(l010, l110, fx), fy);
		const SlVec back = Lerp(Lerp(l001, l101, fx), Lerp(l011, l111, fx), fy);
		(Lerp(front, back, fz) * scale + SlVec(*velocity)).Store(*velocity);
	}
	return 0;
}
