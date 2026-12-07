#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "cFrontEndScene.h"

class SeDefinitionNode;
class SeInstanceNode;
class SeProject;

class cGrandPrixPodium : public ::cFrontEndScene
{
public:
    virtual ~cGrandPrixPodium(); // 0x007572E0
    virtual void PreUpdate() override; // 0x00758110
    virtual void Update() override; // 0x00756E30
    virtual void PostUpdate() override; // 0x00756EB0
    virtual void ClearData() override; // 0x007570D0
    virtual void Finish() override; // 0x00756F50

    #include "GrandPrixPodiumCharacter.inl"
    void PlayAnimation(SeProject *, SeInstanceNode *, const char *, const char *);
    void AttachCar(int, int, void *, Character *, const char *, const char *, const char *, const char *, const char *, int);
    void AttachCharacter(int, int, void *, Character *, const char *, const char *, const char *, const char *, const char *);
    void LoadCharacter(Character &, const char *);
    SePtr<SeDefinitionNode > FindDefBySubString(SeProject *, const char *);  // 0x008C7C10 folded into cCharacterLoader::FindDefBySubString on PC
    SePtr<SeDefinitionNode > FindDefByTag(SeProject *, const char *);  // 0x008C7D00 folded into cCharacterLoader::FindDefByTag on PC

    // LoadCharacter(cGrandPrixPodium::Character&, const char*);  // 0x00756FE0
    cGrandPrixPodium();  // 0x00757260
    // PlayAnimation(SeProject*, SeInstanceNode*, const char*, const char*);  // 0x00757390
    // AttachCar(int, int, void*, cGrandPrixPodium::Character*, const char*, const char*, const char*, const char*, const char*, int);  // 0x007576B0
    // AttachCharacter(int, int, void*, cGrandPrixPodium::Character*, const char*, const char*, const char*, const char*, const char*);  // 0x00757B50
    void Setup3dScene();  // 0x00757E40

    float m_timer; // +0x1C
    Character m_characters[12]; // +0x20
};
