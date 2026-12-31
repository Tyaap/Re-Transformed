#pragma once
#include "SlScenePostObject.h"
#include "SlSceneRtti.h"
#include "SlSceneTask.h"
#include "SlSceneRef.h"

class SlRenderContext;
class SlSceneManager;

class SlScenePostTask : public SlSceneTask
{
public:
	virtual ~SlScenePostTask(); // 0x004DC560
	virtual int Id() const override; // 0x004DC3C0
	virtual int Is(unsigned int) override; // 0x004DC3F0
	virtual void Process(SlRenderContext& context, SlSceneManager* scene); // 0x00928FB0

	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }

	SlScenePostTask();  // 0x004DC4E0
	// Guessed: the name.
	void SetObject(unsigned int index, const SlSceneRef<SlScenePostObject>& object)
	{
		if (index < m_numObjects)
		{
			m_pObjects[index] = object;
		}
	}

	unsigned int m_numObjects; // +0x108
	SlSceneRef<SlScenePostObject>* m_pObjects; // +0x10C
};

SlSceneRef<SlScenePostTask> SlScenePostTask_Create();  // 0x004DC460
