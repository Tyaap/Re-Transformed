#pragma once
// Hand-written: SlSceneModel, the scene entity that draws a model (the original's functions:
// Id, Is, Process, GatherRenderables, NeedsProcess the entity's). No vtable of its own (only derived
// ones are made: SlSceneDecalModel, SeSceneModel);
// its class id is a function static.
// Known: the fields every constructor writes (set to 0, 0 and -1), the model drawn with
// the matrix, the entity's pass mask and the field SlSceneModel::Process uses, its release
// in the derived destructors, the 0xE0 size (SlSceneDecalModel's allocation).
// Guessed: the name of that field (the level of detail SlModel::Render is given).
// Not verified against the running game.
#include "SlModel/Common/SlModel.h"
#include "SlResPtr.h"
#include "SlSceneEntity.h"
#include "SlSceneRtti.h"

class SlSceneSortList;

class SlSceneModel : public SlSceneEntity
{
public:
	SlSceneModel() : m_sortLayer(0), m_lod(-1) {}

	// the class id (made on first use)
	static unsigned int ClassId()
	{
		static int s_id = SlSceneRtti::CreateId();
		return s_id;
	}

	virtual int Id() const { return static_cast<int>(ClassId()); }
	virtual int Is(unsigned int id);                                    // 0x0053A060
	virtual void Process(SlRenderContext& context, unsigned int pass, unsigned int, unsigned int flags);     // 0x006369C0
	virtual void GatherRenderables(SlRenderContext& context, unsigned int flags, unsigned int pass, SlSceneSortList* list);  // 0x006369F0

	// the model drawn (referenced; it takes the passes of its resource but the shadow one, bit 4)
	void SetModel(SlResPtr<SlModel> model);                        // 0x00537CA0
	SlResPtr<SlModel> GetModel() const;                           // 0x00537D80

	SlResPtr<SlModel> m_model;         // +0xD0 the model drawn
	int m_sortLayer;                        // +0xD4 the layer it sorts in (SlSceneSortEntry::MakeKey)
	int m_lod;                              // +0xD8 (-1)
	char m_unknownDC[0x4];
};
