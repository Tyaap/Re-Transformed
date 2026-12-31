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

class SeDefinitionDynamicCubeMapRendererNode : public SeDefinitionTransformNode
{
public:
	// the "CycleType" attribute (m_flags bits 10..11): renders per full cube map x faces per render.
	enum
	{
		kCycleType_6x1 = 0,
		kCycleType_3x2 = 1,
		kCycleType_2x3 = 2,
		kCycleType_1x6 = 3
	};

	virtual ~SeDefinitionDynamicCubeMapRendererNode(); // 0x0056BC90
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0056D070
	virtual SE_RTTI* GetSE_RTTI() const override; // 0x0056BC30
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x0056BC30
	virtual SeManagerBase* GetManager() const override; // 0x0056BC40
	virtual int GetManagerListVisible() override; // 0x0056BC60
	virtual unsigned int GetMetaFileSerialise() const override; // 0x0056BC70
	virtual void SetMetaFileSerialise(unsigned int) override; // 0x0056BC80
	virtual SePtr<SeInstanceNode> Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0056CE70

	static SE_RTTI m_SE_RTTI;  // 0x00EB6310

	int GetFacesPerUpdate() const;  // 0x0056BB70
	SeDefinitionDynamicCubeMapRendererNode();  // 0x0056BBC0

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

class SeInstanceDynamicCubeMapRendererNode : public SeInstanceTransformNode
{
public:
	// m_faceFlags above the next face's byte. Guessed: the names.
	enum
	{
		kFace_ObjectsCreated = 0x100,
		kFace_Triggered = 0x200,
		kFace_Rendering = 0x400,
		kFace_Capture = 0x800  // write the faces to a file
	};

	virtual ~SeInstanceDynamicCubeMapRendererNode() {} // 0x004025E0
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0056B980
	virtual int OnCreate() override; // 0x0056DC50
	virtual int OnScheduledForDeletion() override; // 0x0056C6C0
	virtual void OnDelete() override; // 0x0056E5D0
	virtual SeOnGameResult OnGameStop(unsigned int) override; // 0x0056CF50
	virtual void OnUpdate() override; // 0x0056BE20
	virtual void OnTrigger() override; // 0x0056D690
	virtual void OnMessage(SeMessageBase*) override; // 0x0056C9F0
	virtual void OnRegisterNode() override; // 0x0056DAE0
	virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
	virtual SE_RTTI* GetSE_RTTI() const override; // 0x00402580
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x00402580
	virtual SeManagerBase* GetManager() const override; // 0x00402590
	virtual int GetManagerListVisible() override; // 0x004025B0
	virtual unsigned int GetMetaFileSerialise() const override; // 0x004025C0
	virtual void SetMetaFileSerialise(unsigned int) override; // 0x004025D0

	static SE_RTTI m_SE_RTTI;  // 0x00EBACC0

	// Construction and destruction (as the cube map renderer's): the object pointers start empty, the
	// face counter at 0xFF, the capture path empty.
	SeInstanceDynamicCubeMapRendererNode() : m_faceFlags(0)  // 0x00402390
	{
		m_faceFlags |= 0xFF;
	}
	void RemoveAllWindows();  // 0x0056BDD0
	void DisableWindow(unsigned int face);  // 0x0056BE50
	void OnStartRenderFaces(SlRenderContext&, void*);  // 0x0056BED0
	void DestroyObjects();  // 0x0056C130
	void CreateObjectsTask(SlRenderContext& context, void*);  // 0x0056C3B0
	void OnFinishRenderFaces(SlRenderContext& context, void*);  // 0x0056C6D0
	void OnRenderFace(SlRenderContext& context, void* data);  // 0x0056C840
	int Initialise();  // 0x0056CA30
	void FlushAndResetObjectsTask(SlRenderContext&, void*);  // 0x0056CD90
	void SetObjectNames(const char* name);  // 0x0056D7B0
	void AddAllWindows();  // 0x0056DC00

	SePtr<SeWindowNode> m_windows[6]; // +0x160
	SePtr<SeInstanceCameraNode> m_cameras[6]; // +0x190
	SePtr<SeDefinitionTextureNode> m_cubeTextureOverride; // +0x1C0
	SePtr<SeDefinitionTextureNode> m_cubeTexture; // +0x1C8
	SePtr<SeDefinitionTextureNode> m_depthTextures[6]; // +0x1D0
	SePtr<SeNodeBase> m_renderTexture; // +0x200
	union { unsigned int m_faceFlags; signed char m_nextFace; }; // +0x208
	SlStringT<char> m_capturePath; // +0x20C
};
