#pragma once
// Not in the original: animation at each display frame for the uncapped loop. Animators are evaluated in the 60 Hz
// tick, as in the original, and that pose is the one the game reads (joint matrices, channels). Each display frame a
// skinned model is sent the pose its animator's streams give at the frame's own time instead: the tick's blend tree
// evaluated again with each leaf's time (and each branch's weight) between the last two ticks', and the joints the
// game sets (SetJointMatrix) between the last two values it gave them. Shown one tick behind, as the world matrices
// are. A loop that wraps between two ticks plays on through its start, as the original did at 60 Hz. When the tick
// changed the blend tree (a stream started or stopped), the frame falls back to blending the two poses
// (SeEntity_SendPoses). SART_NOPOSESAMPLE=1 always blends.

class SeInstanceAnimatorNode;
struct SeAnimatorStream;
class SlAnimBlendLeaf;
class SlAnimBlendBranch;

namespace SeAnimationSample
{
	// on: the uncapped loop is running and SART_NOPOSESAMPLE is not set
	int Enabled();

	// the tick's blend tree (SeInstanceAnimatorNode::OnUpdate): the streams it was made from (those whose animation
	// does not fit the skeleton made no leaf), its leaves and its branches
	void RecordEvaluation(SeInstanceAnimatorNode* animator, const SeAnimatorStream* streams, unsigned int streamCount,
		unsigned int joints, const SlAnimBlendLeaf* leaves, unsigned int leafCount, const SlAnimBlendBranch* branches,
		unsigned int branchCount);

	// the joints the game set, as the tick left them (SeInstanceEntityNode::OnUpdatedWorldMatrix)
	void RecordOverrides(SeInstanceAnimatorNode* animator);

	// The pose at the display frame's time (tick and alpha as SeEntity_SendPoses has them): the bone matrices and user
	// floats (good until the animator's next Evaluate) and whether it is the newest tick's pose (nothing more to show
	// until the next tick). 0: no pose (no record, or the blend tree changed).
	int Evaluate(SeInstanceAnimatorNode* animator, unsigned int tick, float alpha, const float** bones, const float** floats,
		int* settled);

	// the animator is going
	void Forget(SeInstanceAnimatorNode* animator);

	// bone matrix helpers (rows: three scaled axes, then the position)
	void ToQuat(const float m[9], float q[4]);
	void FromQuat(const float q[4], float m[9]);
	// the rotation blended as a quaternion, the axis lengths and the position straight; a mirrored or degenerate
	// matrix element by element
	void BlendMatrices(float* out, const float* from, const float* to, unsigned int count, float f);
}
