#pragma once
#include "SceneItem.h"

struct SceneRecord
{
	SceneRecord() : m_scene(0), m_transition(0), m_numItems(0), m_items(0) {}

	unsigned int m_scene;
	unsigned int m_transition;
	unsigned int m_numItems;
	CollisionInfo* m_items;
};
