// The PC platform half of the Sumo animation evaluator: it takes no evaluation, so the reference one runs.
#include "SlAnimation/Common/SlAnimEvaluateSumo.h"

// the platform half does nothing: its constructor, destructor, Init and Shutdown are empty
SlAnimEvaluateSumoPlatform::SlAnimEvaluateSumoPlatform()
{
}

SlAnimEvaluateSumoPlatform::~SlAnimEvaluateSumoPlatform()
{
}

void SlAnimEvaluateSumoPlatform::Init(SlAnimManagerInitParams*)
{
}

void SlAnimEvaluateSumoPlatform::Shutdown()
{
}

// nothing done here: the reference evaluation runs
int SlAnimEvaluateSumoPlatform::Evaluate2(SlSkeletonPose*, unsigned int, SlAnimBlendBranch*, unsigned int,
	SlAnimBlendLeaf*, SlAnimCompletion*)
{
	return 0;
}
