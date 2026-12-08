#pragma once
#include "SlResPtr.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlSceneRtti.h"
#include "SlSceneEntity.h"

class SlCamera;
class SlRenderContext;

class SlSceneCamera : public SlSceneObject
{
public:
	int Id() const;  // 0x00637120
	void Apply(SlRenderContext&);  // 0x004615C0
	virtual ~SlSceneCamera();  // 0x006371A0
	void SetWorldMatrix(SlRenderContext&, const SlSimdMath::SlMatrix4& world);
	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }
	void SetWorldMatrix(unsigned int, const SlSimdMath::SlMatrix4&);  // 0x00636D60
	SlSceneCamera();  // 0x00637080
	int Is(unsigned int);  // 0x00637150

	// stores the mask only when it changes; Guessed: the name
	void SetGatherMask(unsigned int mask)
	{
		if (m_gatherMask != mask)
		{
			m_gatherMask = mask;
		}
	}

	unsigned int m_gatherMask; // +0x14
	unsigned int m_unknown18; // +0x18
	SlResPtr<SlCamera> m_pCamera; // +0x1C
	SlSimdMath::SlMatrix4 m_worldMatrix; // +0x20
	SlSimdMath::SlMatrix4 m_viewMatrix; // +0x60
};
