// A camera with no behaviour of its own, named "Custom_Camera"; other code drives it.
#include "SlMemory/Common/SlMemory.h"
#include "CustomCamera.h"

CustomCamera::CustomCamera()
	: SlCameraBase("Custom_Camera")
{
}

CustomCamera::~CustomCamera()
{
}

void CustomCamera::OnUpdate(float)
{
}
