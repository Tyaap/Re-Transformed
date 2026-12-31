#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/CallbackObject.h"

class CCallbackObject;
class WeaponCamera;

class WeaponCamSTCB : public CSumoToolCallbackClass
{
public:
	virtual bool RenderObject(unsigned int, const CCallbackObject*, const PosData*) override; // 0x00685EF0

	WeaponCamera* m_pCamera; // +0x18
};

#include "SeSceneGraph/Common/SeInstanceNode.h"

class JumboMapHUD;
class Racer;
class SE_RTTI;
class SeAttribute;
class SeDefinitionMaterialNode;
class SeDefinitionTextureNode;
class SeInstanceCameraNode;
class SeManagerBase;
class SeMenu;
class WeaponObject;
namespace SlSimdMath { class SlVector4; }

class WeaponCamera : public SeInstanceNode
{
public:
	// GetRealWeaponType's camera kinds (the weapons it sorts into each). Guessed: the names.
	enum
	{
		kCameraKind_None = 0,
		kCameraKind_RCMissile = 1,
		kCameraKind_Mine = 2,
		kCameraKind_FirstPlace = 3,
		kCameraKind_Rocket = 4,
		kCameraKind_Blast = 5,
		kCameraKind_Boost = 6,
		kCameraKind_Warp = 7,
		kCameraKind_Flippy = 8,
		kCameraKind_Shield = 9,
		kCameraKind_Firework = 10
	};

	// Where the camera sits behind and above what it follows (WeaponCamera::TrackObject: back + backNoise * noise along
	// -forward, up + upNoise * noise along up, looking lookAhead ahead). Original signatures: TrackObject(const
	// SlMatrix4&, const CameraOffset&), static BlendOffsets(const CameraOffset&, const CameraOffset&, float) (the PC
	// passes the result in a hidden pointer). Guessed: the member names.
	class CameraOffset
	{
	public:
    	static CameraOffset BlendOffsets(const CameraOffset& a, const CameraOffset& b, float t);  // 0x00685520

    	float m_back; // +0x00
    	float m_backNoise; // +0x04
    	float m_up; // +0x08
    	float m_upNoise; // +0x0C
    	float m_lookAhead; // +0x10
	};

	virtual ~WeaponCamera(); // 0x00686790
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
	virtual int OnCreate() override; // 0x006867D0
	virtual int OnScheduledForDeletion() override; // 0x00686CB0
	virtual void OnDelete() override; // 0x0075B850
	virtual void OnUpdate() override; // 0x00686D90
	virtual int OnCreatedObjectFromFile() override; // 0x00685830
	virtual SE_RTTI* GetSE_RTTI() const override; // 0x00686260
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x00686260
	virtual SeManagerBase* GetManager() const override; // 0x006862A0
	virtual int GetManagerListVisible() override; // 0x00686270
	virtual unsigned int GetMetaFileSerialise() const override; // 0x00686280
	virtual void SetMetaFileSerialise(unsigned int) override; // 0x00686290

	void Disable();  // 0x00686330
	SePtr<SeDefinitionMaterialNode> GetMaterial() const;  // 0x00685EC0
	void EnsureWindowIsDisabled();  // 0x00685B50
	static SePtr<SeWindowNode> ms_pDRCWindow;  // 0x00BC79B4
	static SE_RTTI m_SE_RTTI;  // 0x00EA70B8

	void ForceTrackRacer(Racer* racer);  // 0x00685590
	int GetRealWeaponType(const WeaponObject* weapon);  // 0x00685640
	SlSimdMath::SlMatrix4 GetWeaponTrackMatrix(WeaponObject* weapon);  // 0x00685710
	void EnsureWindowIsEnabled();  // 0x00685800
	void WeaponDestroyed(WeaponObject* weapon);  // 0x00685870
	void WeaponLaunched(WeaponObject* weapon);  // 0x00685CC0
	WeaponCamera();  // 0x006861A0
	void SetJumboMapHUD(SePtr<JumboMapHUD> hud);  // 0x006862C0
	void TrackObject(const SlSimdMath::SlMatrix4& matrix, const WeaponCamera::CameraOffset& offset);  // 0x00686480

	WeaponCamSTCB* m_pCallback; // +0x80
	unsigned int m_unknown84; // +0x84
	SePtr<SeInstanceCameraNode> m_camera; // +0x88
	SePtr<JumboMapHUD> m_pJumboMapHUD; // +0x90
	SePtr<SeDefinitionMaterialNode> m_material; // +0x98
	SePtr<SeDefinitionTextureNode> m_texture; // +0xA0
	float m_clock; // +0xA8
	unsigned int m_trackingRacer; // +0xAC
	bool m_following; // +0xB0
	bool m_windowShown; // +0xB1
	bool m_followingRacer; // +0xB2
	Racer* m_pRacer; // +0xB4
	WeaponObject* m_pObject; // +0xB8
	SlSimdMath::SlVector4 m_lastPosition; // +0xC0
	float m_blend; // +0xD0
	float m_distance; // +0xD4
	SlSimdMath::SlMatrix4 m_matrix; // +0xE0
	CameraOffset m_offset; // +0x120
	unsigned char m_resetWeaponMatrix; // +0x134
	SlSimdMath::SlMatrix4 m_lastWeaponMatrix; // +0x140
	int m_hitRacerCount; // +0x180
	Racer* m_hitRacers[16]; // +0x184
	float m_hitTimer; // +0x1C4
	unsigned char m_callbacksInstalled; // +0x1C8
	bool m_weaponSoundPlaying; // +0x1C9
	int m_weaponSoundType; // +0x1CC
	static char alreadyExists;  // 0x00BC796C
	static WeaponCamera::CameraOffset ms_offsets[3];  // 0x00B650CC
};
