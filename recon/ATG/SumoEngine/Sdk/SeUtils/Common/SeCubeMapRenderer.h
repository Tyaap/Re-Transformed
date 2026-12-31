#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SlCore/Common/SlColourf.h"
#include "SeCubeMapRendererTypes.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionCubeMapRendererNode : public SeDefinitionTransformNode
{
public:
	// the "CycleType" attribute (m_flags bits 10..11): the renders a full cube map takes, times the faces per render.
	enum
	{
		kCycleType_6x1 = 0,
		kCycleType_3x2 = 1,
		kCycleType_2x3 = 2,
		kCycleType_1x6 = 3
	};

	virtual ~SeDefinitionCubeMapRendererNode(); // 0x0056D770
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0056D070
	virtual SE_RTTI* GetSE_RTTI() const override; // 0x0056D710
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x0056D710
	virtual SeManagerBase* GetManager() const override; // 0x0056D720
	virtual int GetManagerListVisible() override; // 0x0056D740
	virtual unsigned int GetMetaFileSerialise() const override; // 0x0056D750
	virtual void SetMetaFileSerialise(unsigned int) override; // 0x0056D760
	virtual SePtr<SeInstanceNode> Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0056EFF0

	static SE_RTTI m_SE_RTTI;  // 0x00EA5698

	SeDefinitionCubeMapRendererNode();  // 0x0056D6A0

	unsigned int m_resolution; // +0xD0
	SlColourfRGBA m_clearColour; // +0xD4
	float m_nearPlane; // +0xE4
	float m_farPlane; // +0xE8
	union
	{
		unsigned int m_flags;
		SeCubeMapRendererFlags m_bits;
		unsigned char m_format;
	}; // +0xEC
};

#include "SlCore/Common/SlStringT.h"
#include "SeRender/Common/SeWindow.h"
#include "SeRender/Common/SeCamera.h"
#include "SeRender/Common/SeTexture.h"

class SeMessageBase;

class SeInstanceCubeMapRendererNode : public SeInstanceTransformNode
{
public:
	// m_faceFlags above the next face's byte. Guessed: the names.
	enum
	{
		kFace_NextMask = 0xFF,
		kFace_ObjectsCreated = 0x100,
		kFace_Triggered = 0x200,
		kFace_Rendering = 0x400,
		kFace_Capture = 0x800  // write the faces to a file
	};

	virtual ~SeInstanceCubeMapRendererNode() {} // 0x00402350
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0056B980
	virtual int OnCreate() override; // 0x0056DC50
	virtual int OnScheduledForDeletion() override; // 0x0056C6C0
	virtual void OnDelete() override; // 0x0056E5D0
	virtual SeOnGameResult OnGameStop(unsigned int) override; // 0x0056F0D0
	virtual void OnUpdate() override; // 0x0056DCC0
	virtual void OnTrigger() override; // 0x0056D690
	virtual void OnMessage(SeMessageBase*) override; // 0x0056EA40
	virtual void OnRegisterNode() override; // 0x0056DAE0
	virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
	virtual SE_RTTI* GetSE_RTTI() const override; // 0x004022D0
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x004022D0
	virtual SeManagerBase* GetManager() const override; // 0x004022E0
	virtual int GetManagerListVisible() override; // 0x00402320
	virtual unsigned int GetMetaFileSerialise() const override; // 0x00402330
	virtual void SetMetaFileSerialise(unsigned int) override; // 0x00402340

	void RemoveWindows();
	void HideFace(unsigned int face);
	void DestroyObjects();
	void SetObjectNames(const char* name);
	void AddWindows();
	static SE_RTTI m_SE_RTTI;  // 0x00EA7578

	// Construction and destruction: the object pointers (six windows, cameras and depth textures, the
	// cube map texture, its override and the render texture) start empty, the face counter at 0xFF
	// (no faces under way), the capture path empty.
	SeInstanceCubeMapRendererNode() : m_faceFlags(0)  // 0x004020E0
	{
		m_faceFlags |= 0xFF;
	}
	void SetFace(unsigned int face);  // 0x0056DCF0
	void OnStartRenderFaces(SlRenderContext&, void*);  // 0x0056DF40
	void OnRenderFace_Pre(SlRenderContext&, void*);  // 0x0056E070
	void CreateObjectsTask(SlRenderContext& context, void*);  // 0x0056E310
	void OnFinishRenderFaces(SlRenderContext& context, void* data);  // 0x0056E5E0
	void OnRenderFace(SlRenderContext& context, void* data);  // 0x0056E8B0
	int Initialise();  // 0x0056EA90
	void FlushAndResetObjectsTask(SlRenderContext&, void*);  // 0x0056EF10

	SePtr<SeWindowNode> m_windows[6]; // +0x160
	SePtr<SeInstanceCameraNode> m_cameras[6]; // +0x190
	SePtr<SeDefinitionTextureNode> m_cubeTextureOverride; // +0x1C0
	SePtr<SeDefinitionTextureNode> m_cubeTexture; // +0x1C8
	SePtr<SeDefinitionTextureNode> m_depthTextures[6]; // +0x1D0
	SePtr<SeNodeBase> m_renderTexture; // +0x200
	union { unsigned int m_faceFlags; signed char m_nextFace; }; // +0x208
	SlStringT<char> m_capturePath; // +0x20C
};
