#pragma once
// Hand-written. What the render thread needs to set an entity's scene object up (0x60 bytes with
// the matrix alignment): the world matrix, the model, the animator and the node's entity flags,
// sort layer and draw mask. Sent by SeInstanceEntityNode and SeInstanceSkyNode.
//
// Not verified against the running game. The name is descriptive.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"

class SlModel;
class SeGraphNode;

struct __declspec(align(16)) SeEntitySceneSetup
{
	SlSimdMath::SlMatrix4 m_world;    // +0x00
	SlModel* m_pModel;                // +0x40
	SeGraphNode* m_pAnimator;         // +0x44
	unsigned int m_entityFlags;         // +0x48
	int m_sortLayer;                    // +0x4C
	unsigned int m_drawMask;            // +0x50
};
