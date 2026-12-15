#pragma once
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SkidSegmentState.h"
#include "SlCore/Common/SlThBlockingBitDoler.h"
#include "CarSkidMarksTypes.h"
#include "SeParticle/Common/SeParticleReference.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SlPhysics/Common/Car/CarTyreMarkStrip.h"

namespace SlSimdMath { class SlVector4; }

class CarSkidMarkInterface;
class SlIndexStream;
class SlPrimitive;
class SlVertexDeclaration;
class SlVertexStream;

class CarSkidMarks : public SeInstanceNode
{
public:
	virtual ~CarSkidMarks(); // 0x00813610
	virtual int OnCreateObjects() override; // 0x008127D0
	virtual int OnScheduledForDeletion() override; // 0x00813650
	virtual void OnRender() override; // 0x008144B0
	virtual int OnReset() override; // 0x00811FA0
	virtual void OnRemovedFromGraph() override; // 0x00812D70
	virtual void OnAddedToGraph() override; // 0x00812DA0
	virtual void OnActivateRender() override; // 0x00814460
	virtual SlSceneRef<SlSceneObject> GetSlSceneObject() override; // 0x00812D20
	virtual void OnSceneManager_Task(SlRenderContext&, const SlSimdMath::SlMatrix4&, unsigned int) override; // 0x00814100

	static void LateInit(SlRenderContext&, void*);  // 0x00814490
	void SealedBuffer(SlRenderContext&, void*);  // 0x00812D50
	void ReceivedNewDeltaBuffer(SlRenderContext&, CarSkidMarkDelta*);  // 0x00812980
	CarSkidMarks(bool);   // the flag (more than two local players) is not read
	static CarSkidMarks* ms_pInstance;  // 0x00C4E9C0

	CarSkidMarkDelta* OpenDelta();  // 0x008118E0
	void OnAddToSceneManagerTask(SlRenderContext&, void*);  // 0x008120A0
	void OnRemoveFromSceneManagerTask(SlRenderContext&, void*);  // 0x008121C0
	void RefreshVertexStream(SlRenderContext&, CarSkidMarkDelta**, int);  // 0x00812290
	void OnScheduledForDeletionTask(SlRenderContext&, void*);  // 0x00812DE0
	void CreateVertexDeclaration(SlRenderContext&);  // 0x00813670
	void CreateVertexBuffers(SlRenderContext&);  // 0x008137A0
	void CreateIndexBuffer(SlRenderContext&);  // 0x00813B60
	void SetupMaterial(SlRenderContext&, int, unsigned int, unsigned int, unsigned int);  // 0x00813CC0
	void CreateMaterialsOnLoad(SlRenderContext&, void*);  // 0x00813FD0

	SlSceneRef<SeSceneManagerTask> m_sceneTask; // +0x80
	CarSkidMarkInterface* m_pInterfaces; // +0x84
	SlResPtr<SlVertexDeclaration> m_declaration; // +0x88
	SlResPtr<SlIndexStream> m_indices; // +0x8C
	SlResPtr<SlVertexStream> m_streams[2]; // +0x90
	unsigned int m_drawn[5]; // +0x98
	int m_currentStream; // +0xAC
	unsigned int* m_pDrawInfo; // +0xB0
	SkidMaterialSlot m_materials[5]; // +0xB4
	int m_ready; // +0x118
	unsigned int m_hasMarks; // +0x11C
	CarSkidMarkDelta* m_pDeltas; // +0x120
	SkidSegmentState* m_pStateBuffer; // +0x124
	SkidMarkVertex* m_pSampleBuffer; // +0x128
	CarSkidMarkDelta* m_pOpenDelta; // +0x12C
	CarSkidMarkDelta* m_pSealed[2]; // +0x130
	SlThBlockingBitDoler m_slots; // +0x138
	SkidMarkVertex* m_pVertices; // +0x158
	SkidSegmentState* m_pStates; // +0x15C
	SlResPtr<SlPrimitive> m_primitives[2]; // +0x160
	// Not in the original: the deltas sealed so far (OnRender), so a tip knows whether its delta is still open
	unsigned int m_sealedDeltas;
};

extern unsigned int g_CarTyreMarksPool_Usage;  // 0x00BC1CE4  surfaces that always mark

struct SkidMarkVertex;

class CarSkidMarkInterface : public CarTyreMarkSegment
{
public:
	virtual ~CarSkidMarkInterface(); // 0x00811800
	virtual bool OnAddWidth(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, unsigned int, float) override; // 0x00811AF0
	virtual void OnContinueFrom(CarTyreMarkSegment*) override; // 0x00811E80
	virtual int OnDecay(float) override; // 0x00811F20
	virtual void OnRenderSurfaceChanged() {} // 0x0075B850

	void AddVertex(const SkidMarkVertex* vertex);  // 0x00811930

	CarSkidMarkInterface();  // 0x008117D0
	void SetDecay(unsigned char);  // 0x00811A00
	void ResetSegment();  // 0x00811A80
	// Not in the original: OnAddWidth's vertex (with tip, false unless it follows an accepted point of this segment),
	// and a step's provisional point after the accepted ones (CarTyreMarkSegment::OnSetTip)
	bool BuildWidth(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, unsigned int, float,
		SkidMarkVertex& vertex, int tip);
	virtual void OnSetTip(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, unsigned int, float) override;
	virtual void OnClearTip() override;

	unsigned int m_segment; // +0x14
	CarSkidMarks* m_pMarks; // +0x18
	// Not in the original: a tip is drawn (one vertex past the accepted ones), and the seal count when it was added
	int m_tipActive;
	unsigned int m_tipSeal;
	// Not in the original: the decay not yet applied (OnDecay at a fast tick rate)
	float m_decayCarry;
};
