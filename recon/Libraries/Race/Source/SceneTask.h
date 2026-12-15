#pragma once
#include "SlMaths/Common/SlMatrix4.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlRender/Common/SlPrimitive.h"
#include "MiniMapSetupRecord.h"
#include "SlSceneManager/Common/SlSceneRtti.h"
#include "SlSceneManager/Common/SlSceneTask.h"

class SlSceneManager;
namespace MiniMap { class MiniMapTrackGen_Full; }

namespace MiniMap
{
class SceneTask : public SlSceneTask
{
public:
	virtual ~SceneTask(); // 0x0067BDC0
	virtual int Id() const override; // 0x0067B420
	virtual int Is(unsigned int) override; // 0x0067B450
	virtual void Process(SlRenderContext&, SlSceneManager*); // 0x0067BEF0

	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }

	void SetMapConstants(float*);  // 0x0067AA50
	void DrawTrack(SlRenderContext&);  // 0x0067AB30
	void DrawHighlightedTrack(SlRenderContext&);  // 0x0067AC50
	void DrawBackground(SlRenderContext&);  // 0x0067AD40
	SceneTask();  // 0x0067B2E0
	void DrawMarkers(SlRenderContext&, float, float, unsigned int);  // 0x0067B9B0
	void DrawOverlay(SlRenderContext&);  // 0x0067BE00
	void Create(SlRenderContext&);  // 0x0067C380

	SlResPtr<SlTexture> m_mapTexture; // +0x108
	SlResPtr<SlTexture> m_depthTexture; // +0x10C
	SlResPtr<SlMaterial2> m_material; // +0x110
	SlResPtr<SlVertexDeclaration> m_declaration; // +0x114
	SlResPtr<SlVertexDeclaration> m_unknown118; // +0x118
	SlResPtr<SlVertexStream> m_vertexStream; // +0x11C
	SlResPtr<SlPrimitive>* m_pPrimitives; // +0x120
	SlResPtr<SlPrimitive> m_background; // +0x124
	unsigned int m_numPrimitives; // +0x128
	SlSimdMath::SlMatrix4 m_view; // +0x130
	SlSimdMath::SlMatrix4 m_projection; // +0x170
	MiniMap::MiniMapTrackGen_Full* m_pTrackGen; // +0x1B0
	const MiniMapSetupRecord* m_pSetup; // +0x1B4
	int m_drawNoise; // +0x1B8
	// not in the original (the task is made at its size, MiniMapSceneTask_Create): the camera's eye, target and up at
	// the newest tick and their speeds (a second), set by InstanceNode::RenderTask_FrameView, and the view the track is
	// drawn with (the tick's, or uncapped the camera's at the frame's time)
	SlSimdMath::SlVector4 m_frameValues[3];
	SlSimdMath::SlVector4 m_frameRates[3];
	unsigned int m_frameSet;
	unsigned int m_frameTick; // the fast tick they were taken at (SeTickRate::g_simTick)
	SlSimdMath::SlMatrix4 m_drawView;
};
}
