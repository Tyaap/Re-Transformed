#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCollisionNode.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SePhysicsManager.h"
#include "SlPhysics/Common/SlPhysicsRigidBody.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlPhysics/Common/SlCollShapeClasses.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SlPhysics/Common/SlResourceCollision.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlMaths/Common/SlVector4.h"
#include <new>
#include <string.h>

// a loaded collision node does not update until activated
int SeInstanceCollisionNode::OnCreatedObjectFromFile()
{
	m_active = 0;
	return 1;
}
