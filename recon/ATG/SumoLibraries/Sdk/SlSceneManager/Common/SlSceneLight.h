#pragma once
#include "SlMaths/Common/SlMatrix4.h"
#include "SlResPtr.h"
#include "SlRender/Common/SlLight.h"
#include "SlSceneRtti.h"
#include "SlSceneEntity.h"

class SlSceneLight : public SlSceneEntity
{
public:
	int Id() const;  // 0x00636BC0
	virtual ~SlSceneLight();
	void SetLight(const SlResPtr<SlLight>* reference);  // 0x00549AC0
	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }
	SlSceneLight();  // 0x00636BA0
	int Is(unsigned int id);  // 0x00636BF0

	SlResPtr<SlLight> m_light; // +0xD0
	unsigned int m_castShadows; // +0xD4
};
