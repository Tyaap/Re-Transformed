#pragma once
// Hand-written. The primitive type of a SlPrimitive / SlRuntimePrim request. g_PrimitiveTypeToEntry
// turns it into the Direct3D type: 0-5 are D3DPT_POINTLIST..D3DPT_TRIANGLEFAN; 6 and 7 have no
// Direct3D 9 type (both become D3DPT_POINTLIST). s_primitiveTypeCannotExtend marks the strips
// and fans (2, 4, 5) and 7, so 6 is a list and 7 a strip: quads and a quad strip (the original's GX2 modes).
// Known: the values and the Direct3D types of 0-5. Assumed: the names, and quads for 6 and 7.
enum SlPrimitiveType
{
	SlPrimitiveType_PointList = 0,
	SlPrimitiveType_LineList = 1,
	SlPrimitiveType_LineStrip = 2,
	SlPrimitiveType_TriangleList = 3,
	SlPrimitiveType_TriangleStrip = 4,
	SlPrimitiveType_TriangleFan = 5,
	SlPrimitiveType_QuadList = 6,
	SlPrimitiveType_QuadStrip = 7,
	SlPrimitiveType_ForceInt = 0x7FFFFFFF,
};
