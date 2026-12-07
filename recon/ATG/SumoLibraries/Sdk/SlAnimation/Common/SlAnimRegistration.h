#pragma once

class SlAnimRegistration
{
public:
    static unsigned int RegisterAnim(void* data, unsigned int size, void* user, unsigned int flags, void* context);
    static unsigned int UnRegisterAnim(void* data, unsigned int size, void* user, unsigned int flags, void* context);
    static void Init();  // 0x0057BD80
};
