#pragma once
// Hand-written: one entry of the front end's island asset table (0x3E entries of 0x10 bytes),
// returned by value by c3dManager::GetAssetInfo (all zero past the end).
struct c3dManagerAssetInfo
{
	const char* m_entity;       // the scene entity, e.g. "se_entity_afterburner_arena"
	const char* m_animator;     // the asset's animator node (passed to PlayObjectAnimationOnNode)
	const char* m_displayName;  // e.g. "Arena_Afterburner"
	unsigned int m_location;    // the track location hash
};
