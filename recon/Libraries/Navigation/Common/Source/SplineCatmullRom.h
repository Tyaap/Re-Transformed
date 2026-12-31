#pragma once

#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"

void SplineCatmullRom(SlSimdMath::SlVector4* out, const SlSimdMath::SlVector4& p0, const SlSimdMath::SlVector4& p1, const SlSimdMath::SlVector4& p2,
	const SlSimdMath::SlVector4& p3, float t);
