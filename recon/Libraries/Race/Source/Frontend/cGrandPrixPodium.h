#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "cFrontEndScene.h"

class SeDefinitionNode;
class SeInstanceNode;
class SeProject;

class cGrandPrixPodium : public cFrontEndScene
{
public:
	virtual ~cGrandPrixPodium(); // 0x007572E0
	virtual void PreUpdate() override; // 0x00758110
	virtual void Update() override; // 0x00756E30
	virtual void PostUpdate() override; // 0x00756EB0
	virtual void ClearData() override; // 0x007570D0
	virtual void Finish() override; // 0x00756F50

	#include "GrandPrixPodiumCharacter.inl"
	void PlayAnimation(SeProject* project, SeInstanceNode* node, const char* character, const char* animation);  // 0x00757390
	void AttachCar(int, int, void*, Character* record, const char* driverFile, const char* carName, const char* character, const char* locator,
		const char* driverLocator, int noDriver);  // 0x007576B0
	void AttachCharacter(int, int, void*, Character* record, const char* file, const char* entity, const char* character, const char* locator,
		const char* animation);  // 0x00757B50
	void LoadCharacter(Character& character, const char* racer);  // 0x00756FE0
	SePtr<SeDefinitionNode> FindDefBySubString(SeProject* project, const char* text);  // 0x008C7C10 folded into cCharacterLoader::FindDefBySubString on PC
	SePtr<SeDefinitionNode> FindDefByTag(SeProject* project, const char* tag);  // 0x008C7D00 folded into cCharacterLoader::FindDefByTag on PC

	cGrandPrixPodium();  // 0x00757260
	void Setup3dScene();  // 0x00757E40

	float m_timer; // +0x1C
	Character m_characters[12]; // +0x20
};
