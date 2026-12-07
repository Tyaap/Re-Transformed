#pragma once
#include "SlSceneManager/Common/SlSceneRtti.h"

// Hand-written: SlSceneEntity, the scene object the scene manager keeps in its entity list and sphere
// tree: masks for the layers / windows / passes it is drawn in, its world matrix and spheres, its
// sort keys and the view state and visibility cell the scene tasks fill in.
// Known: the virtual functions (the empty Process, GatherRenderables and a NeedsProcess returning 0;
// derived tasks override all three), every field the
// constructor writes, and the 0xD0 size (SeSceneManagerTask's own fields start there). Guessed:
// the names of the masks from their use in SlSceneManager::GatherRenderables and the scene tasks.
// Not verified against the running game.
// No vtable of its own; the number of its virtual functions is unknown.
class SlSceneObject : public SlSceneRtti
{
public:
    virtual int Is(unsigned int);
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline

    // Is(unsigned int);  // 0x0044C1B0

    unsigned int m_layerMask; // +0x8
    unsigned int m_drawFlags; // +0xC
    unsigned int m_windowMask; // +0x10

    // the masks are set through these (a compare before the store, inline; Guessed: the names)
    void SetLayerMask(unsigned int mask) { if (m_layerMask != mask) { m_layerMask = mask; } }
    void SetDrawFlags(unsigned int flags) { if (m_drawFlags != flags) { m_drawFlags = flags; } }
    void SetWindowMask(unsigned int mask) { if (m_windowMask != mask) { m_windowMask = mask; } }
};

#include "SlMaths/Common/SlCullSphere.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneViewState.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlSceneRtti.h"

class SlRenderContext;
class SlSceneSortList;
namespace SlSimdMath { class SlVector4; }

class SlSceneEntity : public SlSceneObject
{
public:
	SlSceneEntity();                                                    // 0x0062A320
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
	int IsVisibleIn(SlRenderContext& context) const;                  // 0x00635FE0
	// the world sphere (and the sphere tree's copy) from the matrix and the local sphere
	void UpdateCullSphere();                                            // 0x0044C270

	// +0x08 m_layerMask (the layers it is drawn on: all asked-for ones must be set), +0x0C
	// m_drawFlags and +0x10 m_windowMask (-1: every window) are SlSceneObject's
	// set through this (a compare before the store, inline; Guessed: the names: the bits are of the
	// cameras' gather mask space, 0x3F000 or 0)
	void SetRenderMask(unsigned int mask) { if (m_renderMask != mask) { m_renderMask = mask; } }
	unsigned int m_renderMask;          // +0x14
	SlCullSphere* m_pCullSphere;          // +0x18 its copy in the manager's sphere tree
	unsigned int m_passFlags;               // +0x1C the passes it takes part in (any of them)
	unsigned int m_unknown20;              // +0x20 (-1)
	SlSimdMath::SlMatrix4 m_matrix;       // +0x30 world matrix (identity)
	SlSimdMath::SlVector4 m_boundingSphere;   // +0x70 local sphere
	SlCullSphere m_cullSphere;            // +0x80 world sphere
	int m_sortKey;                          // +0x90
	int m_sortKey2;                         // +0x94
	char m_unknown98[0x20];
	unsigned int m_unknownB8;              // +0xB8
	SlSceneViewState m_viewState;         // +0xBC the view state a task last saw it in
	unsigned short m_cell;                  // +0xC0 visibility grid cell (1-based, 0: none)
	char m_padC2[0x2];
	char m_unknownC4[0xC];
};
