// Not in the original: animation at each display frame for the uncapped loop (SeAnimationSample.h).
#include "SeAnimationSample.h"
#include "SeAnimationNodes.h"
#include "SeAnimationStreamNode.h"
#include "SeAnimatorStreams.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SeTickRate.h"
#include "SlAnimation/Common/SlAnimation.h"
#include "SlAnimation/Common/SlAnimBlend.h"
#include "SlAnimation/Common/SlAnimManager.h"
#include "SlAnimation/Common/SlAnimEvaluateSumo.h"
#include "SlSkeleton/Common/SlSkeletonPose.h"
#include "SlSkeleton/Common/SlSkeleton.h"
#include <unordered_map>
#include <vector>
#include <malloc.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace
{
	// one tick's blend tree: the leaves, each leaf's stream, and how its time moves (looped, the way it plays), then
	// the branches. No reference is taken on the animations (a level's animations go with its heap, references or
	// not): a frame only evaluates a tree the newest tick evaluated too.
	struct Evaluation
	{
		Evaluation() : m_tick(0) {}

		unsigned int m_tick;
		std::vector<SlAnimBlendLeaf> m_leaves;
		std::vector<const SeInstanceNode*> m_nodes;
		std::vector<float> m_lengths;
		std::vector<unsigned char> m_looped;
		std::vector<signed char> m_direction;   // 1 forward, -1 reverse, 0 not playing
		std::vector<SlAnimBlendBranch> m_branches;
	};

	struct Sample
	{
		// every field set here: VC10 leaves them as the allocator gave them in new Sample() (members with
		// constructors)
		Sample() : m_current(0), m_evaluated(0), m_joints(0), m_overrideCurrent(0), m_overridden(0), m_pOverrides(0),
			m_pFlags(0), m_pPose(0), m_cacheTick(0), m_cacheAlpha(0.0f), m_cached(0), m_cacheSettled(0)
		{
			m_overrideTicks[0] = m_overrideTicks[1] = 0;
		}

		Evaluation m_evaluations[2];
		unsigned int m_current;       // the newest of m_evaluations
		int m_evaluated;              // m_evaluations holds a record
		unsigned int m_joints;
		unsigned int m_overrideTicks[2];
		unsigned int m_overrideCurrent;
		int m_overridden;             // the overrides hold a record
		float* m_pOverrides;          // two sets of joints * 16
		unsigned char* m_pFlags;      // two sets of joints (kJoint_Override and kJoint_Ignore)
		SlSkeletonPose* m_pPose;      // the display frame's pose
		unsigned int m_cacheTick;
		float m_cacheAlpha;
		int m_cached;                 // m_pPose holds the pose for m_cacheTick and m_cacheAlpha
		int m_cacheSettled;
	};

	typedef std::unordered_map<SeInstanceAnimatorNode*, Sample*> SampleMap;

	// made once and never freed (the animators that outlive it at exit)
	SampleMap& Samples()
	{
		static SampleMap* const samples = new SampleMap;
		return *samples;
	}

	// the display frame's evaluator: its own work buffer, as big as the tick's evaluators have
	SlAnimEvaluateSumo* Evaluator()
	{
		static SlAnimEvaluateSumo* evaluator = 0;
		if (evaluator == 0)
		{
			const unsigned int size = SlAnimManager::ms_Evaluator[0].m_bufferSize;
			if (size == 0)
			{
				return 0;
			}
			evaluator = new SlAnimEvaluateSumo;
			evaluator->m_bufferSize = size;
			evaluator->m_pBuffer = _aligned_malloc(size, 64);
		}
		return evaluator;
	}

	// a record's place between the last two: 0 at the newest's tick, 1 one record interval later (a 60 Hz tick at
	// most); the newer is newest at tick + alpha
	float Fraction(unsigned int tick, float alpha, unsigned int older, unsigned int newer)
	{
		unsigned int span = newer - older;
		const unsigned int perBase = SeTickRate::TicksPerBaseTick();
		span = span < 1 ? 1 : (span > perBase ? perBase : span);
		float f = (static_cast<float>(static_cast<int>(tick - newer)) + alpha) / static_cast<float>(span);
		return f < 0.0f ? 0.0f : (f > 1.0f ? 1.0f : f);
	}

	// two blend trees alike: the same streams with the same animations, the same branches
	int SameTree(const Evaluation& a, const Evaluation& b)
	{
		if (a.m_leaves.size() != b.m_leaves.size() || a.m_branches.size() != b.m_branches.size())
		{
			return 0;
		}
		for (size_t i = 0; i < a.m_leaves.size(); ++i)
		{
			if (a.m_nodes[i] != b.m_nodes[i] || a.m_leaves[i].m_pData != b.m_leaves[i].m_pData)
			{
				return 0;
			}
		}
		for (size_t i = 0; i < a.m_branches.size(); ++i)
		{
			if (a.m_branches[i].m_operation != b.m_branches[i].m_operation || a.m_branches[i].m_first != b.m_branches[i].m_first
				|| a.m_branches[i].m_second != b.m_branches[i].m_second)
			{
				return 0;
			}
		}
		return 1;
	}

	// a leaf's time between two ticks': a looped stream that wrapped plays on through its start; a stream that
	// went back the way it does not play (started again) shows the newer time
	float LeafTime(float older, float newer, float length, int looped, int direction, float f)
	{
		if (direction > 0 && newer < older)
		{
			if (looped == 0)
			{
				return newer;
			}
			newer += length;
		}
		else if (direction < 0 && newer > older)
		{
			if (looped == 0)
			{
				return newer;
			}
			newer -= length;
		}
		float time = older + (newer - older) * f;
		if (looped != 0 && length > 0.0f)
		{
			if (time >= length)
			{
				time -= length;
			}
			else if (time < 0.0f)
			{
				time += length;
			}
		}
		return time;
	}

	void Free(Sample* sample)
	{
		delete sample->m_pPose;
		_aligned_free(sample->m_pOverrides);
		free(sample->m_pFlags);
		delete sample;
	}
}

int SeAnimationSample::Enabled()
{
	static const int off = getenv("SART_NOPOSESAMPLE") != 0 && getenv("SART_NOPOSESAMPLE")[0] == '1'
		|| getenv("SART_NOPOSEBLEND") != 0 && getenv("SART_NOPOSEBLEND")[0] == '1' ? 1 : 0;
	return SeTickRate::g_uncapped != 0 && off == 0 ? 1 : 0;
}

void SeAnimationSample::RecordEvaluation(SeInstanceAnimatorNode* animator, const SeAnimatorStream* streams, unsigned int streamCount,
	unsigned int joints, const SlAnimBlendLeaf* leaves, unsigned int leafCount, const SlAnimBlendBranch* branches,
	unsigned int branchCount)
{
	if (Enabled() == 0 || leaves == 0 || leafCount == 0 || (branchCount != 0 && branches == 0))
	{
		return;
	}
	Sample*& slot = Samples()[animator];
	if (slot == 0)
	{
		slot = new Sample();
	}
	Sample& sample = *slot;
	const unsigned int now = SeTickRate::g_simTick;
	if (sample.m_evaluated != 0 && sample.m_evaluations[sample.m_current].m_tick != now)
	{
		sample.m_current ^= 1;
	}
	Evaluation& record = sample.m_evaluations[sample.m_current];
	record.m_tick = now;
	record.m_leaves.clear();
	record.m_nodes.clear();
	record.m_lengths.clear();
	record.m_looped.clear();
	record.m_direction.clear();
	record.m_branches.clear();
	unsigned int leaf = 0;
	for (unsigned int i = 0; i < streamCount && leaf < leafCount; ++i)
	{
		const SeInstanceAnimationStreamNode* const stream = static_cast<const SeInstanceAnimationStreamNode*>(streams[i].m_pNode);
		const SlAnimation* const animation = static_cast<const SeDefinitionAnimationStreamNode*>(stream->GetDefinitionPtr())->m_animation.Get();
		const SlAnimDataSumo* const header = animation != 0 ? animation->m_pHeader : 0;
		if ((header != 0 ? header->m_jointCount : 0) != joints)
		{
			continue;
		}
		record.m_leaves.push_back(leaves[leaf]);
		record.m_nodes.push_back(stream);
		record.m_lengths.push_back(header->m_length);
		record.m_looped.push_back(stream->m_playLooped != 0 ? 1 : 0);
		record.m_direction.push_back(stream->m_playing == SeInstanceAnimationStreamNode::PlayType_Forward ? 1
			: (stream->m_playing == SeInstanceAnimationStreamNode::PlayType_Reverse ? -1 : 0));
		++leaf;
	}
	for (unsigned int i = 0; i < branchCount; ++i)
	{
		record.m_branches.push_back(branches[i]);
	}
	// the first record, or one after a gap (the animator hidden, so not evaluated): nothing to come from
	Evaluation& older = sample.m_evaluations[sample.m_current ^ 1];
	if (sample.m_evaluated == 0 || leaf != leafCount || now - older.m_tick > SeTickRate::TicksPerBaseTick() || older.m_tick == now)
	{
		older = record;
		if (leaf != leafCount)
		{
			record.m_leaves.clear();   // the streams did not match the leaves: no pose made from it
			older.m_leaves.clear();
		}
	}
	sample.m_evaluated = 1;
	sample.m_cached = 0;
}

void SeAnimationSample::RecordOverrides(SeInstanceAnimatorNode* animator)
{
	if (Enabled() == 0)
	{
		return;
	}
	const SampleMap::iterator found = Samples().find(animator);
	const SlSkeletonPose* const pose = animator->m_pAnim;
	if (found == Samples().end() || pose == 0 || pose->m_jointCount == 0)
	{
		return;
	}
	Sample& sample = *found->second;
	const unsigned int joints = pose->m_jointCount;
	if (sample.m_joints != joints || sample.m_pOverrides == 0)
	{
		_aligned_free(sample.m_pOverrides);
		free(sample.m_pFlags);
		sample.m_joints = joints;
		sample.m_pOverrides = static_cast<float*>(_aligned_malloc(2 * joints * 16 * sizeof(float), 16));
		sample.m_pFlags = static_cast<unsigned char*>(malloc(2 * joints));
		sample.m_overridden = 0;
	}
	const unsigned int now = SeTickRate::g_simTick;
	float* const currentOverrides = sample.m_pOverrides + sample.m_overrideCurrent * joints * 16;
	unsigned char* const currentFlags = sample.m_pFlags + sample.m_overrideCurrent * joints;
	// the joints the game sets, as they are now
	unsigned int differs = sample.m_overridden == 0 ? 1 : 0;
	for (unsigned int j = 0; j < joints && differs == 0; ++j)
	{
		const unsigned char flags = pose->m_pJointFlags[j] & (kJoint_Override | kJoint_Ignore);
		differs = flags != currentFlags[j] || ((flags & kJoint_Override) != 0
			&& memcmp(currentOverrides + j * 16, &pose->m_pOverrides[j], 16 * sizeof(float)) != 0) ? 1 : 0;
	}
	if (differs == 0)
	{
		return;
	}
	if (sample.m_overridden != 0 && sample.m_overrideTicks[sample.m_overrideCurrent] != now)
	{
		sample.m_overrideCurrent ^= 1;
	}
	float* const overrides = sample.m_pOverrides + sample.m_overrideCurrent * joints * 16;
	unsigned char* const flags = sample.m_pFlags + sample.m_overrideCurrent * joints;
	for (unsigned int j = 0; j < joints; ++j)
	{
		flags[j] = pose->m_pJointFlags[j] & (kJoint_Override | kJoint_Ignore);
		if ((flags[j] & kJoint_Override) != 0)
		{
			memcpy(overrides + j * 16, &pose->m_pOverrides[j], 16 * sizeof(float));
		}
		else
		{
			memset(overrides + j * 16, 0, 16 * sizeof(float));
		}
	}
	sample.m_overrideTicks[sample.m_overrideCurrent] = now;
	const unsigned int older = sample.m_overrideCurrent ^ 1;
	if (sample.m_overridden == 0 || now - sample.m_overrideTicks[older] > SeTickRate::TicksPerBaseTick() || sample.m_overrideTicks[older] == now)
	{
		memcpy(sample.m_pOverrides + older * joints * 16, overrides, joints * 16 * sizeof(float));
		memcpy(sample.m_pFlags + older * joints, flags, joints);
		sample.m_overrideTicks[older] = now;
	}
	sample.m_overridden = 1;
	sample.m_cached = 0;
}

int SeAnimationSample::Evaluate(SeInstanceAnimatorNode* animator, unsigned int tick, float alpha, const float** bones, const float** floats,
	int* settled)
{
	const SampleMap::iterator found = Samples().find(animator);
	if (Enabled() == 0 || found == Samples().end())
	{
		return 0;
	}
	Sample& sample = *found->second;
	const SlSkeletonPose* const live = animator->m_pAnim;
	if (sample.m_evaluated == 0 || sample.m_overridden == 0 || live == 0 || live->m_pSkeleton == 0 || live->m_jointCount != sample.m_joints)
	{
		return 0;
	}
	if (sample.m_cached != 0 && sample.m_cacheTick == tick && sample.m_cacheAlpha == alpha)
	{
		*bones = &sample.m_pPose->m_pWorlds[sample.m_pPose->m_current][0].row[0].X();
		*floats = sample.m_pPose->m_pWorldFloats[sample.m_pPose->m_current];
		*settled = sample.m_cacheSettled;
		return 1;
	}
	const Evaluation& newer = sample.m_evaluations[sample.m_current];
	const Evaluation& older = sample.m_evaluations[sample.m_current ^ 1];
	if (newer.m_leaves.empty() || SameTree(newer, older) == 0)
	{
		return 0;
	}
	SlAnimEvaluateSumo* const evaluator = Evaluator();
	if (evaluator == 0 || evaluator->m_pBuffer == 0)
	{
		return 0;
	}
	if (sample.m_pPose == 0 || sample.m_pPose->m_pSkeleton != live->m_pSkeleton)
	{
		delete sample.m_pPose;
		sample.m_pPose = new SlSkeletonPose();
		sample.m_pPose->Init(live->m_pSkeleton);
	}
	SlSkeletonPose& pose = *sample.m_pPose;
	if (pose.m_jointCount != sample.m_joints || pose.m_floatCount != live->m_floatCount)
	{
		return 0;
	}

	// the leaves and branches at the frame's time
	const float fa = Fraction(tick, alpha, older.m_tick, newer.m_tick);
	const unsigned int leafCount = static_cast<unsigned int>(newer.m_leaves.size());
	const unsigned int branchCount = static_cast<unsigned int>(newer.m_branches.size());
	static std::vector<SlAnimBlendLeaf> leaves;
	static std::vector<SlAnimBlendBranch> branches;
	leaves.assign(newer.m_leaves.begin(), newer.m_leaves.end());
	branches.assign(newer.m_branches.begin(), newer.m_branches.end());
	for (unsigned int i = 0; i < leafCount; ++i)
	{
		leaves[i].m_time = LeafTime(older.m_leaves[i].m_time, newer.m_leaves[i].m_time, newer.m_lengths[i], newer.m_looped[i],
			newer.m_direction[i] != 0 ? newer.m_direction[i] : older.m_direction[i], fa);
	}
	for (unsigned int i = 0; i < branchCount; ++i)
	{
		branches[i].m_weight = older.m_branches[i].m_weight + (newer.m_branches[i].m_weight - older.m_branches[i].m_weight) * fa;
	}

	// the joints the game sets, between its last two values
	const unsigned int joints = sample.m_joints;
	const unsigned int current = sample.m_overrideCurrent;
	const float fo = Fraction(tick, alpha, sample.m_overrideTicks[current ^ 1], sample.m_overrideTicks[current]);
	const float* const newOverrides = sample.m_pOverrides + current * joints * 16;
	const float* const oldOverrides = sample.m_pOverrides + (current ^ 1) * joints * 16;
	const unsigned char* const newFlags = sample.m_pFlags + current * joints;
	const unsigned char* const oldFlags = sample.m_pFlags + (current ^ 1) * joints;
	for (unsigned int j = 0; j < joints; ++j)
	{
		pose.m_pJointFlags[j] = newFlags[j];
		if ((newFlags[j] & kJoint_Override) != 0)
		{
			float* const out = &pose.m_pOverrides[j].row[0].X();
			if ((oldFlags[j] & kJoint_Override) != 0 && fo < 1.0f)
			{
				BlendMatrices(out, oldOverrides + j * 16, newOverrides + j * 16, 1, fo);
			}
			else
			{
				memcpy(out, newOverrides + j * 16, 16 * sizeof(float));
			}
		}
	}
	evaluator->Evaluate2(&pose, branchCount, branchCount != 0 ? &branches[0] : 0, leafCount, &leaves[0], 0);
	sample.m_cached = 1;
	sample.m_cacheTick = tick;
	sample.m_cacheAlpha = alpha;
	sample.m_cacheSettled = fa >= 1.0f && fo >= 1.0f ? 1 : 0;
	*bones = &pose.m_pWorlds[pose.m_current][0].row[0].X();
	*floats = pose.m_pWorldFloats[pose.m_current];
	*settled = sample.m_cacheSettled;
	++SeTickRate::g_statPoseSamples;
	return 1;
}

void SeAnimationSample::Forget(SeInstanceAnimatorNode* animator)
{
	SampleMap& samples = Samples();
	const SampleMap::iterator found = samples.find(animator);
	if (found != samples.end())
	{
		Free(found->second);
		samples.erase(found);
	}
}

// a 3x3 rotation (rows) as a quaternion, and back: the same convention both ways
void SeAnimationSample::ToQuat(const float m[9], float q[4])
{
	const float trace = m[0] + m[4] + m[8];
	if (trace > 0.0f)
	{
		const float s = sqrtf(trace + 1.0f) * 2.0f;
		q[3] = 0.25f * s;
		q[0] = (m[5] - m[7]) / s;
		q[1] = (m[6] - m[2]) / s;
		q[2] = (m[1] - m[3]) / s;
	}
	else if (m[0] > m[4] && m[0] > m[8])
	{
		const float s = sqrtf(1.0f + m[0] - m[4] - m[8]) * 2.0f;
		q[3] = (m[5] - m[7]) / s;
		q[0] = 0.25f * s;
		q[1] = (m[3] + m[1]) / s;
		q[2] = (m[6] + m[2]) / s;
	}
	else if (m[4] > m[8])
	{
		const float s = sqrtf(1.0f + m[4] - m[0] - m[8]) * 2.0f;
		q[3] = (m[6] - m[2]) / s;
		q[0] = (m[3] + m[1]) / s;
		q[1] = 0.25f * s;
		q[2] = (m[7] + m[5]) / s;
	}
	else
	{
		const float s = sqrtf(1.0f + m[8] - m[0] - m[4]) * 2.0f;
		q[3] = (m[1] - m[3]) / s;
		q[0] = (m[6] + m[2]) / s;
		q[1] = (m[7] + m[5]) / s;
		q[2] = 0.25f * s;
	}
}

void SeAnimationSample::FromQuat(const float q[4], float m[9])
{
	const float x = q[0], y = q[1], z = q[2], w = q[3];
	m[0] = 1.0f - 2.0f * (y * y + z * z);
	m[1] = 2.0f * (x * y + z * w);
	m[2] = 2.0f * (x * z - y * w);
	m[3] = 2.0f * (x * y - z * w);
	m[4] = 1.0f - 2.0f * (x * x + z * z);
	m[5] = 2.0f * (y * z + x * w);
	m[6] = 2.0f * (x * z + y * w);
	m[7] = 2.0f * (y * z - x * w);
	m[8] = 1.0f - 2.0f * (x * x + y * y);
}

// Blending the elements shrinks a part that turns far in a step (a spinning wheel), most midway: a flicker.
void SeAnimationSample::BlendMatrices(float* out, const float* from, const float* to, unsigned int count, float f)
{
	for (unsigned int j = 0; j < count; ++j, out += 16, from += 16, to += 16)
	{
		float ra[9], rb[9], sa[3], sb[3];
		int plain = 0;
		for (int r = 0; r < 3; ++r)
		{
			sa[r] = sqrtf(from[r * 4] * from[r * 4] + from[r * 4 + 1] * from[r * 4 + 1] + from[r * 4 + 2] * from[r * 4 + 2]);
			sb[r] = sqrtf(to[r * 4] * to[r * 4] + to[r * 4 + 1] * to[r * 4 + 1] + to[r * 4 + 2] * to[r * 4 + 2]);
			if (sa[r] < 1e-6f || sb[r] < 1e-6f)
			{
				plain = 1;
				break;
			}
			for (int c = 0; c < 3; ++c)
			{
				ra[r * 3 + c] = from[r * 4 + c] / sa[r];
				rb[r * 3 + c] = to[r * 4 + c] / sb[r];
			}
		}
		if (plain == 0)
		{
			const float da = ra[0] * (ra[4] * ra[8] - ra[5] * ra[7]) - ra[1] * (ra[3] * ra[8] - ra[5] * ra[6]) + ra[2] * (ra[3] * ra[7] - ra[4] * ra[6]);
			const float db = rb[0] * (rb[4] * rb[8] - rb[5] * rb[7]) - rb[1] * (rb[3] * rb[8] - rb[5] * rb[6]) + rb[2] * (rb[3] * rb[7] - rb[4] * rb[6]);
			plain = da < 0.5f || db < 0.5f ? 1 : 0;
		}
		if (plain != 0)
		{
			for (int i = 0; i < 16; ++i)
			{
				out[i] = from[i] + (to[i] - from[i]) * f;
			}
			continue;
		}
		float qa[4], qb[4], q[4];
		ToQuat(ra, qa);
		ToQuat(rb, qb);
		const float sign = qa[0] * qb[0] + qa[1] * qb[1] + qa[2] * qb[2] + qa[3] * qb[3] < 0.0f ? -1.0f : 1.0f;
		float length = 0.0f;
		for (int i = 0; i < 4; ++i)
		{
			q[i] = qa[i] + (qb[i] * sign - qa[i]) * f;
			length += q[i] * q[i];
		}
		length = length > 1e-12f ? 1.0f / sqrtf(length) : 0.0f;
		for (int i = 0; i < 4; ++i)
		{
			q[i] *= length;
		}
		float rm[9];
		FromQuat(q, rm);
		for (int r = 0; r < 3; ++r)
		{
			const float scale = sa[r] + (sb[r] - sa[r]) * f;
			out[r * 4] = rm[r * 3] * scale;
			out[r * 4 + 1] = rm[r * 3 + 1] * scale;
			out[r * 4 + 2] = rm[r * 3 + 2] * scale;
			out[r * 4 + 3] = from[r * 4 + 3] + (to[r * 4 + 3] - from[r * 4 + 3]) * f;
		}
		for (int i = 12; i < 16; ++i)
		{
			out[i] = from[i] + (to[i] - from[i]) * f;
		}
	}
}
