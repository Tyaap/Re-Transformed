#pragma once
// Not in the original game: what shiny surfaces show by rays (SlRayTracedLighting). Their materials' programs add a picture from a
// cube map, which is the same wherever they are, times how much the surface shines there. The same programs write down what is
// needed to put what a ray meets in its place, to a fourth target:
//   x  the way the ray goes, in the world, folded onto a square, 12 bits each way
//   y  how much it shines of each colour, over the most of the three, 8 bits each
//   z  the cube map's colour, 8 bits each
//   w  the most of the three, in whole 512ths, plus 1 / (1 + the distance from the eye): what is drawn over it later doesn't write here

#include <d3d9.h>
#include <vector>

// The program changed so, in changed; false when it has no cube map, or isn't made in the usual way: it keeps its cube map then.
bool SlRayTracedShine_Change(const DWORD* code, std::vector<DWORD>& changed);
