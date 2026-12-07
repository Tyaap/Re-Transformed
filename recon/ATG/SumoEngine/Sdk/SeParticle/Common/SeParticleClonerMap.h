#pragma once
// Hand-written: the particle cloner's map from a particle system's hash to the reference node that shares
// its one instance. The map's node (0x1C bytes: key, value, colour) and its head in a 0x10-byte object
// are VC++ 2010's std::map.
#include "SeCore/Common/SePtr.h"
#include <map>

class SeDefinitionParticleReferenceNode;

typedef std::map<unsigned int, SePtr<SeDefinitionParticleReferenceNode> > SeParticleClonerMap;
