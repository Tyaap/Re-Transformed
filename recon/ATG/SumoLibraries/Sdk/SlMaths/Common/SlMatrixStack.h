#pragma once

namespace SlSimdMath { class SlMatrix4; }
namespace SlSimdMath { class SlVector4; }

namespace SlSimdMath
{
class SlMatrixStack
{
public:
	static void InitMatrixStack(SlSimdMath::SlMatrix4* matrices, unsigned int count);  // 0x0041CC60
	static void PushMatrix();  // 0x0041CCB0
	static void PushUnitMatrix();  // 0x0041CCF0
	static void PushLoadMatrix(const SlSimdMath::SlMatrix4& matrix);  // 0x0041CD40
	static void PopMatrix();  // 0x0041CD80
	static void UnitMatrix();  // 0x0041CDA0
	static void GetMatrix(SlSimdMath::SlMatrix4* matrix);  // 0x0041CDE0
	static void GetMatrix33on44(SlSimdMath::SlMatrix4* matrix);  // 0x0041CE10
	static void MultiMatrix(const SlSimdMath::SlMatrix4& matrix);  // 0x0041CE70
	static void Translate(float x, float y, float z);  // 0x0041CFA0
	static void TranslateV(const SlSimdMath::SlVector4& offset);  // 0x0041CFF0
	static void Scale(float x, float y, float z);  // 0x0041D050
	static void ScaleV(const SlSimdMath::SlVector4& scale);  // 0x0041D0F0
	static void RotateX(float angle);  // 0x0041D180
	static void RotateY(float angle);  // 0x0041D240
	static void RotateZ(float angle);  // 0x0041D300
	static void LookAtRH(const SlSimdMath::SlVector4& eye, const SlSimdMath::SlVector4& target, const SlSimdMath::SlVector4& up);  // 0x0041D3C0
	static void LookAtLH(const SlSimdMath::SlVector4& eye, const SlSimdMath::SlVector4& target, const SlSimdMath::SlVector4& up);  // 0x0041D6A0
	static void LookAt(const SlSimdMath::SlVector4& eye, const SlSimdMath::SlVector4& target, const SlSimdMath::SlVector4& up);  // 0x0041D980
	static void OrthoRH(float left, float right, float bottom, float top, float zNear, float zFar);  // 0x0041DB30
	static void OrthoLH(float left, float right, float bottom, float top, float zNear, float zFar);  // 0x0041DC50
	static void FrustumRH(float left, float right, float bottom, float top, float zNear, float zFar);  // 0x0041DD70
	static void FrustumLH(float left, float right, float bottom, float top, float zNear, float zFar);  // 0x0041DE90
	static void PerspectiveMatrixRH(float fovY, float aspect, float zNear, float zFar);  // 0x0041DFB0
	static void PerspectiveMatrixLH(float fovY, float aspect, float zNear, float zFar);  // 0x0041E030
	static void PerspectiveRH(float fovY, float aspect, float zNear, float zFar, float offsetX, float offsetY);  // 0x0041E0B0
};
}
