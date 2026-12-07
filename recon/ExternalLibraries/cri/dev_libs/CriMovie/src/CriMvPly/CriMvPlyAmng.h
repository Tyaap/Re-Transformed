#pragma once
// Hand-written: the CRI Movie player's audio manager and its audio decoders (crimvply_amng.c), as the
// game's code allocates ("CriMvPly: CriMvPlyAmngObj" 0x20 bytes, "CriMvPly: CriMvPlyAdecObj" 0x60 bytes)
// and uses them. Guessed: the member names.
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriAdxDec/CriAdx.h"
#include "CriMvPlayer.h"

// a decoder of one audio track: the ADX decoder, the track's input joint and an output ring joint per channel
struct CriMvPlyAdecObj
{
	int m_inUse;                            // +0x00
	unsigned int m_id;                      // +0x04 'AFS@' (the demux output id)
	int m_track;                            // +0x08 the stream's audio track
	CriAdec* m_pDecoder;                    // +0x0C the ADX decoder
	unsigned int m_numChannels;             // +0x10
	unsigned int m_samplesPerBlock;         // +0x14 the track's audio buffer size
	CriSjObject* m_pInputSj;                // +0x18 the manager's input joint
	CriSjObject* m_pOutputSj[8];            // +0x1C a ring joint per channel
	unsigned int m_outputBufferSize[8];     // +0x3C each ring's size
	int m_paused;                           // +0x5C
};

// the audio manager: the main and sub audio decoders, the input joint the demux fills and the header callback
struct CriMvPlyAmngObj
{
	CriMvPlyAdecObj* m_pAdec[2];            // +0x00
	unsigned int m_numAdec;                 // +0x08
	unsigned int m_unknownC;              // +0x0C (cleared only)
	CriSjObject* m_pInputSj;                // +0x10
	unsigned int m_maxChunksAhead;          // +0x14 chunks one decoder may run ahead of the others (2)
	CriMvPlyAmngHeaderCallback m_headerCallback;  // +0x18
	CriMvPlayer* m_pCallbackPlayer;         // +0x1C
};
