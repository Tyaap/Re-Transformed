#pragma once
// A lens flare instance's render task per window, and the map from window to
// task.
#include "SlSceneManager/Common/SlSceneTask.h"
#include "SlLensFlareState.h"
#include "SlRender/PcDx9/SlRenderDevice.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SlCore/Common/SlStringT.h"
#include "SlSceneManager/Common/SlSceneRtti.h"
#include <map>

namespace SlSimdMath { class SlVector4; }

class SeWindowNode;
class SlPrimitive;
class SlMaterial2;
class SlVertexDeclaration;
class SlTexture;
class SlRenderContext;
class SlSceneManager;
struct IDirect3DQuery9;

// An instance's flags: the low half is its window mask, the next bit asks for a rebuild.
struct SlLensFlareBits
{
	unsigned int windowMask : 16;
	unsigned int rebuild : 1;
};

// The render task of one lens flare in one window (allocated 0x6A0 bytes, aligned 0x10).
class SlSceneTask_LensFlare : public SlSceneTask
{
public:
	SlSceneTask_LensFlare();  // 0x005348E0
	virtual ~SlSceneTask_LensFlare();  // 0x00534140
	static SlSceneRef<SlSceneTask_LensFlare> Create();  // 0x00534C10
	// the class id (made on first use)
	static int ClassId()
	{
		static int s_id = SlSceneRtti::CreateId();
		return s_id;
	}

	virtual int Id() const;  // 0x00534270
	virtual int Is(unsigned int id);  // 0x005342A0
	virtual void OnRefCount0();  // 0x00533CB0
	virtual void Process(SlRenderContext& context, SlSceneManager* manager);  // 0x005326A0

	void Init(SlRenderContext& context, const SlResPtr<SlTexture>& target);  // 0x00535020
	unsigned int GetOcclusionResult(SlRenderContext& context, int wait);  // 0x00530C10
	// the context is passed and not used
	void BeginOcclusionQuery(SlRenderContext& context);  // 0x00530BD0
	void EndOcclusionQuery(SlRenderContext& context);  // 0x00530BF0
	// Not in the original: reads the answer of the query in flight if it is back (m_lastSamples); whether a new query
	// can be issued (none in flight)
	int PollOcclusion(SlRenderContext& context);
	void SetTarget(SlRenderContext& context, const SlResPtr<SlTexture>& target);  // 0x00532610
	void SetState(SlRenderContext& context, const SlLensFlareState& state);  // 0x005334F0

	IDirect3DQuery9* m_pQuery; // +0x108 the occlusion query
	int m_queryInFlight; // +0x10C not in the original: the query was issued and its answer not read yet
	SlLensFlareState m_state; // +0x110
	SlStringT<char> m_textureName; // +0x640
	int m_bufferIndex; // +0x660 the primitive being filled
	SlResPtr<SlPrimitive> m_primitives[2]; // +0x664
	SlResPtr<SlTexture> m_texture; // +0x66C
	int m_hasFixedPosition; // +0x670
	SlSimdMath::SlVector4 m_fixedPosition; // +0x680
	float m_visibility; // +0x690
	unsigned int m_lastSamples; // +0x694 not in the original: the samples of the newest answer read
	// Not in the original: the pixels the quad of the query in flight covers when nothing hides it, and the share of them
	// the newest answer read saw (SeInstanceLensFlareNode::TestOcclusion)
	float m_queryPixels; // +0x698
	float m_visibleShare; // +0x69C
};

// What every lens flare task shares (one allocated on first use, 0xC bytes).
class SlLensFlareResources
{
public:
	void SetMissingTexture_Task(SlRenderContext& context, void*);  // 0x00531D90
	void SetDefaultTexture_Task(SlRenderContext& context, void*);  // 0x00531EB0
	void Create_Task(SlRenderContext& context, void* unused);  // 0x00534C90

	SlResPtr<SlVertexDeclaration> m_declaration; // +0x0
	SlResPtr<SlMaterial2> m_material; // +0x4
	char m_unknown8[0x4];
};

// A task's device listener: the occlusion query does not survive a device loss.
class SlLensFlareDeviceListener : public SlRenderDeviceListener
{
public:
	explicit SlLensFlareDeviceListener(SlSceneTask_LensFlare* owner)
		: m_pOwner(owner)
	{
	}
	virtual void OnDeviceReset(SlRenderContext& context);  // 0x00530E20
	virtual void OnDeviceLost(SlRenderContext& context);  // 0x00530E50

	SlSceneTask_LensFlare* m_pOwner; // +0x04
};

// The std::map<SeWindowNode *, SlSceneRef<SlSceneTask_LensFlare> > of an instance (the tree bodies are
// the library's instantiation).
class SlLensFlareData : public std::map<SeWindowNode*, SlSceneRef<SlSceneTask_LensFlare> >
{
};
