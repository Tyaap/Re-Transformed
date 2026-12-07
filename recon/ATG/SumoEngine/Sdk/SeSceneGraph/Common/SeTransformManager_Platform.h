#pragma once
// Hand-written. The transform manager's platform part (a member of SeTransformManager,
// ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeTransform.cpp): only the manager it belongs to. The manager's header
// includes this one.
// Layout from its constructor and the manager's constructor (vtable, the manager stored). The vtable's only function, the
// deleting destructor, is SlSAPObject's. Name from the original's symbols. Not verified against the running game.

class SeTransformManager;

class SeTransformManager_Platform
{
public:
	explicit SeTransformManager_Platform(SeTransformManager& manager);    // 0x0056B960
	virtual ~SeTransformManager_Platform() {}

	SeTransformManager* m_pManager;   // +0x04
};
