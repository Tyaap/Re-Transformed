#pragma once
// SeGraphNode::ModifyRenderMask changes the render masks of a node's scene object (and, recursively, of its
// descendants') on the render thread: it queues a 0x20-byte render command {no call, the task, the payload, the size}
// whose payload is the visitor itself {the node, the bits to set, the bits to clear}. The task visits the node or the
// node and its subtree (through SeGraphNode::Traverse). Guessed: the names of the types and of the scene object's mask
// fields. (no windows.h here: the header reaches every SeGraphNode.h user)
class SeGraphNode;
class SlRenderContext;

#include "SlCore/Common/SlMutex.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/Common/SlRenderCommand.h"

// the visitor and render command payload (12 bytes)
struct SeGraphNodeRenderMaskVisitor
{
	SeGraphNode* m_pRoot; // +0x00 the node ModifyRenderMask was called on
	unsigned int m_set; // +0x04
	unsigned int m_clear; // +0x08

	// the draw flags of the node's scene object get the set bits its window mask allows
	// and lose the cleared ones; a layer mask (+8) that is set follows them. Always goes on.
	int Visit(SeGraphNode* node);
};

struct __declspec(align(16)) SeGraphNodeRenderMaskCommand  // (a command's size is a multiple of 16)
{
	void* m_pCall; // +0x00 (none)
	void (*m_pFunction)(SlRenderContext&, SeGraphNodeRenderMaskVisitor*); // +0x04
	SeGraphNodeRenderMaskVisitor* m_pPayload; // +0x08
	unsigned int m_size; // +0x0C
	SeGraphNodeRenderMaskVisitor m_payload; // +0x10
	unsigned int m_pad; // +0x1C
};

// the render thread tasks: the node alone, the node and its subtree
void SeGraphNode_ModifyRenderMaskTask(SlRenderContext& context, SeGraphNodeRenderMaskVisitor* visitor);
void SeGraphNode_ModifyRenderMaskRecursiveTask(SlRenderContext& context, SeGraphNodeRenderMaskVisitor* visitor);
