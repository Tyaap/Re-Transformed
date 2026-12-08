#include "SlMemory/Common/SlMemory.h"
#include "RacerCollisionResponseBase.h"

class SlBody;
class SlBodyTimeStep;
class SlCollisionResult;

RacerCollisionResponseBase::RacerCollisionResponseBase()
{
}

RacerCollisionResponseBase::~RacerCollisionResponseBase()
{
}

void RacerCollisionResponseBase::Reset()
{
	m_threshold = 0.0f;
}

void RacerCollisionResponseBase::Process(SlCollisionResult*, SlBody*, const SlBodyTimeStep&)
{
}

void RacerCollisionResponseBase::Update(float, SlBody*)
{
}
