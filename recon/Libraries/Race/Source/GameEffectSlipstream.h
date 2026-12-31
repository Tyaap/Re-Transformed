#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionNodeSlipstream : public SeDefinitionTransformNode
{
public:
	virtual ~SeDefinitionNodeSlipstream(); // 0x0067D680
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0067D0E0
	virtual int OnCreate() override; // 0x00666620
	virtual void OnDelete() { SeDefinitionTransformNode::OnDelete(); } // 0x0069E110
	virtual SE_RTTI* GetSE_RTTI() const override; // 0x0067D0A0
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x0067D0A0
	virtual SeManagerBase* GetManager() const override; // 0x0067D5C0
	virtual int GetManagerListVisible() override; // 0x0067D0B0
	virtual unsigned int GetMetaFileSerialise() const override; // 0x0067D0C0
	virtual void SetMetaFileSerialise(unsigned int) override; // 0x0067D0D0
	virtual SePtr<SeInstanceNode> Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0067EC30

	static SE_RTTI m_SE_RTTI;  // 0x00EA51D8
	void OnCreateTask(SlRenderContext&, void*);

	SeDefinitionNodeSlipstream();  // 0x0067D080
};

#include "SeCore/Common/SeTickRate.h"

namespace SlSimdMath { class SlVector4; }

class slipNode
{
public:
	slipNode();  // 0x0067D5E0

	SlSimdMath::SlVector4 m_position; // +0x0
	SlSimdMath::SlVector4 m_vertices[9]; // +0x10
	float m_fade; // +0xA0
	float m_birthTime; // +0xA4
	float m_textureV; // +0xA8
	unsigned char m_flag; // +0xAC
};

#include "SlSceneManager/Common/SlSceneRef.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SlCore/Common/SlColour.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SeParticle/Common/SeParticleReference.h"
#include "SlRender/Common/SlMaterial2.h"

class Racer;
class SeManagerBase;

class SeInstanceNodeSlipstream : public SeInstanceTransformNode
{
public:
	virtual ~SeInstanceNodeSlipstream(); // 0x0067ED10
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0067D0F0
	virtual int OnCreate() override; // 0x00665DB0
	virtual int OnCreateObjects() override; // 0x0067E320
	virtual int OnScheduledForDeletion() override; // 0x0067F190
	virtual void OnPostUpdate() override; // 0x0067EE70
	virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
	virtual SE_RTTI* GetSE_RTTI() const override; // 0x0067E640
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x0067E640
	virtual SeManagerBase* GetManager() const override; // 0x0067E680
	virtual int GetManagerListVisible() override; // 0x0067E650
	virtual unsigned int GetMetaFileSerialise() const override; // 0x0067E660
	virtual void SetMetaFileSerialise(unsigned int) override; // 0x0067E670
	virtual void OnRemovedFromGraph() override; // 0x0067E800
	virtual void OnAddedToGraph() override; // 0x0067E820
	virtual SlSceneRef<SlSceneObject> GetSlSceneObject() override; // 0x0067E6A0
	virtual void OnSceneManager_Task(SlRenderContext&, const SlSimdMath::SlMatrix4&, unsigned int) override; // 0x0067F8E0
	virtual void OnUpdatedWorldMatrix() override; // 0x0067E7E0
	virtual bool IsLoading() { return false; } // 0x0045FC10
	virtual void Init(); // 0x0067F1B0
	virtual void Destroy(); // 0x0067E840
	virtual void Start(float time); // 0x0067D520
	virtual void Stop(); // 0x0067D570
	virtual void Render(); // 0x0075B850
	virtual void Respot(); // 0x0067D580

	void OnUpdatedWorldMatrixTask(SlRenderContext&, void* data);  // 0x0067D6C0
	void SetRenderBuffer(SlRenderContext&, void* data);  // 0x0067D510
	SlSimdMath::SlVector4 GetRacerPositon() const;  // 0x0067D700
	void GenerateVerts(SlRenderContext& context, SlSimdMath::SlVector4*, SlColour<0, 1, 2, 3>*, SlSimdMath::SlVector4*);  // 0x0067E290
	void AddVertPair(int index, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&);  // 0x0067DC30
	void Decay(float timeStep);  // 0x0067D100
	void CollectNodes();  // 0x0067D2C0
	static SE_RTTI m_SE_RTTI;  // 0x00EA2970

	void Addpoint(const SlSimdMath::SlVector4& point);  // 0x0067D290
	void SetMaterial(unsigned int material);  // 0x0067D5B0
	void GeneratePoints(unsigned int index);  // 0x0067D760
	void OnAddToSceneManagerTask(SlRenderContext&, void*);  // 0x0067E110
	void OnRemoveFromSceneManagerTask(SlRenderContext&, void*);  // 0x0067E1E0
	SeInstanceNodeSlipstream();  // 0x0067E4B0
	void OnScheduledForDeletionTask(SlRenderContext&, void*);  // 0x0067E920
	void FindTex();  // 0x0067ED50
	void RenderTask1(SlRenderContext& context);  // 0x0067F1D0
	void RenderTask(SlRenderContext& context);  // 0x0067F840
	void RenderTaskPoints(SlRenderContext&, unsigned int);  // the original RenderTask; RenderTask pins the head first

	// room for the points of the highest tick rate: one is laid at every tick (Slipstream_Points; the original's 20)
	enum { kMaxPoints = 19 * (SeTickRate::kMaxRate / SeTickRate::kBaseRate) + 1 };

	char m_unknown160[0x20];
	int m_started; // +0x180
	Racer* m_pRacer; // +0x184
	SlSceneRef<SeSceneManagerTask> m_sceneTask; // +0x188
	unsigned int m_nextPoint; // +0x18C
	unsigned int m_pointsUsed; // +0x190
	float m_time; // +0x194
	float m_lastPointTime; // +0x198
	float m_unknown19C; // +0x19C
	float m_fadeDelay; // +0x1A0
	float m_fadeInTime; // +0x1A4
	float m_activeTime; // +0x1A8
	float m_distance; // +0x1AC
	slipNode m_points[kMaxPoints]; // +0x1B0
	slipNode m_drawPoints[2][kMaxPoints]; // +0xF70
	int m_buildBuffer; // +0x2AF0
	int m_drawBuffer; // +0x2AF4
	SlColour<0, 1, 2, 3> m_colour; // +0x2AF8
	SlSimdMath::SlVector4 m_vectorA; // +0x2B00
	SlSimdMath::SlVector4 m_vectorB; // +0x2B10
	char m_unknown2B20[0x10];
	// (the original's vertices, 400 of them from +0x2B30, are GameEffectSlipstream.cpp's g_Slipstream_vertPositions, shared)
	SlSimdMath::SlVector4 m_profilePoints[9]; // +0x6370
	unsigned int m_pointCount; // +0x6400
	unsigned int m_pendingPoints; // +0x6404
	unsigned int m_firstPending; // +0x6408
	unsigned int m_vertCount; // +0x640C
	unsigned int m_vertsPerPoint; // +0x6410
	float m_length; // +0x6414
	float m_unknown6418; // +0x6418
	SlSimdMath::SlVector4 m_vectorC; // +0x6420
	int m_wasStarted; // +0x6430
	SlResPtr<SlTexture> m_texture; // +0x6434
	SlResPtr<SlMaterial2> m_pMaterial; // +0x6438
	unsigned int m_material; // +0x643C
	// not in the original (render thread): the tick of the update that built the buffer drawn (the head is
	// pinned at the frame's time from it; SeTickRate::FrameOffsetSince)
	unsigned int m_drawTick;
	// not in the original (main thread): the points built, handed over with them (m_pointCount and m_length are the
	// render thread's, as is m_drawPoints[1]; m_drawPoints[0] is built by the update)
	unsigned int m_builtCount;
	// not in the original: the points laid since the stream started (its first point faded out: 0)
	unsigned int m_runPoints;
	float m_builtLength;
};
