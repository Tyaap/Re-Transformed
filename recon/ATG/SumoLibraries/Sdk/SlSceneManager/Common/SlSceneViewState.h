#pragma once
// Hand-written. How a scene entity was found in the current view (SlSceneEntity::m_viewState, handed to
// SlSceneTask::VisibilityCallback by the sphere tree's frustum test, SlSceneSphereTree: Intersecting for a
// bounding sphere that crosses a plane, Inside for one wholly inside, as `(inside bit >> 31) | 2`). The
// render tasks copy it into each record's cull field; unlit entities are always drawn as Intersecting.
// None is the state of an entity not gathered yet; 1 is never set.
//
// Known: the values and where they come from. Assumed: the names.
enum SlSceneViewState
{
	SlSceneViewState_None = 0,
	SlSceneViewState_Intersecting = 2,
	SlSceneViewState_Inside = 3,
};
