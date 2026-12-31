#pragma once
// SlSceneDecal, the scene entity a decal is drawn with (its own Id, Is, Process and
// GatherRenderables). Beyond the scene entity it keeps the primitive and the material it draws (both counted
// resources), the layer it sorts in and whether it is drawn as it is (otherwise it is projected onto what is already
// drawn, in Process). 0xE0 bytes from the scene allocator (SlSceneDecal::Create). Guessed: the member names.
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SlResPtr.h"
#include "SlSceneEntity.h"
#include "SlSceneRef.h"
#include "SlSceneRtti.h"

class SlSceneSortList;

class SlSceneDecal : public SlSceneEntity
{
public:
	SlSceneDecal() : m_sortLayer(0), m_plain(1)
	{
		m_passFlags = SlScenePass_Opaque;
	}
	// the destructor is the implicit one: the material and the primitive let go, then the scene entity's.

	// the class id (made on first use)
	static unsigned int ClassId()
	{
		static int s_id = SlSceneRtti::CreateId();  // 0x00BC4078
		return s_id;
	}

	virtual int Id() const;  // 0x0053A0D0
	virtual int Is(unsigned int id);  // 0x0053A100
	virtual void Process(SlRenderContext& context, unsigned int pass, unsigned int, unsigned int flags);  // 0x00539210
	virtual void GatherRenderables(SlRenderContext& context, unsigned int flags, unsigned int pass, SlSceneSortList* list);  // 0x00538EF0

	void SetPrimitive(SlResPtr<SlPrimitive> primitive);  // 0x0053A170
	void SetMaterial(SlResPtr<SlMaterial2> material);  // 0x0053A230

	// a new one, referenced
	static SlSceneRef<SlSceneDecal> Create();  // 0x0053B6B0

	SlResPtr<SlPrimitive> m_primitive; // +0xD0 what is drawn
	SlResPtr<SlMaterial2> m_material; // +0xD4 what it is drawn with
	int m_sortLayer; // +0xD8 the layer it sorts in (after 0xE0)
	int m_plain; // +0xDC 1: drawn as it is (the default)
};
