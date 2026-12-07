#pragma once

class SlBody;
namespace SlSimdMath { class SlMatrix4; }

void SlBody_UpdateWorldInertia(SlBody* body);                                                // 0x0042F1F0
void ExtractEulerAngles(const SlSimdMath::SlMatrix4& matrix, float& x, float& y, float& z);  // 0x0042FE60
