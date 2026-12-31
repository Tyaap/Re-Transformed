#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceCameraNode;
class SeMenu;

class SeCameraManager : public SeManagerBase
{
public:
	virtual ~SeCameraManager() {} // 0x0053E330
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0053C250
	virtual int OnCreateObjects() override; // 0x0053DEC0
	virtual SE_RTTI* GetSE_RTTI() const; // 0x0053DE60
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x0053DE60
	virtual SeManagerBase* GetManager() const; // 0x0053DE70
	virtual int GetManagerListVisible(); // 0x0053DE90
	virtual unsigned int GetMetaFileSerialise() const; // 0x0053DEA0
	virtual void SetMetaFileSerialise(unsigned int serialise); // 0x0053DEB0
	virtual int OnOpen() override; // 0x0052CCC0
	virtual void OnDeleteObjects() override; // 0x0053DFE0
	virtual void OnClose() override; // 0x0075B850

	SePtr<SeInstanceCameraNode> GetDebugCamera();  // 0x0053FA10 (SeRender/Common/SeCameraManager.inl)
	static SE_RTTI m_SE_RTTI;  // 0x00EB8DE0
	static SeCameraManager* ms_pSE_RTTI_SINGLETON;  // 0x00E9A384

	SeCameraManager();  // 0x0053DE40

	SePtr<SeInstanceCameraNode> m_defaultCamera; // +0xD0
	SePtr<SeInstanceCameraNode> m_debugCamera; // +0xD8
};

#include "SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

class SeCameraPlane
{
public:
	SeCameraPlane();  // 0x0053D0E0
	void Set(const SlSimdMath::SlVector4& normal, const SlSimdMath::SlVector4& point);  // 0x0053D100
	void Set(const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, const SlSimdMath::SlVector4& c);  // 0x0053D150
	float DistanceTo(const SlSimdMath::SlVector4& point) const;  // 0x0053D240

	SlSimdMath::SlVector4 m_plane; // +0x0
};

#include "SeSceneGraph/Common/SeTransform.h"

class SeInstanceNode;

class SeDefinitionCameraNode : public SeDefinitionTransformNode
{
public:
	virtual ~SeDefinitionCameraNode() {} // 0x0053D0A0
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0053C260
	virtual SE_RTTI* GetSE_RTTI() const; // 0x0053CFE0
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x0053CFE0
	virtual SeManagerBase* GetManager() const; // 0x0053CFF0
	virtual int GetManagerListVisible(); // 0x0053D010
	virtual unsigned int GetMetaFileSerialise() const; // 0x0053D020
	virtual void SetMetaFileSerialise(unsigned int serialise); // 0x0053D030
	virtual SePtr<SeInstanceNode> Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0053E000

	static SE_RTTI m_SE_RTTI;  // 0x00EB5990

	SeDefinitionCameraNode();  // 0x0053CF50

	float m_fov; // +0xD0
	float m_aspect; // +0xD4
	float m_nearPlane; // +0xD8
	float m_farPlane; // +0xDC
	float m_width; // +0xE0
	float m_height; // +0xE4
	unsigned int m_flags; // +0xE8
	unsigned int m_padEC; // +0xEC
};

class SeManagerBase;

class SeInstanceCameraNode : public SeInstanceTransformNode
{
public:
	virtual ~SeInstanceCameraNode() {} // 0x0053D380
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0053C820
	virtual int OnCreate() override; // 0x0053E180
	virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
	virtual SE_RTTI* GetSE_RTTI() const; // 0x0053D040
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x0053D040
	virtual SeManagerBase* GetManager() const; // 0x0053D050
	virtual int GetManagerListVisible(); // 0x0053D070
	virtual unsigned int GetMetaFileSerialise() const; // 0x0053D080
	virtual void SetMetaFileSerialise(unsigned int serialise); // 0x0053D090

	union Flags
	{
		unsigned int m_bSeInstanceCameraNodeFlags;
		struct
		{
			unsigned int m_perspective : 1;
			unsigned int m_unknownBit1 : 1;
			unsigned int m_unknownBit2 : 1;
			unsigned int m_leftHanded : 1;
		};
	}; // the flag word (attribute names: the word m_bSeInstanceCameraNodeFlags, Perspective bit 0; m_leftHanded (bit 3, LookAtLH) is descriptive)
	static SE_RTTI m_SE_RTTI;  // 0x00EB1958

	void SetAspect(float aspect);  // 0x0053CFC0
	float GetViewFov() const;  // not in the original: the vertical field of view drawn (degrees)
	SeInstanceCameraNode();  // 0x0053D280
	void BuildCameraMatrices(SlSimdMath::SlMatrix4& view, SlSimdMath::SlMatrix4& projection, SlSimdMath::SlMatrix4& viewProjection) const;  // 0x0053D3C0
	void BuildFrustumPlanes();  // 0x0053D520
	void TransformWorldPosition(const SlSimdMath::SlVector4& point, SlSimdMath::SlVector4& out);  // 0x0053D850
	void BuildCameraMatrices();  // 0x0053D8C0

	SlSimdMath::SlMatrix4 m_View; // +0x160
	SlSimdMath::SlMatrix4 m_Projection; // +0x1A0
	SlSimdMath::SlMatrix4 m_View_Projection; // +0x1E0
	float m_fov; // +0x220
	float m_aspect; // +0x224
	float m_nearPlane; // +0x228
	float m_farPlane; // +0x22C
	float m_width; // +0x230
	float m_height; // +0x234
	Flags m_cameraFlags; // +0x238
	// not in the original (padding there, 0x0BADF00D): how much taller the view is than the field of view gives, on a
	// screen narrower than 16:9 (SeWindowManager's update sets it; a value below 1, such as the padding's, counts as 1)
	float m_tallerView; // +0x23C
	SeCameraPlane m_frustumPlanes[6]; // +0x240
};
