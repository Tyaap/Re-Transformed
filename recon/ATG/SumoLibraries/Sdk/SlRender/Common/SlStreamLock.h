#pragma once
// Hand-written: what the vertex and index streams' Lock (SlVertexStream_Platform::Lock, SlIndexStream_Platform::Lock)
// fill in for their callers, and what an index stream is created from (SlIndexStream::Create,
// SlIndexStream_Platform::Create) and a vertex stream (SlVertexStream::Create, SlVertexStream_Platform::Create).
// A caller sets the element size (the stream's stride or index size) before it locks; Lock clears the data
// pointer and sets it once the Direct3D buffer is locked (null when it could not be, when the render context
// writes without locking or when there is no buffer).
// Guessed: the names. Not verified against the running game.

struct SlVertexStreamLockResult
{
	unsigned int stride;            // +0x0
	void* data;                     // +0x4
};

struct SlIndexStreamLockResult
{
	unsigned int indexSize;         // +0x0
	void* data;                     // +0x4  null if the buffer could not be locked
};

// What SlIndexStream::Create and its platform part read from the "void *" creation argument. Both have an inline default
// constructor: dynamic = 1 is stored before a later dynamic = 0 (SeDecalManager::RenderTaskOnCreateObjects,
// SeWindowLetterboxWindowTask::CreatePrimitive_Task: lockFlags, stride 0, dynamic 1, noOverwrite stored, then the count,
// the stride and dynamic 0); the index one's 16-bit size is a guessed default (the store comes with the constructor's,
// before the count).
struct SlIndexStreamCreationParams
{
	SlIndexStreamCreationParams() : lockFlags(0), indexCount(0), indexSize(2), dynamic(1), noOverwrite(0) {}

	unsigned int lockFlags;         // +0x0   or'ed into the flags every Lock uses
	unsigned int indexCount;        // +0x4   copied to SlIndexStream +0xC by SlIndexStream::Create
	unsigned int indexSize;         // +0x8   copied to SlIndexStream +0x10 by SlIndexStream::Create
	unsigned int dynamic;           // +0xC   non-zero: dynamic buffer in the default pool
	unsigned int noOverwrite;       // +0x10  dynamic only: lock with NOOVERWRITE instead of DISCARD
};

// What SlVertexStream::Create and its platform part read from the "void *" creation argument (as
// the index stream's).
struct SlVertexStreamCreationParams
{
	SlVertexStreamCreationParams() : lockFlags(0), vertexCount(0), stride(0), dynamic(1), noOverwrite(0) {}

	unsigned int lockFlags;         // +0x0   or'ed into the flags every Lock uses
	unsigned int vertexCount;       // +0x4   copied to SlVertexStream +0xC by SlVertexStream::Create
	unsigned int stride;            // +0x8   copied to SlVertexStream +0x10 by SlVertexStream::Create
	unsigned int dynamic;           // +0xC   non-zero: dynamic buffer in the default pool
	unsigned int noOverwrite;       // +0x10  dynamic only: lock with NOOVERWRITE instead of DISCARD
};

// tries at a stream lock
const unsigned int kMaxLockTries = 3;
