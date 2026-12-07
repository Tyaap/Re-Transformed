#pragma once
// Hand-written. What SeSceneManager keeps a list of: objects told about each new instance of a definition
// (SeDefinitionNode's instancing calls the second virtual function with the instance). Owned by the list.
// Not verified against the running game. The names are guessed.
#include "SeCore/Common/SePtr.h"

class SeInstanceNode;

class SeSceneListener
{
public:
	virtual ~SeSceneListener() {}
	virtual void OnInstance(SePtr<SeInstanceNode > instance) = 0;
};
