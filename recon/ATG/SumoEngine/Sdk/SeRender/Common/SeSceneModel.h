#pragma once
// Hand-written: SeSceneModel, an entity node's scene object (its own Id, Is, Process and NeedsProcess,
// SlSceneModel's GatherRenderables). 0x100 bytes, 16-aligned from the renderer (SeSceneModel::Create).
// It draws the model between two optional callbacks, each given its own data.
// Known: the vtable, the constructor, every field access. Guessed: the field names.
// Not verified against the running game.
#include "SlSceneManager/Common/SlSceneModel.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SlSceneManager/Common/SlSceneRtti.h"

class SeSceneModel : public SlSceneModel
{
public:
	// called around the model's drawing
	typedef void (*RenderCallback)(SlRenderContext& context, void* data);

	SeSceneModel();                                                     // 0x00542C20
	virtual ~SeSceneModel() {}                                          // 0x00542D60 (deleting)

	// the class id (made on first use)
	static unsigned int ClassId()
	{
		static int s_id = SlSceneRtti::CreateId();
		return s_id;
	}

	virtual int Id() const;                                             // 0x00542C70
	virtual int Is(unsigned int id);                                    // 0x00542CA0
	virtual void Process(SlRenderContext& context, unsigned int pass, unsigned int, unsigned int flags);     // 0x00542D00
	virtual int NeedsProcess() const;                                   // 0x00542CF0

	// a new one, referenced
	static SlSceneRef<SeSceneModel> Create();                      // 0x00543750

	RenderCallback m_pPreRender;            // +0xE0
	RenderCallback m_pPostRender;           // +0xE4
	void* m_pPreRenderData;                 // +0xE8
	void* m_pPostRenderData;                // +0xEC
	int m_needsProcess;                     // +0xF0 NeedsProcess's answer
	char m_unknownF4[0xC];
};
