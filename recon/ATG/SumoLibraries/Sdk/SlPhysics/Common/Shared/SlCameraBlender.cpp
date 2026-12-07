// The spherical blend eases the blend (half a sine wave from 0 to 1), moves the point looked at
// in a straight line and swings the eye around it: the directions of the two views turn into each
// other (a slerp of their orientations) while the distance to the point looked at blends. The up
// vector, the field of view and the clip planes blend linearly.
#include "SlCameraBlenderClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"

#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlAeroplane.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "SlMaths/Common/SlMathsConstants.h"

namespace
{
	// the orientation of a matrix as a quaternion (x, y, z, w): from the trace when it is
	// positive, else from the largest diagonal element
	// The same conversion as SlCameraComponentEulers.cpp's QuatFromFrame and SeSpline.cpp's FrameRotation.
	inline SlSimdMath::SlVec OrientationOf(const SlSimdMath::SlMatrix4& matrix)
	{
		const float m00 = matrix.row[0].X(), m01 = matrix.row[0].Y(), m02 = matrix.row[0].Z();
		const float m10 = matrix.row[1].X(), m11 = matrix.row[1].Y(), m12 = matrix.row[1].Z();
		const float m20 = matrix.row[2].X(), m21 = matrix.row[2].Y(), m22 = matrix.row[2].Z();
		float x, y, z, w;
		const float trace = m22 + m11 + m00;
		if (trace > 0.0f)
		{
			const float root = sqrtf(trace + 1.0f);
			const float k = 0.5f / root;
			x = k * (m12 - m21);
			y = (m20 - m02) * k;
			z = (m01 - m10) * k;
			w = root * 0.5f;
		}
		else if (m00 > m11 && m00 > m22)
		{
			const float root = sqrtf(((m00 + 1.0f) - m11) - m22);
			const float k = 0.5f / root;
			x = root * 0.5f;
			y = k * (m10 + m01);
			z = (m20 + m02) * k;
			w = (m12 - m21) * k;
		}
		else if (m11 > m22)
		{
			const float root = sqrtf(((m11 + 1.0f) - m00) - m22);
			const float k = 0.5f / root;
			x = k * (m10 + m01);
			y = root * 0.5f;
			z = (m21 + m12) * k;
			w = (m20 - m02) * k;
		}
		else
		{
			const float root = sqrtf(((m22 + 1.0f) - m00) - m11);
			const float k = 0.5f / root;
			x = k * (m20 + m02);
			y = (m21 + m12) * k;
			z = root * 0.5f;
			w = (m01 - m10) * k;
		}
		return SlSimdMath::SlVec(x, y, z, w);
	}
}

void SlCameraBlender::SphericalBlend(float t, const SlCameraInfo& from, const SlCameraInfo& to, unsigned int)
{
	using namespace SlSimdMath;
	// eased: half a sine wave from 0 to 1
	float eased = (sinf(static_cast<float>((t - 0.5f) * kPi)) + 1.0f) * 0.5f;
	if (eased >= 0.0f)
	{
		if (eased > 1.0f)
		{
			eased = 1.0f;
		}
	}
	else
	{
		eased = 0.0f;
	}
	const double rest = 1.0 - eased;
	Lerp(SlVec(from.m_lookAt), SlVec(to.m_lookAt), eased).Store(m_info.m_lookAt);

	// the distance from the eye to the point looked at, blended
	SlVector4 fromDirection;
	SlVector4 toDirection;
	fromDirection = SlVec(from.m_lookAt) - SlVec(from.m_position);
	toDirection = SlVec(to.m_lookAt) - SlVec(to.m_position);
	const float fromDistance = Sqrt(LengthSq3(SlVec(fromDirection))).X();
	const float toDistance = Sqrt(LengthSq3(SlVec(toDirection))).X();
	const float distance = static_cast<float>(rest * fromDistance + toDistance * eased);

	// the orientations of the two views, the shorter way round
	SlMatrix4 fromMatrix;
	SlMatrix4 toMatrix;
	SlMatrix4_FromDirection(&fromMatrix, fromDirection, g_SlVector4_YAxis, g_SlVector4_Origin);
	SlMatrix4_FromDirection(&toMatrix, toDirection, g_SlVector4_YAxis, g_SlVector4_Origin);
	SlVec fromOrientation = OrientationOf(fromMatrix);
	const SlVec toOrientation = OrientationOf(toMatrix);
	float cosine = Dot4(toOrientation, fromOrientation).X();
	if (0.0f > cosine)
	{
		cosine = -cosine;
		fromOrientation = -fromOrientation;
	}
	float fromWeight;
	float toWeight;
	if (static_cast<double>(cosine) < kSlerpLimit)
	{
		const float angle = acosf(cosine);
		const float invSin = 1.0f / sinf(angle);
		fromWeight = sinf(static_cast<float>(angle * rest)) * invSin;
		toWeight = sinf(angle * eased) * invSin;
	}
	else
	{
		fromWeight = static_cast<float>(rest);
		toWeight = eased;
	}
	SlVector4 blended;
	blended = Normalise4(SlVec::Splat(fromWeight) * fromOrientation + SlVec::Splat(toWeight) * toOrientation);
	const SlVector4& orientation = blended;

	// the eye: back from the point looked at along the blended orientation's forward axis
	const float x2 = orientation.X() + orientation.X();
	const float y2 = orientation.Y() + orientation.Y();
	const float z2 = orientation.Z() + orientation.Z();
	const SlVec forward(z2 * orientation.X() + y2 * orientation.W(), z2 * orientation.Y() - x2 * orientation.W(),
		1.0f - (y2 * orientation.Y() + x2 * orientation.X()), 0.0f);
	(SlVec(m_info.m_lookAt) - SlVec::Splat(distance) * forward).Store(m_info.m_position);

	Lerp(SlVec(from.m_up), SlVec(to.m_up), eased).Store(m_info.m_up);
	m_info.m_fov = static_cast<float>(to.m_fov * eased + from.m_fov * rest);
	m_info.m_nearClip = static_cast<float>(to.m_nearClip * eased + from.m_nearClip * rest);
	m_info.m_farClip = static_cast<float>(eased * to.m_farClip + from.m_farClip * rest);
}
