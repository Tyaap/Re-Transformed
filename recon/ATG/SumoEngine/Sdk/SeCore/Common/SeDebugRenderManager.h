#pragma once
#include "SeCore/Common/SeManagerBase.h"
#include "SlCore/Common/SlColour.h"
#include "SeCore/Common/Se_TRect.h"
#include "SeCore/Common/Se_TPoint.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;
class SlAABB_CE;
class SlTexture;
struct SlAABB_MinMax;
namespace SlSimdMath { class SlMatrix4; }
namespace SlSimdMath { class SlVector4; }

class SeDebugRenderManager : public SeManagerBase
{
public:
    virtual ~SeDebugRenderManager(); // 0x0050BAD0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0050BB10
    virtual SE_RTTI *GetSE_RTTI() const; // 0x0050BA70
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0050BA70
    virtual SeManagerBase *GetManager() const; // 0x0050BA80
    virtual int GetManagerListVisible(); // 0x0050BAA0
    virtual unsigned int GetMetaFileSerialise() const; // 0x0050BAB0
    virtual void SetMetaFileSerialise(unsigned int); // 0x0050BAC0
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual void Line2D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const; // 0x004EFBF0
    virtual void Line2D(float, float, float, float, const SlColourRGBA&) const; // 0x0050BA20
    virtual void Line2D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&, const SlColourRGBA&) const; // 0x00431BA0
    virtual void Line2D(float, float, float, float, const SlColourRGBA&, const SlColourRGBA&) const {} // 0x0050BA30
    virtual void LineList2D(const SlSimdMath::SlVector4*, unsigned int, const SlColourRGBA*) const; // 0x004EFBF0
    virtual void LineStrip2D(const SlSimdMath::SlVector4*, unsigned int, const SlColourRGBA*) const; // 0x004EFBF0
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual void RectLine2D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const; // 0x004EFBF0
    virtual void RectLine2D(const Se_TRect<float>&, const SlColourRGBA&) const {} // 0x0079C370
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual void Rect2D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const {} // 0x004EFBF0
    virtual void Rect2D(float, float, float, float, const SlColourRGBA&) const; // 0x0050BA20
    virtual void Rect2D(const Se_TRect<float>&, const SlColourRGBA&) const {} // 0x0079C370
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual void Bar2D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&, const SlColourRGBA&) const; // 0x00431BA0
    virtual void Bar2D(const Se_TRect<float>&, const SlColourRGBA&, const SlColourRGBA&) const; // 0x004EFBF0
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual void RectTex2D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const; // 0x0050BA20
    virtual void RectTex2D(const Se_TRect<float>&, const Se_TRect<float>&, const SlColourRGBA&) const; // 0x004EFBF0
    virtual void RectWithLineBorder2D(const SlSimdMath::SlVector4&, float, float, const SlColourRGBA&, const SlColourRGBA&) const; // 0x0050BA20
    virtual void GetTextExtents(const char*, Se_TPoint<float>&, float, float) const; // 0x00431BA0
    virtual void GetCharExtents(Se_TPoint<float>&, float, float) const; // 0x004EFBF0
    virtual void Text2D(const SlSimdMath::SlVector4&, const char*, const SlColourRGBA&, unsigned int, float, float) const {} // 0x0050BA30
    virtual void Text3D(const SlSimdMath::SlVector4&, const char*, const SlColourRGBA&, unsigned int) const; // 0x00431BA0
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual void Line3D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const; // 0x004EFBF0
    virtual void Line3D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&, const SlColourRGBA&) const; // 0x00431BA0
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual void LineList3D(const SlSimdMath::SlVector4*, unsigned int, const SlColourRGBA&) const; // 0x004EFBF0
    virtual void LineList3D(const SlSimdMath::SlVector4*, unsigned int, const SlColourRGBA*) const; // 0x004EFBF0
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual void LineStrip3D(const SlSimdMath::SlVector4*, unsigned int, const SlColourRGBA&) const; // 0x004EFBF0
    virtual void LineStrip3D(const SlSimdMath::SlVector4*, unsigned int, const SlColourRGBA&, const SlColourRGBA&) const; // 0x00431BA0
    virtual void TriLine3D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const; // 0x00431BA0
    virtual void QuadLine3D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const; // 0x0050BA20
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual void BoxLine3D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const; // 0x004EFBF0
    virtual void BoxLine3D(const SlAABB_CE&, const SlColourRGBA&) const; // 0x0079C370
    virtual void BoxLine3D(const SlAABB_MinMax&, const SlColourRGBA&) const; // 0x0079C370
    virtual void BoxLine3D(const SlSimdMath::SlMatrix4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const; // 0x00431BA0
    virtual void BoxLine3D(const SlSimdMath::SlMatrix4&, const SlAABB_CE&, const SlColourRGBA&) const; // 0x004EFBF0
    virtual void BoxLine3D(const SlSimdMath::SlMatrix4&, const SlAABB_MinMax&, const SlColourRGBA&) const; // 0x004EFBF0
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual void BoxLine3DGhost(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const; // 0x004EFBF0
    virtual void BoxLine3DGhost(const SlSimdMath::SlMatrix4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const; // 0x00431BA0
    virtual void Marker3D(const SlSimdMath::SlVector4&, float, const SlColourRGBA&) const; // 0x004EFBF0
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual void MatrixAxisMarker3D(const SlSimdMath::SlMatrix4&, float) const; // 0x0079C370
    virtual void MatrixAxisMarker3D(const SlSimdMath::SlMatrix4&, float, const SlColourRGBA&) const; // 0x004EFBF0
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual void Circle3D(const SlSimdMath::SlMatrix4&, float, unsigned int, const SlColourRGBA&, unsigned int, bool) const; // 0x0050BA30
    virtual void Circle3D(const SlSimdMath::SlVector4&, float, unsigned int, const SlColourRGBA&, unsigned int, bool) const; // 0x0050BA30
    virtual void CircleMarker3D(const SlSimdMath::SlVector4&, float, float, unsigned int, const SlColourRGBA&, unsigned int, bool) const; // 0x0050BA40
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual void SphereLine3D(const SlSimdMath::SlVector4&, float, const SlColourRGBA&, unsigned int) const; // 0x00431BA0
    virtual void SphereLine3D(const SlSimdMath::SlMatrix4&, float, const SlColourRGBA&, unsigned int) const; // 0x00431BA0
    virtual void Globe3D(const SlSimdMath::SlVector4&, const SlColourRGBA&, float, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int) const; // 0x0050BA50
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual void CylinderLine3D(const SlSimdMath::SlVector4&, float, float, unsigned int, const SlColourRGBA&, unsigned int) const; // 0x0050BA30
    virtual void CylinderLine3D(const SlSimdMath::SlMatrix4&, float, float, unsigned int, const SlColourRGBA&, unsigned int) const; // 0x0050BA30
    virtual void Tri3D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const; // 0x00431BA0
    virtual void TriList3D(const SlSimdMath::SlVector4*, unsigned int, const SlColourRGBA*) const; // 0x004EFBF0
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual void TriStrip3D(const SlSimdMath::SlVector4*, unsigned int, const SlColourRGBA&) const; // 0x004EFBF0
    virtual void TriStrip3D(const SlSimdMath::SlVector4*, unsigned int, const SlColourRGBA*) const; // 0x004EFBF0
    virtual void Quad3D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const; // 0x0050BA20
    virtual void QuadTex3D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&, SlTexture*) const; // 0x0050BA30
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual void Box3D(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const; // 0x004EFBF0
    virtual void Box3D(const SlSimdMath::SlMatrix4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlColourRGBA&) const; // 0x00431BA0
    virtual void Cone3D(const SlSimdMath::SlVector4&, float, float, unsigned int, const SlColourRGBA&, unsigned int) const; // 0x0050BA30
    virtual void LineCone3D(const SlSimdMath::SlVector4&, float, float, unsigned int, const SlColourRGBA&, unsigned int, unsigned int, unsigned int) const; // 0x0050BA50
    virtual void TranslateMarker3D(const SlSimdMath::SlMatrix4&, float, unsigned int, unsigned int, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4*) const; // 0x0050BA30
    virtual void RotateMarker3D(const SlSimdMath::SlMatrix4&, float, unsigned int, unsigned int, float, const SlSimdMath::SlVector4&, const SlSimdMath::SlMatrix4&) const; // 0x0050BA40
    virtual void ScaleMarker3D(const SlSimdMath::SlMatrix4&, float, unsigned int, unsigned int, float) const; // 0x0050BA20
    virtual void AxisMarker3D(const SlSimdMath::SlMatrix4&, float, unsigned int, const SlColourRGBA&, const SlSimdMath::SlVector4&) const; // 0x0050BA20
    virtual void LightMarker(const SlSimdMath::SlMatrix4&, const SlColourRGBA&, float, unsigned int) const; // 0x00431BA0
    virtual void LineCone3DMarker(const SlSimdMath::SlMatrix4&, const SlSimdMath::SlVector4&, float, float, unsigned int, const SlColourRGBA&, unsigned int, unsigned int, unsigned int) const; // 0x0050BA60
    virtual int PushMaterial(unsigned int) const; // 0x00586D10
    virtual void PopMaterial() const; // 0x0075B850

    static SeDebugRenderManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A364
    static SE_RTTI m_SE_RTTI;  // 0x00EA32F0

    SeDebugRenderManager();  // 0x0050BA00
};

void SeDebugText(float x, float y, unsigned int colour, const char* format, ...);  // 0x0075B850 (folded to an empty function)
