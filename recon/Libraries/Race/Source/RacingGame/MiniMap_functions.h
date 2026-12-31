#pragma once

namespace SlSimdMath { class SlMatrix4; }
namespace SlSimdMath { class SlVector4; }

namespace MiniMap
{
void Min(const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, SlSimdMath::SlVector4& result);  // 0x007305D0
void Max(const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, SlSimdMath::SlVector4& result);  // 0x007305F0
void PerspectiveMatrix(SlSimdMath::SlMatrix4& matrix, float fieldOfView, float aspect, float nearPlane, float farPlane);  // 0x00861480
void OrthographicMatrix(SlSimdMath::SlMatrix4& matrix, float left, float right, float bottom, float top, float nearPlane, float farPlane);  // 0x008615F0
}
