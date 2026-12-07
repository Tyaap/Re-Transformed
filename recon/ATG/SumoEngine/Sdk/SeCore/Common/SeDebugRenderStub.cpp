#include "ATG/SumoEngine/Sdk/SeCore/Common/SeDebugRenderManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlAABBCE.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlAABB_MinMax.h"
#include "SeManagerBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

// The constructors of the classes registered with SE_RTTI from this file: the base class part,
// the vtable and the members set to their defaults.
// The stub draws nothing.
// The rest of the debug drawing interface: every call draws nothing. Names and order from the original's
// interface. Colours are packed 32-bit.

class SeMenu;
class SlTexture;

SeDebugRenderManager* SeDebugRenderManager::ms_pSE_RTTI_SINGLETON;                         // 0x00E9A364

SeDebugRenderManager::SeDebugRenderManager()
{
}

SeDebugRenderManager::~SeDebugRenderManager()
{
}

void SeDebugRenderManager::Circle3D(const SlSimdMath::SlMatrix4&, float, unsigned int, const SlColourRGBA&, unsigned int, bool) const
{
}

void SeDebugRenderManager::Circle3D(const SlSimdMath::SlVector4&, float, unsigned int, const SlColourRGBA&, unsigned int, bool) const
{
}

void SeDebugRenderManager::CircleMarker3D(const SlSimdMath::SlVector4&, float, float, unsigned int, const SlColourRGBA&, unsigned int, bool) const
{
}

void SeDebugRenderManager::SphereLine3D(const SlSimdMath::SlMatrix4&, float, const SlColourRGBA&, unsigned int) const
{
}

void SeDebugRenderManager::SphereLine3D(const SlSimdMath::SlVector4&, float, const SlColourRGBA&, unsigned int) const
{
}

void SeDebugRenderManager::Globe3D(const SlSimdMath::SlVector4&, const SlColourRGBA&, float, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int) const
{
}

void SeDebugRenderManager::CylinderLine3D(const SlSimdMath::SlMatrix4&, float, float, unsigned int, const SlColourRGBA&, unsigned int) const
{
}

void SeDebugRenderManager::CylinderLine3D(const SlSimdMath::SlVector4&, float, float, unsigned int, const SlColourRGBA&, unsigned int) const
{
}

void SeDebugRenderManager::Tri3D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::TriList3D(const SlSimdMath::SlVector4*, unsigned int, const SlColourRGBA*) const
{
}

void SeDebugRenderManager::TriStrip3D(const SlSimdMath::SlVector4*, unsigned int, const SlColourRGBA*) const
{
}

void SeDebugRenderManager::TriStrip3D(const SlSimdMath::SlVector4*, unsigned int, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::Quad3D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::QuadTex3D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&, SlTexture*) const
{
}

void SeDebugRenderManager::Box3D(const SlSimdMath::SlMatrix4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::Box3D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::Cone3D(const SlSimdMath::SlVector4&, float, float, unsigned int, const SlColourRGBA&, unsigned int) const
{
}

void SeDebugRenderManager::LineCone3D(const SlSimdMath::SlVector4&, float, float, unsigned int, const SlColourRGBA&, unsigned int, unsigned int, unsigned int) const
{
}

void SeDebugRenderManager::TranslateMarker3D(const SlSimdMath::SlMatrix4&, float, unsigned int, unsigned int, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4*) const
{
}

void SeDebugRenderManager::RotateMarker3D(const SlSimdMath::SlMatrix4&, float, unsigned int, unsigned int, float, const SlSimdMath::SlVector4&, const SlSimdMath::SlMatrix4&) const
{
}

void SeDebugRenderManager::ScaleMarker3D(const SlSimdMath::SlMatrix4&, float, unsigned int, unsigned int, float) const
{
}

void SeDebugRenderManager::AxisMarker3D(const SlSimdMath::SlMatrix4&, float, unsigned int, const SlColourRGBA&, const SlSimdMath::SlVector4&) const
{
}

void SeDebugRenderManager::LightMarker(const SlSimdMath::SlMatrix4&, const SlColourRGBA&, float, unsigned int) const
{
}

// no material stack: nothing pushed
int SeDebugRenderManager::PushMaterial(unsigned int) const
{
	return 0;
}

void SeDebugRenderManager::PopMaterial() const
{
}

void __fastcall DebugExpose_Ignore7(void*, int, int, int, int, int, int, int, int)
{
}

void __fastcall DebugExpose_Ignore8(void*, int, int, int, int, int, int, int, int, int)
{
}

void SeDebugRenderManager::LineCone3DMarker(const SlSimdMath::SlMatrix4&, const SlSimdMath::SlVector4&, float, float,
	unsigned int, const SlColourRGBA&, unsigned int, unsigned int, unsigned int) const
{
}

SE_RTTI* SeDebugRenderManager::GetSE_RTTI() const  // 0x0050BA70
{
	return &SeDebugRenderManager::m_SE_RTTI;
}

SE_RTTI* SeDebugRenderManager::GetSE_RTTIPtr() const
{
	return &SeDebugRenderManager::m_SE_RTTI;
}

SeManagerBase* SeDebugRenderManager::GetManager() const  // 0x0050BA80
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDebugRenderManager::GetManagerListVisible()  // 0x0050BAA0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDebugRenderManager::GetMetaFileSerialise() const  // 0x0050BAB0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDebugRenderManager::SetMetaFileSerialise(unsigned int serialise)  // 0x0050BAC0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// 0x0075B850 folded with the other empty functions on PC (the release build prints no debug text)
void SeDebugText(float, float, unsigned int, const char*, ...)
{
}

// not shown in the editor
void SeDebugRenderManager::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
	m_SE_RTTI.m_classShowInEditor = 0;
}

void SeDebugRenderManager::Line2D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::Line2D(float, float, float, float, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::Line2D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::LineList2D(const SlSimdMath::SlVector4*, unsigned int, const SlColourRGBA*) const
{
}

void SeDebugRenderManager::LineStrip2D(const SlSimdMath::SlVector4*, unsigned int, const SlColourRGBA*) const
{
}

void SeDebugRenderManager::RectLine2D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::Rect2D(float, float, float, float, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::Bar2D(const Se_TRect<float>&, const SlColourRGBA&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::Bar2D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::RectTex2D(const Se_TRect<float>&, const Se_TRect<float>&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::RectTex2D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::RectWithLineBorder2D(const SlSimdMath::SlVector4&, float, float, const SlColourRGBA&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::GetTextExtents(const char*, Se_TPoint<float>&, float, float) const
{
}

void SeDebugRenderManager::GetCharExtents(Se_TPoint<float>&, float, float) const
{
}

void SeDebugRenderManager::Text3D(const SlSimdMath::SlVector4&, const char*, const SlColourRGBA&, unsigned int) const
{
}

void SeDebugRenderManager::Line3D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::Line3D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::LineList3D(const SlSimdMath::SlVector4*, unsigned int, const SlColourRGBA*) const
{
}

void SeDebugRenderManager::LineList3D(const SlSimdMath::SlVector4*, unsigned int, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::LineStrip3D(const SlSimdMath::SlVector4*, unsigned int, const SlColourRGBA&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::LineStrip3D(const SlSimdMath::SlVector4*, unsigned int, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::TriLine3D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::QuadLine3D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::BoxLine3D(const SlSimdMath::SlMatrix4&, const SlAABB_MinMax&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::BoxLine3D(const SlSimdMath::SlMatrix4&, const SlAABB_CE&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::BoxLine3D(const SlSimdMath::SlMatrix4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::BoxLine3D(const SlAABB_MinMax&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::BoxLine3D(const SlAABB_CE&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::BoxLine3D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::BoxLine3DGhost(const SlSimdMath::SlMatrix4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::BoxLine3DGhost(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::Marker3D(const SlSimdMath::SlVector4&, float, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::MatrixAxisMarker3D(const SlSimdMath::SlMatrix4&, float, const SlColourRGBA&) const
{
}

void SeDebugRenderManager::MatrixAxisMarker3D(const SlSimdMath::SlMatrix4&, float) const
{
}
