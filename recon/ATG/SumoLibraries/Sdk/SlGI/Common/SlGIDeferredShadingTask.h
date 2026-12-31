#pragma once
#include "SlMaths/Common/SlVector4.h"
#include "SlCore/Common/SlStringT.h"
#include "SlMaths/Common/SlAABB_MinMax.h"
#include "SlSceneManager/Common/SlSceneRtti.h"
#include "SlSceneManager/Common/SlSceneTask.h"

class SlMaterial2;
class SlRenderContext;
class SlSceneManager;
namespace SlSimdMath { class SlVector4; }

class SlSceneDeferredGIShadingTask : public SlSceneTask
{
public:
	void SetGiTexture(SlResPtr<SlTexture>, SlResPtr<SlTexture>, SlResPtr<SlTexture>);  // 0x0060D9E0
	void Init(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&,
		const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0060EB00
	void SetTargets(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&,
		const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0060EEF0
	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }
	void SetEnableGi(unsigned int enable);  // 0x0060D450
	void SetEnableGi(unsigned int enable, const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, const SlAABB_MinMax& box, const SlSimdMath::SlVector4& c);  // 0x0060D590
	SlSceneDeferredGIShadingTask();  // 0x0060D5F0
	int Id() const;  // 0x0060D700
	int Is(unsigned int id);  // 0x0060D730
	void OnRefCount0();  // 0x0060D890
	void ReleaseRenderTargetsForResize();  // 0x0060DBD0
	void RenderGiLight(SlRenderContext& context, SlSceneManager* scene);  // 0x0060DCE0
	void RenderLights(SlRenderContext& context, SlSceneManager* scene);  // 0x0060E9A0
	void Process(SlRenderContext& context, SlSceneManager* scene);  // 0x0060EA60

	SlResPtr<SlMaterial2> m_material; // +0x108
	SlResPtr<SlTexture> m_giTexture0; // +0x10C
	SlResPtr<SlTexture> m_giTexture1; // +0x110
	SlResPtr<SlTexture> m_giTexture2; // +0x114
	SlSimdMath::SlVector4 m_vectorA; // +0x120
	SlSimdMath::SlVector4 m_vectorB; // +0x130
	float m_unknown140; // +0x140
	unsigned int m_giEnabled; // +0x144
	float m_unknown148; // +0x148
	float m_unknown14C; // +0x14C
	SlAABB_MinMax m_box; // +0x150
	SlSimdMath::SlVector4 m_vectorC; // +0x170
};
