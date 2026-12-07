#pragma once

namespace SlSimdMath { class SlMatrix4; }
namespace SlSimdMath { class SlVector4; }

// Free functions of this namespace named from the matched symbols (return types are placeholders).
namespace MiniMap {
void Min(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, SlSimdMath::SlVector4&);  // 0x007305D0
void Max(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, SlSimdMath::SlVector4&);  // 0x007305F0
void PerspectiveMatrix(SlSimdMath::SlMatrix4&, float, float, float, float);  // 0x00861480
void OrthographicMatrix(SlSimdMath::SlMatrix4&, float, float, float, float, float, float);  // 0x008615F0
}
