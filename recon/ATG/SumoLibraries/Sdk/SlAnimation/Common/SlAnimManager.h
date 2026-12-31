#pragma once

class SlAnimBlendBranch;
class SlAnimBlendLeaf;
class SlAnimCompletion;
class SlAnimEvaluateSumo;
class SlAnimManagerInitParams;
class SlSkeletonPose;
class SlThread_Platform;

class SlAnimManager
{
public:
	struct State;
	static State ms_State;  // 0x00BC4368 (SeAnimation/Common/SlAnimManagerState.h)
	static void Shutdown();  // 0x0057B130
	static SlAnimEvaluateSumo ms_Evaluator[3];  // 0x00BC4340
	static int ms_nMaxThreads;  // 0x00B0AF1C
	static SlThread_Platform ms_tThread[2];  // 0x00BC4310
	static void EvaluateImmediate(SlSkeletonPose* pose, unsigned int leafCount, SlAnimBlendLeaf* leaf, unsigned int branchCount, SlAnimBlendBranch* branch,
		SlAnimCompletion* completion);  // 0x0057ABA0
	static void EndSync();  // 0x0057AC90
	static void* ExtractJob();  // 0x0057AD40
	static void InternalWaitForComplete(SlAnimCompletion* completion);  // 0x0057AE50
	static void Sync();  // 0x0057B270
	static unsigned int AnimThread(void* thread);  // 0x0057B300
	static void* AllocJobs(unsigned int count, unsigned int alignment);  // 0x0057B490
	static void Evaluate2(SlSkeletonPose* pose, unsigned int leafCount, SlAnimBlendLeaf* leaf, unsigned int branchCount, SlAnimBlendBranch* branch,
		SlAnimCompletion* completion);  // 0x0057B500
	static void Init(SlAnimManagerInitParams* params);  // 0x0057B7B0
};
