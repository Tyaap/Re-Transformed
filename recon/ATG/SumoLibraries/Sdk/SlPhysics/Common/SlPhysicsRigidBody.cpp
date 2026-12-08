#include "SlBodyClass.h"
#include "SlPhysicsManagerClass.h"
#include "SlPhysics/Common/Shared/SlPhysicsSolverClasses.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlPhysicsRigidBody.h"
#include "SlCollisionObjectClasses.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include <math.h>

// The rigid body: a body with nothing else to set up.
SlRigidBody::SlRigidBody()
{
}
