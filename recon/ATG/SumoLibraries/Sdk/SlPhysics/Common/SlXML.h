#pragma once

class SlCoreDataCurve;
class SlXMLAttribute;
namespace SlSimdMath { class SlVector4; }

namespace SlXML
{
    void AccessF32(SlXMLAttribute*, const char*, float*, unsigned int, float, float, float);  // 0x0042A860 [callgraph3]
    void AccessU32(SlXMLAttribute*, const char*, unsigned int*, unsigned int, int, int);  // 0x0042A970 [callgraph3]
    void AccessS32(SlXMLAttribute*, const char*, int*, unsigned int, int, int);  // 0x0042AA70 [callgraph2]
    void AccessGap(SlXMLAttribute*, const char*, unsigned int);  // 0x0042AB70 [callgraph3]
    void AccessBool(SlXMLAttribute*, const char*, unsigned int*, unsigned int);  // 0x0042AC30 [callgraph3]
    void AccessCurve(SlXMLAttribute*, const char*, SlCoreDataCurve*, unsigned int, float, float, float);  // 0x0042AD20 [callgraph3]
    void AccessVector(SlXMLAttribute*, const char*, SlSimdMath::SlVector4*, unsigned int, float, float, float);  // 0x0042AE30 [callgraph3]
    SlXMLAttribute * AccessAttribute(SlXMLAttribute*, const char*, unsigned int, unsigned int);  // 0x0042AF40 [callgraph3]
    void MarkInactive(SlXMLAttribute*);  // 0x0042B070
    void MarkOverriddenNodes(const SlXMLAttribute*, const SlXMLAttribute*, SlXMLAttribute*);  // 0x0042B0A0
    void LinkTree(const SlXMLAttribute*, SlXMLAttribute*);  // 0x0042B140
}

bool Deserialise(SlXMLAttribute* parent, const char* name, unsigned int* data, float minimum, float maximum, float step);  // 0x0042B2D0
