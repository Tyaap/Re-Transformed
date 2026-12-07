#pragma once

class SlSkeletonRegistration
{
public:
    static void Init();
    static unsigned int RegisterSkeleton(void* data, unsigned int size, void* user, unsigned int flags, void* context);
    static unsigned int UnRegisterSkeleton(void* data, unsigned int size, void* user, unsigned int flags, void* context);
};
