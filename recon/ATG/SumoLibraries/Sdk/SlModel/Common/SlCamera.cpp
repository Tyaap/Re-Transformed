// Set builds the projection matrix from the camera's projection (the projection type, the
// handedness, then the field of view, aspect, near and far) and hands it to the model library.
// BuildProjectionMatrix takes the handedness and the matrix; it is written as a static
// member. Which of the two is the type and which the handedness is a guess.
#include "SlMemory/Common/SlMemory.h"
#include "SlCamera.h"
#include "SlModelLibrary.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlMatrixStack.h"
#include <math.h>

class SlRenderContext;

void SlCamera::Set(SlRenderContext& context)
{
	SlSimdMath::SlMatrix4 projection;
	BuildProjectionMatrix(projection, m_fovY, m_aspect, m_near, m_far, m_projectionType, m_handedness);
	SlModelLibrary::SetProjectionMatrix(context, projection);
}

// On the matrix stack: a unit matrix, then the perspective (type 0) or orthographic projection of
// the handedness (0 right-handed). The orthographic values are the half height, the aspect, near, far.
void SlCamera::BuildProjectionMatrix(SlSimdMath::SlMatrix4& out, float fovY, float aspect, float nearPlane, float farPlane, int type, int handedness)
{
	SlSimdMath::SlMatrixStack::PushUnitMatrix();
	if (type == 0)
	{
		if (handedness == 0)
		{
			SlSimdMath::SlMatrixStack::PerspectiveMatrixRH(fovY, aspect, nearPlane, farPlane);
		}
		else
		{
			SlSimdMath::SlMatrixStack::PerspectiveMatrixLH(fovY, aspect, nearPlane, farPlane);
		}
	}
	else if (handedness == 0)
	{
		SlSimdMath::SlMatrixStack::OrthoRH(-fovY * aspect, fovY * aspect, -fovY, fovY, nearPlane, farPlane);
	}
	else
	{
		SlSimdMath::SlMatrixStack::OrthoLH(-fovY * aspect, fovY * aspect, -fovY, fovY, nearPlane, farPlane);
	}
	SlSimdMath::SlMatrixStack::GetMatrix(&out);
	SlSimdMath::SlMatrixStack::PopMatrix();
}

// The box round what the camera sees in view space, as a centre and half sizes: the far plane's
// rectangle (or an orthographic camera's rectangle, whose "field of view" is the half height) and
// from the eye to the far plane along the view direction of the handedness.
void SlCamera::UpdateBounds()
{
	using namespace SlSimdMath;
	SlVec low;
	SlVec high;
	if (m_projectionType == 0)
	{
		const float tanHalf = tanf(m_fovY * 0.5f);
		const float tanWide = tanHalf * m_aspect;
		if (m_handedness == 1)
		{
			low = SlVec(-tanWide * m_far, -tanHalf * m_far, 0.0f, 0.0f);
			high = SlVec(tanWide * m_far, tanHalf * m_far, m_far, 0.0f);
		}
		else
		{
			low = SlVec(-tanWide * m_far, -tanHalf * m_far, -m_far, 0.0f);
			high = SlVec(tanWide * m_far, tanHalf * m_far, 0.0f, 0.0f);
		}
	}
	else
	{
		if (m_handedness == 1)
		{
			low = SlVec(-m_fovY * m_aspect, -m_fovY, 0.0f, 0.0f);
			high = SlVec(m_aspect * m_fovY, m_fovY, m_far, 0.0f);
		}
		else
		{
			low = SlVec(-m_fovY * m_aspect, -m_fovY, -m_far, 0.0f);
			high = SlVec(m_aspect * m_fovY, m_fovY, 0.0f, 0.0f);
		}
	}
	// the centre and the half size of the box between the two corners
	const SlVec sum = high + low;
	sum.Store(m_boundsCentre);
	(sum * SlVec(cHalf)).Store(m_boundsCentre);
	(high - low).Store(m_boundsExtent);
	(SlVec(m_boundsExtent) * SlVec(cHalf)).Store(m_boundsExtent);
}

// a perspective camera of 0.4 radians at 16:9, from 1 to 10000
SlCamera::SlCamera()
{
	SlSimdMath::SlVec(_mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f)).Store(m_boundsCentre);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 0.0f, 0.0f)).Store(m_boundsExtent);
	m_fovY = 0.4f;
	m_aspect = 16.0f / 9.0f;
	m_projectionType = 0;
	m_handedness = 0;
	m_near = 1.0f;
	m_far = 10000.0f;
	UpdateBounds();
}

float SlCamera::GetFovY() const
{
	if (m_projectionType != 0)
	{
		return m_aspect * m_fovY;
	}
	const float half = atanf(tanf(m_fovY * 0.5f) * m_aspect);
	return half + half;
}
