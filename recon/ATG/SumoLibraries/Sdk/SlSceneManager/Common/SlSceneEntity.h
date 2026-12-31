#pragma once
#include "SlSceneRtti.h"

// The bits of the draw / layer masks, the windows' render masks and the cameras' gather masks: one per view for what is
// drawn, one per view for its lights. Guessed: the names.
enum
{
	SlSceneLayer_View0 = 0x1,
	SlSceneLayer_Views = 0x3F,  // one bit per view
	SlSceneLayer_AllViews = 0xFFF,
	SlSceneLayer_Light0 = 0x1000,
	SlSceneLayer_Lights = 0x3F000,  // the same views, for lights
	SlSceneLayer_AllLights = 0xFFF000,
	SlSceneLayer_ShadowCaster = 0x1000000,
	SlSceneLayer_ViewsExtra = 0x10000000,
	SlSceneLayer_LightsExtra = 0x20000000,
	SlSceneLayer_Camera = 0x40000000  // the window cameras
};

// The render passes (SlSceneEntity::m_passFlags, the model resources' and the pass argument of Process). Guessed: the names.
enum SlScenePass
{
	SlScenePass_Opaque = 1,
	SlScenePass_AlphaTest = 2,  // drawn after the opaque ones, instanced like them
	SlScenePass_Translucent = 4,  // sorted, one by one
	SlScenePass_Light = 8,
	SlScenePass_ForceForward = 0x10  // an opaque entity kept out of the deferred passes
};

// SlSceneEntity, the scene object the scene manager keeps in its entity list and sphere tree: masks for the layers /
// windows / passes it is drawn in, its world matrix and spheres, its sort keys and the view state and visibility cell
// the scene tasks fill in. Guessed: the names of the masks from their use in SlSceneManager::GatherRenderables and the
// scene tasks.
class SlSceneObject : public SlSceneRtti
{
public:
	virtual int Is(unsigned int id);  // 0x0044C1B0
	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }

	unsigned int m_layerMask; // +0x8
	unsigned int m_drawFlags; // +0xC
	unsigned int m_windowMask; // +0x10

	// the masks are set through these (only stored when they change; Guessed: the names)
	void SetLayerMask(unsigned int mask)
	{
		if (m_layerMask != mask)
		{
			m_layerMask = mask;
		}
	}
	void SetDrawFlags(unsigned int flags)
	{
		if (m_drawFlags != flags)
		{
			m_drawFlags = flags;
		}
	}
	void SetWindowMask(unsigned int mask)
	{
		if (m_windowMask != mask)
		{
			m_windowMask = mask;
		}
	}
};

#include "SlMaths/Common/SlCullSphere.h"
#include "SlSceneViewState.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlVector4.h"

class SlRenderContext;
class SlSceneSortList;
namespace SlSimdMath { class SlVector4; }

class SlSceneEntity : public SlSceneObject
{
public:
	SlSceneEntity();  // 0x0062A320
	// the class id (made on first use)
	static int ClassId()
	{
		static int s_id = SlSceneRtti::CreateId();
		return s_id;
	}

	virtual int Id() const; // 0x0062A3C0
	// the entity's class, then the bases above it
	virtual int Is(unsigned int id)
	{
		if (id == static_cast<unsigned int>(ClassId()) || SlSceneObject::Is(id) != 0)
		{
			return 1;
		}
		return 0;
	}
	virtual void Process(SlRenderContext&, unsigned int, unsigned int, unsigned int) {} // 0x00431BA0
	virtual void GatherRenderables(SlRenderContext& context, unsigned int flags, unsigned int pass, SlSceneSortList* list); // 0x0062A2D0
	virtual int NeedsProcess() const { return 0; } // 0x0045FC10
	int IsVisibleIn(SlRenderContext& context) const;  // 0x00635FE0
	// the world sphere (and the sphere tree's copy) from the matrix and the local sphere
	void UpdateCullSphere();  // 0x0044C270

	// SetRenderMask stores the mask only when it changes. Guessed: the names: the bits are of the
	// cameras' gather mask space (0x3F000 or 0).
	void SetRenderMask(unsigned int mask)
	{
		if (m_renderMask != mask)
		{
			m_renderMask = mask;
		}
	}
	unsigned int m_renderMask; // +0x14
	SlCullSphere* m_pCullSphere; // +0x18 its copy in the manager's sphere tree
	unsigned int m_passFlags; // +0x1C the passes it takes part in (any of them)
	unsigned int m_unknown20; // +0x20 (-1)
	SlSimdMath::SlMatrix4 m_matrix; // +0x30 world matrix (identity)
	SlSimdMath::SlVector4 m_boundingSphere; // +0x70 local sphere
	SlCullSphere m_cullSphere; // +0x80 world sphere
	int m_sortKey; // +0x90
	int m_sortKey2; // +0x94
	char m_unknown98[0x20];
	unsigned int m_unknownB8; // +0xB8
	SlSceneViewState m_viewState; // +0xBC the view state a task last saw it in
	unsigned short m_cell; // +0xC0 visibility grid cell (1-based, 0: none)
	char m_padC2[0x2];
	char m_unknownC4[0xC];
};
