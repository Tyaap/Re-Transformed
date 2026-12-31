#pragma once
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SceneTask.h"
#include "MiniMapSetupRecord.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

class Racer;
class SE_RTTI;
class SeAttribute;
class SeManagerBase;
class SeMenu;
namespace MiniMap { class MiniMapTrackGen_Full; }

namespace MiniMap
{
class InstanceNode : public SeInstanceNode
{
public:
	virtual ~InstanceNode(); // 0x0067AF10
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) {} // 0x0079C370
	virtual int OnCreate() override; // 0x0067CF80
	virtual int OnScheduledForDeletion() override; // 0x0067B280
	virtual void OnUpdate() override; // 0x0067A950
	virtual int OnCreatedObjectFromFile() override; // 0x00685830
	virtual SE_RTTI* GetSE_RTTI() const override; // 0x0067AEB0
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x0067AEB0
	virtual SeManagerBase* GetManager() const override; // 0x0067AEF0
	virtual int GetManagerListVisible() override; // 0x0067AEC0
	virtual unsigned int GetMetaFileSerialise() const override; // 0x0067AED0
	virtual void SetMetaFileSerialise(unsigned int) override; // 0x0067AEE0
	virtual void OnActivateRender() override; // 0x0067AA30

	static SE_RTTI m_SE_RTTI;  // 0x00EACAF8

	InstanceNode();  // 0x0067AE70
	void RenderTask_Add(SlRenderContext& context, void*);  // 0x0067AFD0
	void RenderTask_Remove(SlRenderContext& context, void*);  // 0x0067B0E0
	void RenderTask_Delete(SlRenderContext&, void*);  // 0x0067B1E0
	void RemoveRenderTask();  // 0x0067B2C0
	void RenderTask_Create(SlRenderContext& context, void* data);  // 0x0067CDF0
	void RenderTask_SetView(SlRenderContext&, void*);  // not in the original: the tick's view and projection

	int m_ready; // +0x80
	SlSceneRef<MiniMap::SceneTask> m_task; // +0x84
	MiniMap::MiniMapTrackGen_Full* m_pTrackGen; // +0x88
	const MiniMapSetupRecord* m_pSetup; // +0x8C
	Racer* m_pPlayer; // +0x90
	int m_isFinale; // +0x94
};
}
