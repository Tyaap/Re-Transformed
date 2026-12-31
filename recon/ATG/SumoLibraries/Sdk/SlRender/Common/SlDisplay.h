#pragma once

class SlRenderContext;

class SlDisplay
{
public:
	static unsigned int ms_uDisplayFrameID;  // 0x00BC0D54
	static int ms_DisplayDeviceClone;  // 0x00BC0E14
	static int ms_DisplayDeviceMap[2];  // 0x00BC1318
	static void Shutdown(SlRenderContext& context, void* data);  // 0x00447ED0
	static void BeginScene(SlRenderContext& context, void*);  // 0x00447EE0
	static void EndScene(SlRenderContext& context, void*);  // 0x00447F20
	static void Present(SlRenderContext& context, void* data);  // 0x00447F60
	static void SetDisplayMap(int display, int device);  // 0x00448020
	static void SetCloneDisplay(int device);  // 0x00448030
	static void SetCloneDisplayOff();  // 0x00448040
	static int IsDisplayCloned();  // 0x00448050
};
