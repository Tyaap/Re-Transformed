#pragma once
class SlAnimBlendBranch;
class SlAnimBlendLeaf;
class SlAnimCompletion;
class SlAnimManagerInitParams;
class SlSkeletonPose;

class SlAnimEvaluateSumoPlatform
{
public:
	void Shutdown();  // 0x0075B850 (folded empty body; called by SlAnimEvaluateSumo::Shutdown)
	SlAnimEvaluateSumoPlatform();  // 0x004014E0 (folded empty body)
	~SlAnimEvaluateSumoPlatform();  // 0x0075B850 (folded empty body)
	void Init(SlAnimManagerInitParams*);  // 0x0068CB30 (folded empty body)
	int Evaluate2(SlSkeletonPose*, unsigned int, SlAnimBlendBranch*, unsigned int, SlAnimBlendLeaf*, SlAnimCompletion*);  // 0x0057BDB0

	char m_unknown0[0x4]; // up to the class size 0x4
};

class SlAnimEvaluateSumo
{
public:
	SlAnimEvaluateSumo();  // 0x0057BB40
	~SlAnimEvaluateSumo();  // 0x0057BB60
	void Init(SlAnimManagerInitParams* params);  // 0x0057BBD0
	void Shutdown();  // 0x0057BC00
	void Evaluate2(SlSkeletonPose* pose, unsigned int branchCount, SlAnimBlendBranch* branches, unsigned int leafCount, SlAnimBlendLeaf* leaves,
		SlAnimCompletion* completion);  // 0x0057BC30

	SlAnimEvaluateSumoPlatform m_platform; // +0x0
	unsigned int m_bufferSize; // +0x4
	void* m_pBuffer; // +0x8
};
