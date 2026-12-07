#pragma once
// Types.h: include (SmoToolRenderList::Render / Sort take it by value)
// Hand-written. A render queue of a SmoToolRenderList (the index of m_layers / m_dirty). Known: SceneManager renders
// queue 0 from RenderScenes and queue 1 from RenderBGScenes (background scenes). Guessed: the names.
enum QUEUE_ID
{
	QUEUE_ID_Scene = 0,
	QUEUE_ID_Background = 1
};
