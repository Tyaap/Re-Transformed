#pragma once

class SlRenderContext;

class SlMaterialRegistration
{
public:
	static void UnRegisterConstantBuffer(SlRenderContext&, void*);  // the shared empty function (0x0075B850)
	static void RegisterDefaultMaterials(SlRenderContext& context);  // 0x004469A0
	static void UnRegisterDefaultMaterials(SlRenderContext& context);  // 0x00446B50
	static void UnRegisterUserDefaultMaterial(SlRenderContext& context, unsigned char* name, unsigned int nameLength, unsigned char* data, unsigned int dataLength);  // 0x00446B90
	static unsigned int RegisterMaterial(void* data, unsigned int, void*, unsigned int, void* context);  // 0x00446BC0
	static void RegisterMaterial(SlRenderContext& context, void* data);  // 0x00446C20
	static unsigned int UnRegisterMaterial(void* data, unsigned int, void*, unsigned int, void* context);  // 0x00446C50
	static void UnRegisterMaterial(SlRenderContext&, void* data);  // 0x00446CB0
	static unsigned int RegisterConstantBuffer(void* data, unsigned int, void*, unsigned int, void* context);  // 0x00446CE0
	static void RegisterConstantBuffer(SlRenderContext&, void* data);  // 0x00446D40
	static unsigned int UnRegisterConstantBuffer(void* data, unsigned int, void*, unsigned int, void* context);  // 0x00446D80
	static unsigned int RegisterConstantBufferDesc(void* data, unsigned int, void*, unsigned int, void* context);  // 0x00446DB0
	static void RegisterConstantBufferDesc(SlRenderContext&, void* data);  // 0x00446E00
	static unsigned int RegisterMaterialBinding(void* data, unsigned int, void*, unsigned int, void* context);  // 0x00446E30
	static void RegisterMaterialBinding(SlRenderContext& context, void* data);  // 0x00446E90
	static unsigned int UnRegisterMaterialBinding(void* data, unsigned int, void*, unsigned int, void* context);  // 0x00446EC0
	static void UnRegisterMaterialBinding(SlRenderContext&, void* data);  // 0x00446F00
	static unsigned int RegisterShader(void* data, unsigned int, void*, unsigned int, void* context);  // 0x00446F10
	static void RegisterShader(SlRenderContext& context, void* data);  // 0x00446F60
	static unsigned int UnRegisterShader(void* data, unsigned int, void*, unsigned int, void* context);  // 0x00446F90
	static void UnRegisterShader(SlRenderContext&, void* data);  // 0x00446FD0
	static unsigned char* RegisterUserDefaultMaterial(SlRenderContext& context, unsigned char* first, unsigned int firstSize, unsigned char* second,
		unsigned int secondSize);  // 0x00448270
};
