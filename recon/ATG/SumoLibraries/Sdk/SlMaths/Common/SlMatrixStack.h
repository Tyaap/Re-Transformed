#pragma once

namespace SlSimdMath { class SlMatrix4; }
namespace SlSimdMath { class SlVector4; }

namespace SlSimdMath {
class SlMatrixStack
{
public:
    static void InitMatrixStack(SlSimdMath::SlMatrix4*, unsigned int);  // 0x0041CC60
    static void PushMatrix();  // 0x0041CCB0
    static void PushUnitMatrix();  // 0x0041CCF0
    static void PushLoadMatrix(const SlSimdMath::SlMatrix4&);  // 0x0041CD40
    static void PopMatrix();  // 0x0041CD80 [callgraph3]
    static void UnitMatrix();  // 0x0041CDA0
    static void GetMatrix(SlSimdMath::SlMatrix4*);  // 0x0041CDE0 [callgraph2]
    static void GetMatrix33on44(SlSimdMath::SlMatrix4*);  // 0x0041CE10
    static void MultiMatrix(const SlSimdMath::SlMatrix4&);  // 0x0041CE70
    static void Translate(float, float, float);  // 0x0041CFA0
    static void TranslateV(const SlSimdMath::SlVector4&);  // 0x0041CFF0
    static void Scale(float, float, float);  // 0x0041D050
    static void ScaleV(const SlSimdMath::SlVector4&);  // 0x0041D0F0
    static void RotateX(float);  // 0x0041D180
    static void RotateY(float);  // 0x0041D240
    static void RotateZ(float);  // 0x0041D300
    static void LookAtRH(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x0041D3C0
    static void LookAtLH(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x0041D6A0
    static void LookAt(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x0041D980
    static void OrthoRH(float, float, float, float, float, float);  // 0x0041DB30
    static void OrthoLH(float, float, float, float, float, float);  // 0x0041DC50
    static void FrustumRH(float, float, float, float, float, float);  // 0x0041DD70
    static void FrustumLH(float, float, float, float, float, float);  // 0x0041DE90
    static void PerspectiveMatrixRH(float, float, float, float);  // 0x0041DFB0
    static void PerspectiveMatrixLH(float, float, float, float);  // 0x0041E030
    static void PerspectiveRH(float, float, float, float, float, float);  // 0x0041E0B0
    // LookAtRH(SlSimdMath::SlMatrix4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&) static;  // 0x00861860
};
}
