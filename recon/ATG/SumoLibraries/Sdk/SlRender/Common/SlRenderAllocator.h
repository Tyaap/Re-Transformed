#pragma once
// Hand-written: the render allocator's table of function pointers, set by
// SlRenderer::Init from its init parameters. Guessed: the names. Not verified against the running game.

class SlRenderAllocator
{
public:
	void* (*Alloc)(unsigned int size, unsigned int alignment);
	void* (*Alloc2)(unsigned int size, unsigned int alignment);
	void (*Free)(void* memory);

	// an object destructed and its memory given back through Free; nothing for none. Inline: 111 PC
	// releases outside the /GL libraries carry the body (destructor call, then Free); only the SlRender,
	// SlModel and Water objects call the out-of-line copies (SlVertexDeclaration and SlConstantBuffer),
	// instantiated in SlVertexDeclaration.cpp. Guessed: the name.
	template <class T>
	void Delete(T* object)
	{
		if (object != 0)
		{
			object->~T();
			Free(const_cast<void*>(static_cast<const void*>(object)));
		}
	}
};

extern SlRenderAllocator g_SlRenderAllocator;                               // 0x00BC1B58
