#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;
class SlModel;

class SeDefinitionEntityNode : public SeDefinitionTransformNode
{
public:
	virtual ~SeDefinitionEntityNode(); // 0x00542E10
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00544CD0
	virtual int OnScheduledForDeletion(); // 0x005429D0
	virtual void OnDelete() override; // 0x0069E110
	virtual int OnCreatedObjectFromFile() override; // 0x00544890
	virtual SE_RTTI* GetSE_RTTI() const; // 0x00542850
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x00542850
	virtual SeManagerBase* GetManager() const; // 0x00542860
	virtual int GetManagerListVisible(); // 0x00542880
	virtual unsigned int GetMetaFileSerialise() const override; // 0x00542890
	virtual void SetMetaFileSerialise(unsigned int); // 0x005428A0
	virtual SePtr<SeInstanceNode> Instance(const char* name, SeInstanceNode* parent, unsigned int flags); // 0x00542AB0

	void BindSlModel(SlResPtr<SlModel> model);  // 0x005429F0
	void Cleanup(SlRenderContext&, void*);  // 0x00542940
	static SE_RTTI m_SE_RTTI;  // 0x00EB2798

	SeDefinitionEntityNode();  // 0x00542830
	void GetMetaFileSerialiseTail();  // 0x00542895

	SlResPtr<SlModel> m_model; // +0xD0
};

#include "SlCore/Common/SlColourf.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SlSceneManager/Common/SlSceneModel.h"

class SeManagerBase;

class SeInstanceEntityNode : public SeInstanceTransformNode
{
public:
	// m_drawMask: what the entity has made for itself of the shared model. Guessed: the names.
	enum
	{
		kOwnModel_Instance = 0x2000,  // a model of its own
		kOwnModel_Materials = 0x4000  // materials of its own
	};

	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00545FE0
	virtual int OnCreateObjects(); // 0x005437D0
	virtual int OnScheduledForDeletion(); // 0x00542B90
	virtual void OnDelete() override; // 0x0044C020
	virtual int OnPostLoadResolve(); // 0x00542670
	virtual int OnCreatedObjectFromFile() override; // 0x00544830
	virtual SE_RTTI* GetSE_RTTI() const; // 0x00542320
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x00542320
	virtual SeManagerBase* GetManager() const; // 0x00542330
	virtual int GetManagerListVisible(); // 0x00542350
	virtual unsigned int GetMetaFileSerialise() const; // 0x00542360
	virtual void SetMetaFileSerialise(unsigned int); // 0x00542370
	virtual void OnRemovedFromGraph(); // 0x00543950
	virtual void OnAddedToGraph(); // 0x00544640
	virtual SlSceneRef<SlSceneObject> GetSlSceneObject(); // 0x0045BAE0
	virtual void OnUpdatedWorldMatrix(); // 0x00542F80
	virtual int SetAnimatorPtr(SeGraphNode* animator); // 0x00544750

	void OnSetDebugDynamicLodTask(SlRenderContext&, void*);  // 0x00542380
	union Flags
	{
		unsigned int m_SeInstanceEntityNodeFlagsStorage;
		struct
		{
			unsigned int m_forceForwardRender : 1;
			unsigned int m_shadowCast : 1;
			unsigned int m_isHidden : 1;
		};
	}; // the flag word. Guessed: the bit names.
	static void SetColourMul(SlRenderContext&, const Se_TPointerArray<SeGraphNode>&, const SlColourfRGBA&, unsigned int);
	static SE_RTTI m_SE_RTTI;  // 0x00E9D9E8

	SeInstanceEntityNode();  // 0x005422D0
	void SetForceForwardRenderTask(SlRenderContext&, void*);  // 0x005423B0
	void OnCleanupTask(SlRenderContext&, void*);  // 0x005426B0
	void DebugDisableDynamicLods();  // 0x00542BB0
	void OnUpdateWorldMatrixTask(SlRenderContext&, void*);  // 0x00542EC0
	// Not in the original: the uncapped loop's blended pose for one display frame (render thread)
	void OnUpdatePoseTask(SlRenderContext&, void*);
	void OnRemoveFromSceneManagerTask(SlRenderContext&, void*);  // 0x00543100
	void OnSetColourTask(SlRenderContext&, void*);  // 0x00543280
	void SetColourMul(const SlColourf<0, 1, 2, 3>&, unsigned int, int);  // 0x00543970
	static void SetColourMul(SePtr<SeGraphNode>&, const SlColourf<0, 1, 2, 3>&, unsigned int, unsigned int);  // 0x00543B80
	void SetColourAdd(const SlColourf<0, 1, 2, 3>&, unsigned int, int);  // 0x00543E00
	static void SetColourAdd(SePtr<SeGraphNode>&, const SlColourf<0, 1, 2, 3>&, unsigned int, unsigned int);  // 0x00544010
	void OnAddToSceneManagerTask(SlRenderContext&, void*);  // 0x00544210
	void OnAddToSceneManagerTaskNullModel(SlRenderContext&, void*);  // 0x00544710

	// Uncapped frame rate (not in the original game): the entities that moved in the last tick are sent to the
	// render thread again on each display frame, blended alpha of the way from their previous world matrix
	// (SeInterpolation.h). The pose stays the one the tick sent. Forget: the node leaves the graph or is deleted.
	// Snap: the node jumped this tick and is not blended.
	static void InterpolateRenderFrame(unsigned int tick, float alpha);
	// Not in the original: a transform node that follows a joint of an animator (the front end's navigator
	// locators, whose islands move too far in a tick to be blended): each display frame, the entities under it are
	// drawn where the joint is at the frame's time (the animator's streams sampled, SeAnimationSample). follow
	// false: no more, the entities sent their tick matrices again (before the animation stops or restarts, whose
	// frames would sample between the old and new streams, and before the node goes).
	static void FollowJointAtFrameTime(SeGraphNode* node, bool follow);
	// the followers' nodes for this display frame (after every blend, SeWindowManager_InterpolateRenderFrame)
	static void SendJointFollowers(unsigned int tick, float alpha);
	static void ForgetInterpolation(SeInstanceEntityNode* node);
	// Not in the original: a world point that moves with node, where the display frame being built draws it (as it is, for
	// a node that is neither an entity nor given to TrackDrawn). Main thread, while the draw group runs.
	static SlSimdMath::SlVector4 DrawnPoint(SeNodeBase* node, const SlSimdMath::SlVector4& point);
	// Not in the original: a node that is no entity itself (a racer's, over its models) moved to world in this tick:
	// DrawnPoint has it where the frame draws the entities under it. ForgetDrawn before it goes away.
	static void TrackDrawn(SeNodeBase* node, const SlSimdMath::SlMatrix4& world);
	static void ForgetDrawn(SeNodeBase* node);
	// Not in the original: the colour changes made in the last 60 Hz update under a ColourMotion sent again each
	// display frame, moved on toward their target by the frame's offset from the tick (seconds,
	// negative when behind it), after the tick's own
	static void InterpolateColours(float offset);
	// Not in the original: while one is alive, the colour changes made (SetColourMul / SetColourAdd) are fading,
	// each channel toward target at rate (per second), so they are drawn at the frame's time. Other changes are
	// drawn as they are set, as the original does.
	struct ColourMotion
	{
		ColourMotion(const float* target, const float* rate);
		~ColourMotion();
		const float* m_target;
		const float* m_rate;
		const ColourMotion* m_outer;
	};

	SlSceneRef<SlSceneModel> m_pSceneEntity; // +0x160
	char m_unknown164[0x4];
	unsigned int m_unknown168; // +0x168
	unsigned int m_unknown16C; // +0x16C
	Flags m_entityFlags; // +0x170
	int m_sortLayer; // +0x174
	unsigned int m_drawMask; // +0x178
	unsigned int m_pad17C; // +0x17C
};
