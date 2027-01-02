#pragma once
// The screen transform every simple 2D object builds in UpdateRenderProperties. The
// frame's rotation and scale at the record's origin, through the scene and the parent object.
#include "ObjectEntry.h"
#include "SceneEntry.h"
#include "SiffTransform.h"
#include "SiffScreenFit.h"
#include <math.h>

inline void SiffObject_UpdateTransform(CObjectEntry* object, float originX, float originY)
{
	float x = object->m_state.m_x + originX;
	float y = object->m_state.m_y + originY;
	const CSceneEntry* const scene = object->m_pScene;
	if (scene != 0)
	{
		const float* const m = scene->m_transforms[1].m_matrix;
		const float sceneY = y * m[4] + x * m[3] + m[5];
		x = y * m[1] + m[0] * x + m[2];
		y = sceneY;
	}
	SiffTransform* const transform = object->m_transform.SetRotation(object->m_state.m_rotation);
	const float scaleX = object->m_state.m_scaleX;
	const float scaleY = object->m_state.m_scaleY;
	transform->m_matrix[0] = scaleX * transform->m_matrix[0];
	transform->m_matrix[1] = scaleY * transform->m_matrix[1];
	transform->m_matrix[3] = transform->m_matrix[3] * scaleX;
	transform->m_matrix[4] = scaleY * transform->m_matrix[4];
	transform->m_matrix[2] = x;
	transform->m_matrix[5] = y;
	if (object->m_pScene != 0)
	{
		object->m_transform.PreTransformBy(object->m_pScene->m_transforms[1]);
		object->m_transform.TransformBy(object->m_pScene->m_transforms[0]);
	}
	if (object->m_pParentObject != 0)
	{
		object->m_transform.TransformBy(object->m_pParentObject->m_transform);
	}
	if (object->m_pScene != 0)
	{
		object->m_transform.TransformBy(object->m_pScene->m_transforms[2]);
	}
}

// The on-screen test of the textured and gouraud boxes: an unturned box (no skew in the transform) is on screen
// while any part of it lies inside 0..1 (not in the original: inside the screen, which reaches past the 16:9 area on
// other shapes); a turned one always counts as on screen.
inline void SiffObject_UpdateOnScreen(CObjectEntry* object, float width, float height)
{
	object->m_onScreen = 1;
	const float* const m = object->m_transform.m_matrix;
	const float skew = m[3] + m[1];
	if (!(skew > -0.005f && skew < 0.005f))
	{
		return;
	}
	const float halfWidth = width * 0.5f;
	const float halfHeight = height * 0.5f;
	const float centreY = halfHeight * m[4] + halfWidth * m[3] + m[5];
	const float centreX = m[0] * halfWidth + m[1] * halfHeight + m[2];
	const float extentX = fabsf(m[0]) * halfWidth;
	const float extentY = halfHeight * fabsf(m[4]);
	const SiffScreenFit::Fit fit = SiffScreenFit::Current();
	// (two views side by side reach further up and down than the quarter of the screen their scene is made for)
	const float taller = SiffScreenFit::SideBySide() ? 1.0f : 0.0f;
	if (extentX + centreX < SiffScreenFit::First(fit.m_x) || centreX - extentX > SiffScreenFit::Last(fit.m_x) ||
		extentY + centreY < SiffScreenFit::First(fit.m_y) - taller || centreY - extentY > SiffScreenFit::Last(fit.m_y) + taller)
	{
		object->m_onScreen = 0;
		return;
	}
	object->m_onScreen = 1;
}
