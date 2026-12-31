#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlMatrix4.h"

class SeDefinitionNode;
class SeInstanceTransformNode;
class TriggerPhantomInstanceNode;
namespace SlSimdMath { class SlVector4; }

class TargetSmash_Target
{
public:
	// m_moveFlags. Guessed: the name.
	enum
	{
		kMove_Back = 1
	};

	void CheckHitByWeapon();  // 0x0088F2D0
	void SetPopup(unsigned int popup);  // 0x0088F340
	void Init();  // 0x0088F390
	void Remove();  // 0x0088F3F0
	void SetObjectMatrix(SlSimdMath::SlMatrix4& matrix);  // 0x0088F430
	void MoveTarget();  // 0x0088F4A0
	TargetSmash_Target();  // 0x0088F570
	void Activate(unsigned int active);  // 0x0088F620
	void AddCollisionNode(unsigned int targetIndex, SeDefinitionNode* definition);  // 0x0088F6A0
	void Reset();  // 0x0088F7A0

	SePtr<SeInstanceTransformNode> m_pObjectNode; // +0x0
	SePtr<TriggerPhantomInstanceNode> m_pCollisionNode; // +0x8
	SlSimdMath::SlMatrix4 m_matrix; // +0x10
	SlSimdMath::SlVector4 m_startPosition; // +0x50
	float m_popup; // +0x60
	unsigned int m_spawned; // +0x64
	unsigned int m_type; // +0x68
	unsigned int m_lap; // +0x6C
	unsigned int m_moveFlags; // +0x70
	float m_moveSpeed; // +0x74
	float m_popupMax; // +0x78
	unsigned int m_unknown7C; // +0x7C
	unsigned int m_unknown80; // +0x80
	int m_justReset; // +0x84
	float m_regenTimer; // +0x88
	unsigned int m_active; // +0x8C
};
