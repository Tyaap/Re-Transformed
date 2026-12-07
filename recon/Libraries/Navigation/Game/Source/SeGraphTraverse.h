#pragma once
// Hand-written. The scene graph's free depth-first traversal (defined in NavPath.cpp):
// every node below and after the one given is visited with the data; whether any visit said yes
// (an unsigned int: the PC tests all of EAX).
class SeGraphNode;

// a traversal visit: the node (an SeGraphNode) and the caller's data; non-zero = found
typedef int (*SeGraphVisitFn)(void* node, void* data);

unsigned int TraverseDepthFirst(SeGraphNode* node, SeGraphVisitFn visit, void* data);   // 0x0044C050
