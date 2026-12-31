#pragma once
#include "SlMaths/Common/SlMatrix4.h"
#include "SeCore/Common/SePtr.h"

class CGouraudObject;
class CGroupObject;
class CStringGenerator;
class CTextObject;
class CObjectEntry;
class CTextureObject;
class SiffRendererEm;
namespace Siff { namespace KeyFrame { class GouraudKeyFrameData; }}
namespace Siff { namespace KeyFrame { class KeyFrameData; }}
namespace Siff { namespace Object { struct TextObject; }}

void SiffRendererEm_RenderKeyframeGouraud(SiffRendererEm* renderer, const Siff::KeyFrame::GouraudKeyFrameData& state, const CObjectEntry* parent,
	const CGouraudObject& object);  // 0x0049EDC0
void SiffRendererEm_RenderKeyframeQuad(SiffRendererEm* renderer, const Siff::KeyFrame::KeyFrameData& state, const CTextureObject& object,
	const CObjectEntry* parent);  // 0x0049EBB0
void SiffRendererEm_Initialise();  // 0x0049E230

class SeDefinitionMaterialNode;
class SlRenderContext;
class SlVertexDeclaration;

class SiffRendererEm
{
public:
	SiffRendererEm();  // 0x0049E380
	~SiffRendererEm();  // 0x0049E3D0
	static void InitMaterials_OnCreateRuntimeMaterialTask_AllInOneGo_OnePrimType(SlRenderContext& context, int kind, unsigned int materialHash,
		SlVertexDeclaration* declaration, void* data);  // 0x0049FFA0
	static void InitMaterials_OnCreateRuntimeMaterialTask_AllInOnceGo(SlRenderContext& context, void* data);  // 0x004A0330
	void Initialise_Materials();  // 0x004A03A0

	SlSimdMath::SlMatrix4 m_transform; // +0x0
	float m_unknown40; // +0x40
	float m_styleDepths[15]; // +0x44
	SePtr<SeDefinitionMaterialNode> m_materials[15][2]; // +0x80
};
void __fastcall SiffRendererEm_RenderKeyframeText(const Siff::KeyFrame::KeyFrameData* frame, const CTextObject* object, SiffRendererEm* renderer,
	const CGroupObject* group, CStringGenerator* generator, Siff::Object::TextObject* text);
