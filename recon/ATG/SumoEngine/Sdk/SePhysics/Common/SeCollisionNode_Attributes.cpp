// SeCollisionNode_Attributes.cpp: split from SeCollisionNode.cpp (the Wii U object SeCollisionNode_Attributes holds these functions).
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeClockManager.h"
#include "SePhysics/Common/SeCollisionNode.h"
#include "SeSceneGraph/Common/SeGraphNode.h"

#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SePhysicsManager.h"
#include "SlPhysics/Common/SlPhysicsRigidBody.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlResourceCollision.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <new>
#include <string.h>
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

// a loaded collision node does not update until activated
int SeInstanceCollisionNode::OnCreatedObjectFromFile()
{
	m_active = 0;
	return 1;
}
