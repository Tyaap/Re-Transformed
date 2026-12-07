#pragma once
#include "SeCore/Common/SePtr.h"
#include "GameEffect.h"

class SeGraphNode;
class SeInstanceAnimationStreamNode;
class SeInstanceTransformNode;
class SeNodeBase;
namespace SlSimdMath { class SlVector4; }

class GameEffectAnimation : public GameEffect
{
public:
    // m_options: Update ends the effect when its animations run out (kOption_EndWithAnimations) or when
    // m_timeLeft runs out (kOption_Timed). kOption_KeepAlive is read nowhere; the owners set it in place of
    // kOption_EndWithAnimations so the effect stays until they stop it. Guessed: the names.
    enum
    {
        kOption_EndWithAnimations = 0x1,
        kOption_KeepAlive = 0x2,
        kOption_Timed = 0x4
    };

    virtual ~GameEffectAnimation(); // 0x007D8E50
    virtual int Update(float) override; // 0x007D88E0
    virtual void Destroy() override; // 0x007D8480
    virtual void Start(float) override; // 0x007D8630
    virtual void Stop() override; // 0x007D8680
    virtual void Kill(); // 0x007D8270

    void SetLocalTransform(const SlSimdMath::SlVector4 &, const SlSimdMath::SlVector4 &);
    void PlayAnimationInternal(unsigned int);  // no PC copy (in line in PlayAnimation and PlayNextAnimation)

    void StopAllAnimation();  // 0x007D8280
    SeInstanceAnimationStreamNode * FindAnimationStream(unsigned int);  // 0x007D82C0
    void StopAnimation();  // 0x007D8320
    void PlayAnimation(unsigned int, bool);  // 0x007D8340
    int PlayNextAnimation();  // 0x007D83D0
    GameEffectAnimation();  // 0x007D86C0
    // ~GameEffectAnimation();  // 0x007D8840
    // SetLocalTransform(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x007D89A0
    void SetLocalTransform(const SlSimdMath::SlVector4&);  // 0x007D8B20
    void AddAnimation(unsigned int, int);  // 0x007D8B90 [callgraph2]
    SePtr<SeNodeBase> GetAnimInstanceForStreamID(int);  // 0x007D8D40
    void SetParent(SeGraphNode*);  // 0x007D8D90
    void Instance(unsigned int, SeGraphNode*);  // 0x007D8E90 [callgraph2]

    char m_unknown54[0xC];
    SePtr<SeInstanceTransformNode > m_pRoot; // +0x60
    SePtr<SeGraphNode > m_pAnimator; // +0x68
    SePtr<SeInstanceAnimationStreamNode > m_streams[32]; // +0x70
    unsigned int m_options; // +0x170
    int m_current; // +0x174
    unsigned int m_streamCount; // +0x178
    int m_queue[32]; // +0x17C
    int m_queueCount; // +0x1FC
    float m_timeLeft; // +0x200
    char m_unknown204[0xC]; // up to the class size 0x210
};
