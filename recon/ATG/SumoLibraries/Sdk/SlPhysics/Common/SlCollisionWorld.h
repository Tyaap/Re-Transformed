#pragma once

class SlCollisionRegistration
{
public:
    static unsigned int UnRegisterCollision(void* data, unsigned int size, void* user, unsigned int flags, void* context);
    static void Init();  // 0x00431C30
    static unsigned int RegisterCollision(void*, unsigned int, void*, unsigned int, void*);  // 0x00431C80
};
