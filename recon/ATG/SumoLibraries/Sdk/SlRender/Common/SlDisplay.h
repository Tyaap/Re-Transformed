#pragma once

class SlRenderContext;

class SlDisplay
{
public:
    static unsigned int ms_uDisplayFrameID;  // 0x00BC0D54
    static int ms_DisplayDeviceClone;  // 0x00BC0E14
    static int ms_DisplayDeviceMap[2];  // 0x00BC1318
    static void Shutdown(SlRenderContext&, void*);  // 0x00447ED0
    static void BeginScene(SlRenderContext&, void*);  // 0x00447EE0 [callgraph2]
    static void EndScene(SlRenderContext&, void*);  // 0x00447F20 [callgraph2]
    static void Present(SlRenderContext&, void*);  // 0x00447F60 [file-fp]
    static void SetDisplayMap(int, int);  // 0x00448020
    static void SetCloneDisplay(int);  // 0x00448030
    static void SetCloneDisplayOff();  // 0x00448040
    static int IsDisplayCloned();  // 0x00448050
};
