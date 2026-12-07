#pragma once

class SlRenderContext;

class SlMaterialRegistration
{
public:
    static void UnRegisterConstantBuffer(SlRenderContext &, void *);  // the shared empty function (0x0075B850)
    static void RegisterDefaultMaterials(SlRenderContext&);  // 0x004469A0
    static void UnRegisterDefaultMaterials(SlRenderContext&);  // 0x00446B50
    static void UnregisterUserDefaultMaterial(SlRenderContext&, unsigned char*, unsigned int, unsigned char*, unsigned int);  // 0x00446B90
    static unsigned int RegisterMaterial(void*, unsigned int, void*, unsigned int, void*);  // 0x00446BC0
    static void RegisterMaterial(SlRenderContext&, void*);  // 0x00446C20
    static unsigned int UnRegisterMaterial(void*, unsigned int, void*, unsigned int, void*);  // 0x00446C50
    static void UnRegisterMaterial(SlRenderContext&, void*);  // 0x00446CB0
    static unsigned int RegisterConstantBuffer(void*, unsigned int, void*, unsigned int, void*);  // 0x00446CE0
    static void RegisterConstantBuffer(SlRenderContext&, void*);  // 0x00446D40
    static unsigned int UnRegisterConstantBuffer(void*, unsigned int, void*, unsigned int, void*);  // 0x00446D80
    static unsigned int RegisterConstantBufferDesc(void*, unsigned int, void*, unsigned int, void*);  // 0x00446DB0
    static void RegisterConstantBufferDesc(SlRenderContext&, void*);  // 0x00446E00
    static unsigned int RegisterMaterialBinding(void*, unsigned int, void*, unsigned int, void*);  // 0x00446E30
    static void RegisterMaterialBinding(SlRenderContext&, void*);  // 0x00446E90
    static unsigned int UnRegisterMaterialBinding(void*, unsigned int, void*, unsigned int, void*);  // 0x00446EC0
    static void UnRegisterMaterialBinding(SlRenderContext&, void*);  // 0x00446F00
    static unsigned int RegisterShader(void*, unsigned int, void*, unsigned int, void*);  // 0x00446F10
    static void RegisterShader(SlRenderContext&, void*);  // 0x00446F60
    static unsigned int UnRegisterShader(void*, unsigned int, void*, unsigned int, void*);  // 0x00446F90
    static void UnRegisterShader(SlRenderContext&, void*);  // 0x00446FD0
    static unsigned char * RegisterUserDefaultMaterial(SlRenderContext&, unsigned char*, unsigned int, unsigned char*, unsigned int);  // 0x00448270
};
