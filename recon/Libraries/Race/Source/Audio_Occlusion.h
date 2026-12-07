#pragma once
// The classes of  and the data it defines for other files.
#include "Libraries/Race/Source/AudioOcclusionTypes.h"

extern float g_AudioOcclusion_ObstructionScale;                             // 0x00B978BC (Audio_Occlusion.cpp)

class AudioOcclusionManager
{
public:
    void Reset();  // 0x0080E9D0
    void RemoveSound(SeInstanceTransformNode*, void*, int);  // 0x0080EA80
    AudioOcclusionManager();  // 0x0080EDE0
    ~AudioOcclusionManager();  // 0x0080EE50
    void AddSound(SeInstanceTransformNode*, void*, int);  // 0x0080EF00
    void Update(float);  // 0x0080F180

    Se_TSortedDataArray<OcclusionSound> m_sounds; // +0x0
};
