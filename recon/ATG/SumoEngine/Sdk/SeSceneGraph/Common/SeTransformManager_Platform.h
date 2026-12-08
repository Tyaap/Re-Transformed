#pragma once
// The transform manager's platform part (a member of SeTransformManager,
// ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeTransform.cpp): only the manager it belongs to. The manager's header
// includes this one.

class SeTransformManager;

class SeTransformManager_Platform
{
public:
	explicit SeTransformManager_Platform(SeTransformManager& manager);  // 0x0056B960
	virtual ~SeTransformManager_Platform() {}

	SeTransformManager* m_pManager; // +0x04
};
