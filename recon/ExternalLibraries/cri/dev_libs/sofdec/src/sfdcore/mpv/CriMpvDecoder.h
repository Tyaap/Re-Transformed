#pragma once
#include <stddef.h>

// Hand-written. CRI Sofdec MPEG video
// (MPV): the 0x1700-byte decoder handle (MPV_Create) used by mpv_lib, mpv_hdec, mpv_slice,
// mpv_small, mpv_m2v, mpv_err, mpv_support and crivmpv_lib. Field names are descriptive guesses
// from the code that uses them (Assumed:), m_unknown<OFF> where nothing tells; the offsets and
// sizes are checked below.
#include "ExternalLibraries/cri/dev_libs/adx/src/sj/CriSj.h"
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriSj/CriSjObjects.h"

struct MpvM2v;

struct CriMvPlayer;

class _criheap_struct;

struct MpvDecoder;
struct CriDelegateObj;
struct MpvMulti;
extern "C"
{
	typedef void (*MpvMacroblockFn)(MpvDecoder* dec);
	// a macroblock's blocks decoded: the last block's coefficient count
	typedef int (*MpvBlocksFn)(MpvDecoder* dec);
	typedef void (*MpvSkipMacroblocksFn)(MpvDecoder* dec, int count);
	typedef void (*MpvSliceFn)(MpvDecoder* dec, SJ sj);

	// the macroblock functions by picture type (index type + 5 per MPEG-2 stream; the output
	// functions also + 10 per field picture), one set per decoding condition 10 (zero: the plain
	// set, nonzero: the "Alt" set), interleaved as the library lays them out
	struct MpvMacroblockFuncs
	{
		MpvSkipMacroblocksFn m_skipAlt[10];                     // +0x000
		MpvMacroblockFn m_fn1580Alt[10];                        // +0x028
		MpvMacroblockFn m_output[20];                           // +0x050
		MpvMacroblockFn m_fn157C[10];                           // +0x0A0
		MpvMacroblockFn m_fn1578[10];                           // +0x0C8
		MpvMacroblockFn m_fn1578Alt[10];                        // +0x0F0
		MpvMacroblockFn m_fn157CAlt[10];                        // +0x118
		MpvSkipMacroblocksFn m_skip[10];                        // +0x140
		MpvMacroblockFn m_fn1580[10];                           // +0x168
		MpvMacroblockFn m_outputAlt[20];                        // +0x190
	};
	extern MpvMacroblockFuncs g_mpvlib_Funcs;                   // 0x00CDC238
	typedef void (*MpvProgressFn)(void* argument);
	typedef void (*MpvUserDataFn)(unsigned int context, int level);
	typedef void (*MpvErrorFn)(void* object, int code);
	typedef int (*CrivmpvSequenceFn)(CriMvPlayer* player, const CriSjChunk* chunk);
	typedef void (*CrivmpvEndFn)(void* object);
	typedef void (*MpvDecodeSliceFn)(MpvDecoder* context, SJ sj, int* result);
	typedef MpvDecoder* (*MpvMakeContextFn)(MpvDecoder* decoder, int worker);
	typedef void (*MpvReleaseContextFn)(MpvDecoder* context);
	typedef void (*MpvSendGapFn)(MpvDecoder* target, int from, int to);
	typedef void (*MpvM2vFn)(struct MpvM2v* m2v);
	typedef int (*MpvM2vBlocksFn)(struct MpvM2v* m2v);
	typedef void (*MpvM2vAddBlocksFn)(struct MpvM2v* m2v, int x, int y);
	typedef void (*MpvM2vFormPredictionFn)(struct MpvM2v* m2v, unsigned char** source, int sourceField, unsigned char** target, int targetField,
		int fieldLines, int halfChroma, int width, int height, int x, int y, int vectorX, int vectorY, int average);
}

// a step of the block decoder's coefficient lookup: a table (from before its first entry) and the
// bits to shift the code by
struct MpvVlcStep
{
	const short* m_table;
	unsigned int m_shift;
};

// the bit reader: `current` holds the next bits from its top, `next` the following word, `used` the bits of `next`'s predecessor consumed, `data` the word after `next` (big-endian words)
struct MpvBits
{
	unsigned int current;
	unsigned int next;
	int used;
	const unsigned char* data;
};

// the slice layer's state (cleared by mpvsl_ClearState), with the work pointers set after it
struct MpvSliceState
{
	unsigned char m_blockCounts[6];  // the coefficients of each block
	unsigned char m_unused6[0x22];
	unsigned int m_pattern;  // +0x28 the coded blocks, from the top bit
	char* m_work;  // the decoder's work (MPV +0x300, MPEG-2 +0xD80)
	short** m_blockPointers;  // the decoder's block pointers
	unsigned char m_unused34[0x14];
	void* m_buffer;  // MPV +0xC80, MPEG-2 +0x1380
	unsigned char m_unused4C[0x8];
};

// the six blocks' output of a macroblock
struct MpvOutputBlock
{
	unsigned char* m_pDestination;
	int m_stride;
};

struct MpvOutputSet
{
	int m_count;  // the motion compensation block count - 1
	MpvOutputBlock m_blocks[6];
};

// what the macroblock makers take: the saturation table, the coefficients and the predictions
struct MpvMcSources
{
	const unsigned char* m_clipTable;
	const short* m_coefficients;
	unsigned char* m_prediction0;
	unsigned char* m_prediction1;
};

// what a block's coefficients are read with (0x34 bytes)
struct MpvBlockState
{
	int m_run;  // the last code's run, level, sign and length (the table and escape codes)
	int m_level;
	int m_negative;
	int m_length;
	int m_startIndex;  // the scan index the block starts at (0)
	int m_lastIndex;  // the last coefficient's scan position (returned negated when it is not the start)
	unsigned char m_unused18[0x4];
	union
	{
		short* m_block;  // +0x1C the _General decoders' coefficients
		float* m_floatBlock;  // the _Fsri decoders' coefficients (already scaled)
	};
	const unsigned char* m_matrix;  // +0x20
	unsigned int m_quantiser;  // +0x24
	int* m_dcPredictor;  // +0x28
	const unsigned char* m_dcTable;  // +0x2C the DC size codes by their top 7 bits: size << 4 | length
	int m_nonIntra;  // +0x30
};

typedef int (*MpvBlockDecodeFn)(MpvDecoder* dec, MpvBlockState* state);
typedef void (*MpvBlockOutputFn)(const short* block, short* target, int count);
typedef void (*MpvSliceOutputFn)(MpvSliceState* slice);

// the 16 decoding conditions (MPV_SetCond), by index
struct MpvConditions
{
	unsigned char m_unused0[0x4];
	int m_cond1;  // Assumed: nonzero = errors do not count against the decoder (+0x14EC)
	unsigned char m_unused8[0x8];
	int m_cond4;  // Assumed: a table set selector of the picture header
	int m_cond5;  // Assumed: 5 motion compensation blocks when set
	int m_cond6;  // Assumed: the stream kind (3 = not MPEG-1)
	unsigned char m_unused1C[0xC];
	int m_cond10;  // Assumed: the second table set; a thumbnail decode when set (an eighth of the size)
	int m_mode;  // the decoder's mode (zigzag order, intra matrix, block functions)
	int m_pictureKind;  // picks the picture decode function
	unsigned int m_threadAffinity;  // the multi-threaded decoder's affinity mask
	unsigned char m_unused38[0x8];
};

// a picture's attributes (MPV_GetPicAtr copies all 32 words)
struct MpvPicAtr
{
	int m_width;  // in pixels (12 bits)
	int m_height;  // in pixels (12 bits)
	int m_macroblockColumns;
	int m_macroblockRows;
	unsigned int m_bitRate;  // Assumed (18 bits)
	unsigned int m_temporalReference;
	int m_pictureType;
	unsigned int m_dropFrame;
	unsigned int m_hours;
	unsigned int m_minutes;
	unsigned int m_seconds;
	unsigned int m_pictures;
	int m_gopCount;
	int m_sequenceCount;
	unsigned int m_unknown38;
	int m_useMpeg2Decoder;  // Assumed: 1 = decoded by the MPEG-2 decoder  Guessed: the name.
	unsigned int m_unknown40;
	unsigned int m_unknown44;
	unsigned int m_frameRateCode;
	unsigned int m_bitRate2;  // Assumed: a copy of the sequence header's +0x154C
	unsigned short m_unknown50;
	unsigned short m_unknown52;
	unsigned char m_unknown54;
	unsigned char m_unknown55;
	unsigned char m_unknown56;
	unsigned char m_unknown57;
	unsigned char m_unknown58;
	unsigned char m_aspectRatio;
	unsigned char m_vbvSize;
	unsigned char m_unknown5B;
	unsigned char m_unknown5C;
	unsigned char m_unknown5D;
	unsigned char m_unknown5E;
	unsigned char m_unknown5F;
	unsigned char m_unknown60;
	unsigned char m_unknown61;
	unsigned char m_unknown62;
	unsigned char m_unknown63;
	unsigned char m_unknown64;
	unsigned char m_unused65[0x3];
	unsigned int m_pictureNumber;  // the I/P picture count << 16 | the picture within
	unsigned char m_unused6C[0x14];
};

// Assumed: a reference picture (three plane pointers and two sizes
struct MpvPicture
{
	unsigned char* m_planeU;  // Assumed: the chroma and luma planes
	unsigned char* m_planeV;
	unsigned char* m_planeY;
	short m_chromaStride;
	short m_lumaStride;
};

// the frame given to MPV_DecodeFrmSj (17 words), with the counts written back
struct MpvFrame
{
	MpvPicture m_forward;  // the forward reference
	MpvPicture m_backward;  // the backward reference
	MpvPicture m_output;  // where the caller wants the picture (unusable: laid out in m_workBuffer)
	unsigned char* m_workBuffer;
	MpvPicAtr* m_picAtr;  // where the picture's attributes go
	int m_decoded;  // macroblocks decoded
	int m_errors;
	short m_slices;
	unsigned char m_unused42[0x2];
};

// the MPEG-2 decoder plug-in's entry points (g_mpvm2v_Interface, 0x00FDCE80): every slot empty
// unless a decoder registers itself (none does in this build); the handle is the decoder's own
struct MpvM2vInterface
{
	void (*m_decodeFrame)(void* m2v, SJ sj, MpvFrame* frame);                         // +0x00
	void (*m_getBitRate)(void* m2v, int* frameRateCode);                              // +0x04
	void (*m_setCond)(void* m2v, int condition, int value);                           // +0x08
	void (*m_reset)(void* m2v);                                                       // +0x0C
	void (*m_getLinkFlg)(void* m2v, int* closedGop, int* brokenLink);                 // +0x10
	void (*m_getPicUsr)(void* m2v, int index, int* size);                             // +0x14
	int (*m_decodePicAtr)(void* m2v, SJ sj);                                          // +0x18
	void (*m_destroy)(void* m2v);                                                     // +0x1C
	void* (*m_create)(MpvMulti* multi);                                               // +0x20 given the decoder's multi-threaded decoder
	void (*m_setPicUsrBuf)(void* m2v, void* buffer, int size);                        // +0x24
	void (*m_finish)();                                                               // +0x28
	void (*m_init)(int alignment, void* work, int size);                              // +0x2C
	void* m_setup;                                                                    // +0x30 non-zero once set up
	void (*m_setUsrSj)(void* m2v, int index, SJ sj, MpvUserDataFn callback, unsigned int context);  // +0x34
	void (*m_getPicAtr)(void* m2v, MpvPicAtr* atr);                                   // +0x38
	void (*m_getVbvBufSiz)(void* m2v, int* bitRate, int* vbvDelay, int* vbvBufferSize);  // +0x3C
};

// a motion compensation block (a prediction copied or averaged into the target)
typedef void (*MpvMcBlockFn)(const unsigned char* source, unsigned char* target, int offset, int stride, int rows);

// a block handed to the IDCT: its coefficients, where in the picture it is written and the
// plane's stride (a list ends with a null block)
struct MpvIdctBlock
{
	short* m_pCoefficients;
	unsigned char* m_target;
	int m_stride;
};
// the IDCT of a list of blocks (put, or added to the prediction)
typedef void (*MpvIdctFn)(const MpvIdctBlock* blocks);

// a motion vector's code (forward at +0x1590, backward at +0x15B4)
struct MpvVector
{
	unsigned int m_fullPel;
	int m_size;  // the f code - 1
	int m_shift;  // 0x1B - size
	int m_range;  // 1 << size
	int m_predictX;  // +0x10
	int m_predictY;  // +0x14
	int m_vectorX;  // +0x18
	int m_vectorY;  // +0x1C
	unsigned char m_unused20[0x4];
};

// a header level's user data output (MPV_SetUserBuffer)
struct MpvUserData
{
	SJ m_stream;
	MpvUserDataFn m_callback;
	unsigned int m_context;
};

// the error callback, its object and the last code, with the macroblock counts (all cleared by mpverr_InitRecord
struct MpvErrorRecord
{
	MpvErrorFn m_callback;
	void* m_object;
	int m_code;
	int m_decoded;  // macroblocks decoded
	int m_errors;
};

// the block motion compensation predicts (MpvDecoder +0x134C): the predictors (mpvumct08_*) write a pel of the destination from the reference (and its next row, for the vertical halves). Not verified against the running game.
struct MpvMcBlock
{
	unsigned char m_unused0[0x18];
	unsigned char* m_pDestination;
	unsigned char m_unused1C[0x4];
	int m_stride;  // the reference's row stride
	const unsigned char* m_pReference;
	const unsigned char* m_pReferenceBelow;  // a row (and the half pel) further
	unsigned char m_unused2C[0x18];
};

// an MPV decoder handle (MPV_Create): the blocks and matrices, the bit reader and tables, the conditions, the picture attributes and the decoding state
// one row of the decoder's motion compensation table
struct MpvMcTableEntry
{
	unsigned char* m_pointer;
	int m_size;
};

// a macroblock's prediction functions (MpvDecoder::m_predictMacroblock) by its motion vectors: a B picture
// picks (type >> 2) & 3; the one in use sits first, skipped macroblocks redo it
enum MpvPredictDirection
{
	kMpvPredictCurrent = 0,
	kMpvPredictBackward = 1,
	kMpvPredictForward = 2,
	kMpvPredictBoth = 3
};

struct MpvDecoder
{
	short m_blocks[6][64];  // the macroblock's six 8x8 coefficient blocks
	union
	{
		char m_work[0x600];
		short m_workBlocks[6][128];  // the coefficients the slice layer takes
	};
	short m_coefficients[6][64];  // +0x900 the coefficients of the blocks being read
	unsigned char m_intraMatrix[0x40];
	unsigned char m_nonIntraMatrix[0x40];
	unsigned char m_predictionBuffer0[0x180];  // the forward prediction (also the slice buffer and the motion compensation rows)
	unsigned char m_predictionBuffer1[0x480];  // the backward prediction
	MpvBits m_bits;  // the reader the macroblock decoders share
	const unsigned int* m_codesByByte;  // the DCT codes by their top byte: run, level (signed), length
	const short* m_codes11;  // the 11-bit DCT codes (0000001...) by their top 10 bits: run, level (signed)
	const short* m_codes13;  // the 13-bit codes (00000001...) by their top 12 bits
	const short* m_codes14;  // the 14-bit codes (000000001...) by their top 13 bits
	const short* m_codes15;  // the 15-bit codes (0000000001...) by their 4 bits after the prefix
	const short* m_codes16;  // the 16-bit codes (00000000001...)
	const short* m_codes17;  // the 17-bit codes (00000000000...)
	const unsigned char* m_zigzag;  // the scan order
	const short* m_dcCodeMasks;  // the shared work +0x1100: the DC size code's bits cleared, by code length
	float* m_scales;  // the shared work +0x11A0
	char* m_shared12A0;  // the shared work +0x12A0
	MpvVlcStep* m_vlcSteps;  // the shared work +0x12C0
	const unsigned char* m_clipTable;  // the saturation table
	MpvBlockState m_blockState;
	MpvSliceState m_slice;
	MpvMcBlock m_mc;  // the motion compensated block being predicted (+0x134C)
	MpvMcSources m_sources;  // +0x1390
	MpvOutputSet m_outputs;  // +0x13A0
	int m_mcCount2;
	MpvMcTableEntry m_mcTable[6];  // +0x13D8
	int m_state;  // 1 free, 2 in use
	int m_unknown140C;
	union
	{
		MpvConditions m_cond;
		int m_conditions[0x10];
	};
	int m_progressInterval;  // macroblocks between the progress callbacks
	MpvProgressFn m_progressCallback;
	void* m_progressArgument;
	MpvPicAtr m_picAtr;
	MpvErrorRecord m_error;
	MpvFrame m_frame;
	MpvPicture m_target;  // +0x1534 the picture being written
	unsigned int m_aspectRatio;
	unsigned int m_frameRateCode;
	unsigned int m_bitRate;
	unsigned int m_vbvSize;
	unsigned int m_closedGop;
	unsigned int m_brokenLink;
	unsigned int m_vbvDelay;
	MpvSliceFn m_decodeSlice;  // by the picture type
	MpvSkipMacroblocksFn m_skipMacroblocks;
	MpvBlocksFn m_decodeMacroblock;
	MpvBlocksFn m_decodeMacroblock2;
	MpvMacroblockFn m_outputMacroblock;
	MpvMacroblockFn m_predictMacroblock[4];  // by MpvPredictDirection
	union
	{
		MpvBlockOutputFn m_outputBlock;  // the block mode (2): one block's inverse transform
		MpvSliceOutputFn m_outputAllBlocks;  // the slice mode (1): the slice's blocks, all of them
	};
	MpvSliceOutputFn m_outputSlice;
	unsigned int m_quantiserScale;
	MpvVector m_forward;
	MpvVector m_backward;
	int m_address;  // the macroblock address
	int m_row;
	int m_column;
	int m_lastMacroblock;
	unsigned int m_macroblockType;  // the address increment entry's type bits
	unsigned int m_codedBlockPattern;
	int m_dcPredictors[3];  // luminance, the two chrominances
	int m_codec;  // 0 not known yet, 1 MPEG-1, 2 MPEG-2
	int m_timing0;  // STCCODE's first value
	int m_timing1;
	int m_timing2;
	short* m_blockPointers[6];
	int m_errorPending;
	int m_errorCount;
	SJCK m_chunk;  // the stream's current chunk
	int m_chunkBitOffset;
	unsigned int m_dcPrecision;  // 3 when set by the user data (IDCPREC)
	MpvBlockDecodeFn m_decodeIntraBlock;
	MpvBlockDecodeFn m_decodeInterBlock;
	int m_unknown1644;
	int m_progressCountdown;
	const unsigned char* m_dcTableLuma;
	const unsigned char* m_dcTableChroma;
	void* m_m2v;  // the MPEG-2 decoder
	int m_level;  // the header level (1 sequence, 2 GOP, 3 picture)
	MpvUserData m_userData[4];  // by header level
	void* m_picUserBuffer;
	int m_picUserBufferSize;
	int m_picUserSize;
	unsigned char m_unused1698[0x4];
	MpvMacroblockFn m_decodePictureEnd;  // by the picture kind
	int m_firstRow;  // the rows decoded since last taken
	int m_lastRow;
	int m_pictureCount;
	int m_referenceCount;  // I and P pictures
	int m_withinReference;  // pictures since the last I or P
	int m_vectorsClamped;  // the vectors held back inside the picture
	int m_aborted;
	MpvMulti* m_multi;  // the multi-threaded decoder
	unsigned char m_unused16C0[0x40];
};

// the decoder's VLC lookup tables (0x00EECDAC): mpvvlc_SetDflPtr points them at the tables built
// in mpv_vlc.cpp and the constant DCT code tables; MPVVLC_Init with a work then at the work's copies
// (MpvVlcWorkCopy). Long code tables are indexed by the code's bits from its first 1.
struct MpvVlcPointers
{
	const short* codes15;                       // +0x00 the 15-bit DCT codes (the constant tables below, or their copies)
	const short* codes16;                       // +0x04
	const unsigned short* motionCodeShort;      // +0x08
	const unsigned short* mbTypeP;              // +0x0C
	const unsigned short* mbAddrIncCShort;      // +0x10
	const unsigned short* mbAddrIncC;           // +0x14 the B picture increments + types, likewise
	const unsigned char* dcSizeLuminance;       // +0x18 the DC size codes (short tables: 8-bit DC precision)
	const unsigned short* mbAddrIncShort;       // +0x1C
	const unsigned short* mbAddrIncBShort;      // +0x20
	const unsigned short* mbAddrIncB;           // +0x24 the P picture increments + types: long codes (< 0x80) by 11 bits; short ones >> 6
	const unsigned short* mbTypeB;              // +0x28
	const short* codes13;                       // +0x2C
	const unsigned char* dcSizeChrominanceLong; // +0x30 and the long ones (higher DC precisions)
	const unsigned short* codedBlockPattern;    // +0x34 coded_block_pattern by 9 bits (built by mpvvlc_InitDctTables)
	const unsigned char* dcSizeChrominance;     // +0x38
	const unsigned short* mbAddrInc;            // +0x3C the I picture increments: long codes by 11 bits; short ones >> 6
	const unsigned short* motionCode;           // +0x40
	const short* codes11;                       // +0x44
	const unsigned char* dcSizeLuminanceLong;   // +0x48
	const short* codes17;                       // +0x4C
	const short* codes14;                       // +0x50
	const unsigned int* intRunLevel;            // +0x54 the DCT codes by their top byte (MpvDecoder::m_codesByByte)
};

// the copies MPVVLC_Init makes in the shared work (+0x12F0), filled from the end down
struct MpvVlcWorkCopy
{
	unsigned short mbTypeB[0x40];               // +0x000
	unsigned short mbTypeP[0x20];               // +0x080
	unsigned short motionCodeShort[0x20];       // +0x0C0
	unsigned short motionCode[0x80];            // +0x100
	unsigned char dcSizeChrominance[0x80];      // +0x200
	unsigned char dcSizeLuminance[0x80];        // +0x280
	short codes17[0x10];                        // +0x300
	short codes16[0x10];                        // +0x320
	short codes15[0x10];                        // +0x340
	short codes14[0x10];                        // +0x360
	short codes13[0x10];                        // +0x380
	short codes11[0x8];                         // +0x3A0
	unsigned int intRunLevel[0x80];             // +0x3B0
};

extern "C"
{
	extern MpvVlcPointers g_mpvvlc_Pointers;                               // 0x00EECDAC
}

// the work shared by the handles (after them in MPV_Init's work, +0x360 past the last)
struct MpvSharedWork
{
	unsigned char m_unused0[0x1100];
	short m_dcCodeMasks[0x10];  // the DC size code's bits cleared, by code length (g_mpvbdec_CodeMasks)
	unsigned char m_zigzag[0x40];           // +0x1120 the scan order for the first table
	unsigned char m_zigzagAlternate[0x40];  // +0x1160 and for the second
	float m_scales[0x40];  // +0x11A0 the inverse transform's scales, in zigzag order
	char m_codeLengths[0x20];
	MpvVlcStep m_vlcSteps[6];
	MpvVlcWorkCopy m_vlcTables;  // +0x12F0 the VLC tables' copy (MPVVLC_Init)
	unsigned char m_clipTable[0x400];  // 0x180 zeros, 0 .. 255, 0x180 x 255
};

// the MPEG-2 decoder's bit reader (used bits first)
struct M2vBits
{
	int used;
	unsigned int current;
	unsigned int next;
	const unsigned char* data;
};

// the MPEG-2 video decoder's state (mpv_m2v.cpp
struct MpvM2v
{
	unsigned char m_unused0[0x18];
	unsigned int m_markerBit;
	unsigned char m_unused1C[0x26C];
	int m_scalableMode;
	unsigned char m_unused28C[0x54];
	int m_pictureType;  // 1 I, 2 P, 3 B
	unsigned char m_unused2E4[0x20];
	int m_fCode[4];  // [s][t]
	unsigned char m_unused314[0x4];
	int m_pictureStructure;  // 3 frame
	int m_topFieldFirst;
	int m_framePredFrameDct;
	int m_concealmentVectors;
	int m_qScaleType;
	unsigned char m_unused32C[0x264];
	int m_weightTableIndex;
	unsigned char m_unused594[0x24];
	unsigned int m_startCode;
	unsigned int m_verticalPositionExtension;
	unsigned int m_priorityBreakpoint;
	unsigned int m_quantiserScaleCode;
	unsigned int m_sliceExtensionFlag;
	unsigned int m_intraSlice;
	unsigned int m_sliceReserved;
	unsigned int m_extraBitSlice;
	unsigned int m_extraInformationSlice;
	unsigned char m_unused5DC[0x4];
	unsigned int m_escape;
	int m_increment;
	unsigned int m_macroblockType;
	unsigned int m_weightCode;
	int m_frameMotionType;
	int m_fieldMotionType;
	unsigned int m_dctType;
	unsigned int m_fieldSelect[4];  // [r][s]
	int m_motionCode[16];  // [r][s][t] (word index ((s + r * 2) * 2 + t))
	unsigned int m_motionResidual[16];  // [r][s][t]
	int m_dmvector[2];  // [t]
	unsigned int m_codedBlockPattern;
	unsigned char m_unused698[0x30];
	unsigned int m_verticalSize;
	int m_mbWidth;
	int m_mbHeight;
	unsigned char m_unused6D4[0x18];
	unsigned int m_sliceVerticalPosition;
	int m_address;
	int m_row;
	int m_column;
	unsigned char m_unused6FC[0xC];
	int m_sliceIncomplete;
	int m_sliceBroken;
	int m_scalableExtension;
	int m_spatialLowerLayer;
	unsigned char m_unused718[0x4];
	unsigned int m_codedBlocks;
	unsigned int m_dcReset;  // the DC predictors' value for the intra DC precision
	unsigned int m_dcPredictors[3];
	unsigned char m_unused730[0x44];
	unsigned char m_quantiserScale;
	unsigned char m_unused775[0xB];
	short m_blocks[6][64];
	unsigned char m_unusedA80[0x100];
	int m_sliceEnded;
	unsigned int m_weightClassTable;
	unsigned char m_unusedB88[0x4];
	int m_motionVectorCount;
	int m_predictionType;
	int m_mvFormat;  // 1 field
	int m_dmv;
	int m_pmv[8];  // [r][s][t] the motion vector predictors (the vectors used)
	int m_vector[8];  // [r][s][t] +0xBBC the vectors decoded
	unsigned char m_unusedBDC[0x30];
	int m_secondField;  // +0xC0C the picture is the second field of its frame
	unsigned char m_unusedC10[0x4];
	unsigned int m_weightClass;
	unsigned char* m_backwardReference[3];  // +0xC18
	unsigned char* m_forwardReference[3];  // +0xC24
	unsigned char* m_currentFrame[3];  // +0xC30 [1] is the luma plane the concealed macroblocks are marked on
	unsigned int m_lumaStride;  // +0xC3C
	unsigned int m_markStride;  // +0xC40
	unsigned char m_unusedC44[0x4];
	signed char m_blockHasAc[6];  // +0xC48 per block: AC coefficients present (else DC only)
	unsigned char m_unusedC4E[0x6];
	M2vBits m_bits;
	unsigned char m_unusedC64[0x4];
	int m_state;  // 4 slice header, 5 macroblock header, 6 blocks
	int m_firstRow;  // the rows decoded since last taken
	int m_lastRow;
	unsigned char m_unusedC74[0x30];
	int m_sliceCounts[5];  // per picture type
	int m_macroblockCounts[5];  // per picture type
	unsigned char m_unusedCCC[0x14];
	int m_errors;
	int m_vectorsClamped;
	int m_totalErrors;
	int m_totalVectorsClamped;
	unsigned char m_unusedCF0[0xC];
	int m_hasConcealReference;  // +0xCFC
	SJCK m_chunk;
	unsigned char m_unusedD08[0x4];
	int m_markingOff;  // +0xD0C
	MpvM2vAddBlocksFn m_addBlocks;  // +0xD10
	MpvM2vFormPredictionFn m_formPrediction;  // +0xD14
	unsigned char m_unusedD18[0x68];
	char m_work[0x600];
	short m_blocks2[6][64];
	unsigned char m_unused1680[0x300];
	short* m_blockPointers[6];
	MpvSliceState m_slice;
	unsigned char m_unused19EC[0x10];
	int m_sliceErrors;  // +0x19FC errors and clamped vectors of all slices
	int m_toleratedSliceErrors;  // +0x1A00
	unsigned char m_unused1A04[0x4];
	int m_tolerateSliceErrors;  // +0x1A08 0: decoding stops at the first
	unsigned char m_unused1A0C[0x104];
	short m_slicesDecoded;  // +0x1B10
	unsigned char m_unused1B12[0x12];
	int m_aborted;
	MpvM2vFn m_outputMacroblock;
	MpvM2vBlocksFn m_decodeIntraBlocks;
	MpvM2vBlocksFn m_decodeBlocks;
	MpvM2vFn m_beginMacroblock;
	unsigned char m_unused1B38[0x40];
	unsigned char m_unused1B78[0x8];  // not copied into a worker's decoder
};

// the decoder's slice interface the multi-threaded decoder calls (g_mpvsl_TaskInterface)
struct MpvSliceInterface
{
	MpvDecodeSliceFn m_decodeSlice;
	MpvMakeContextFn m_makeContext;
	MpvReleaseContextFn m_releaseContext;
	MpvSendGapFn m_sendGap;  // mpvmulti_ConcealTaskGap
};

// what MPVSL_DecPicture passes MPVMULTI_DecPicture, with the results
struct MpvMultiInfo
{
	MpvDecoder* m_decoder;
	const MpvSliceInterface* m_interface;
	int m_unknown8;
	unsigned int m_lastMacroblock;
	unsigned int m_height;
	unsigned int m_used;  // 1 when the multi-threaded decoder ran
	unsigned int m_decoded;
	unsigned int m_errors;
	short m_slices;
	unsigned char m_unused22[0x2];
};

// a slice for the workers: its offset in the joint and its results
struct MpvMultiTask
{
	int m_offset;
	unsigned char m_unused4[0x10];
	int m_decoded;
	int m_errors;
	int m_rangeStart;  // the macroblock range mpvmulti_ConcealTaskGap skips past
	int m_rangeEnd;
	unsigned char m_unused24[0x5C];
};

// a worker thread: its delegate, the call running on it, its processor, the delegate's work
struct MpvMultiWorker
{
	CriDelegateObj* m_dlg;
	int m_call;
	unsigned int m_processor;
	unsigned char m_dlgWork[0x50];
	unsigned char m_unused5C[0x24];
};

// a multi-threaded slice decoder (32 in a static pool)
struct MpvMulti
{
	int m_inUse;
	const MpvSliceInterface* m_interface;
	unsigned int m_affinity;  // 0x5A5A5A5A until set
	int m_aborted;
	unsigned char m_unused10[0x70];
	int m_next;  // the next slice to decode
	unsigned char m_unused84[0x7C];
	int m_limit;
	int m_count;
	unsigned char m_unused108[0x78];
	MpvSjObject m_scanSj;  // the picture's joint scanned for slices
	unsigned char m_unused1C8[0x38];
	MpvSjObject m_workerSj;  // the copy the workers start from
	unsigned char m_unused248[0x38];
	MpvMultiTask m_tasks[0x96];
};

// a concatenated movie: its number and its first frame
struct CrivmpvConcat
{
	int m_movie;
	int m_firstFrame;
};

// a plane of a decoded frame (2.00 layout): its pixels, size and pitch
struct CriMvPlane
{
	union
	{
		unsigned char* m_data;
		unsigned int m_address;  // the same, as the number the decoder computes the chroma planes from
	};
	unsigned int m_width;
	unsigned int m_height;
	unsigned int m_pitch;
};

// a decoded frame's information (the 2.00 layout, names after 2.68's CriMvFrameInfo where the use matches)
struct CriMvFrameInfo
{
	union
	{
		unsigned char* m_imagePtr;
		unsigned int m_imageAddress;  // the same, as the number handed back and compared with the references
	};
	int m_frameId;  // counted from the start (crivmpv_SetFrameTime)
	unsigned int m_width;
	unsigned int m_height;
	unsigned int m_pitch;  // the decoder keeps the frame rate here, the YUV hold writes the pitch
	unsigned char m_unused14[0x4];
	unsigned __int64 m_time;  // time / m_timeUnit seconds
	unsigned __int64 m_timeUnit;
	unsigned char m_unused28[0x10];
	unsigned int m_numPlanes;
	CriMvPlane m_planes[3];
	unsigned char m_unused6C[0x10];
	unsigned int m_unknown7C;  // cleared by the decoder
	unsigned int m_poolNumber;  // the frame's number counted in the pool when it was decoded
	int m_concatIndex;  // the concatenated movie it belongs to
	int m_cscFlag;  // the colour-space flag of the picture's user data
	unsigned int m_playingRecord;  // read by the player as its playing record (criMvPly_GetFrameARGB8888); this decoder never writes it
};

// a frame of the pool: its buffer, then the decoded frame's information
struct CrivmpvFrameInfo
{
	union
	{
		char* m_buffer;
		unsigned char* m_pixels;  // the same, as the planes point into it
	};
	unsigned int m_size;
	CriMvFrameInfo m_info;
};

// the video parameters the decoder reports (criVmpv_GetVideoParameter, 2.68 names: the first words of CriMvVideoParameters), only the display size is written by this version
struct CrivmpvVideoParameters
{
	unsigned int m_maxWidth;
	unsigned int m_maxHeight;
	unsigned int m_dispWidth;
	unsigned int m_dispHeight;
};

// the CRI movie player's MPV video decoder handle (crivmpv_lib.cpp)
struct CriVmpv
{
	unsigned char m_unused0[0x4];
	int m_created;
	_criheap_struct* m_heap;
	int m_state;  // 2 decoding, 4 error
	int m_stopRequested; // Guessed: the name.
	int m_supplyTerminated;
	int m_isDecoding; // Guessed: the name.
	int m_width;
	int m_height;
	int m_frameCount;
	int m_framerate;
	unsigned int m_frames;  // the frame pool's frames
	unsigned int m_frameSize;
	CrivmpvFrameInfo* m_frameInfos;
	unsigned int m_frameInfoSize;
	CriSjObject* m_framePool;  // the frame pool joint (lanes: 0 free, 1 decoded, 2 forward reference, 3 backward reference)
	unsigned char* m_pPixels;
	MpvDecoder* m_mpv;
	MpvFrame m_frame;  // the reference planes and the frame decoding
	MpvPicAtr m_picAtr;
	unsigned char m_unused10C[0x4];
	CriSjChunk m_pending;  // the held frame's chunk, put back on release
	int m_pendingLane;
	CriSjObject* m_input;  // the input joint
	int m_numPictureData;
	int m_count124;
	int m_count128;
	int m_count12C;
	int m_count130;
	int m_count134;
	int m_count138;
	int m_count13C;
	int m_count140;
	int m_count144;
	int m_count148;
	CrivmpvConcat m_concat[8];
	unsigned char m_unused18C[0x4];
	CrivmpvSequenceFn m_sequenceCallback;
	CriMvPlayer* m_sequenceObject;
	CrivmpvEndFn m_endCallback;
	void* m_endObject;
	SjRbf* m_ringBuffer;  // the ring buffer joint
	unsigned char* m_buffer;  // the ring buffer's start
	int m_bufferSize;
	int m_bufferExtra;
	int m_frameOffset;
	int m_frameOffsetCount;
	int m_poolFrameCount; // Guessed: the name.
};

// a decoded alpha frame's information (0x48 bytes: the alpha interface's frames, the head of
// CriMvFrameInfo's layout; the player clears 0x48 bytes of it)
struct CriMvAlphaFrameInfo
{
	union
	{
		unsigned char* m_imagePtr;
		unsigned int m_imageAddress;  // the same, as the number handed back
	};
	int m_frameId;
	unsigned int m_width;
	unsigned int m_height;
	unsigned int m_pitch;
	unsigned char m_unused14[0x4];
	unsigned __int64 m_time;
	unsigned char m_unused20[0x1C];
	unsigned int m_poolNumber;  // the pool frame's m_poolNumber
	int m_hasAlpha;  // 1 for every alpha frame, reported by the player (CriMvPlayerFrameInfo::m_alphaValue)
	unsigned char m_unused44[0x4];
};

// a picture's planes as the colour converter takes them (the player's source: Y, Cb, Cr and the
// alpha plane; its target: the one 32-bit image plane)
struct CriMvPlyYuvBuffers
{
	unsigned int m_numPlanes;
	CriMvPlane m_planes[4];
};

// a single-plane target (the 32-bit image) for the colour converter: the head of CriMvPlyYuvBuffers
struct CriMvPlyImageBuffer
{
	unsigned int m_numPlanes;
	CriMvPlane m_plane;
};

// the video decoder interface criVdec forwards to (criVmpv's table 0x00BBCF60), slot names after
// the criVdec functions that call them
struct CriVdecInterface
{
	void (*Initialize)();                                                                                     // +0x00
	void (*Finalize)();                                                                                       // +0x04
	CriVmpv* (*Create)(_criheap_struct* heap, int width, int height, int frames, void* buffer, int size, int extra);  // +0x08
	void (*Destroy)(CriVmpv* vmpv);                                                                           // +0x0C
	CriSjObject* (*GetInputSj)(CriVmpv* vmpv);                                                                 // +0x10
	int (*GetStatus)(CriVmpv* vmpv);                                                                          // +0x14
	void (*Execute)(CriVmpv* vmpv);                                                                           // +0x18
	int (*DecodeFrame)(CriVmpv* vmpv);                                                                        // +0x1C
	void (*SkipFrame)(CriVmpv* vmpv);                                                                         // +0x20
	void (*Start)(CriVmpv* vmpv);                                                                             // +0x24
	void (*RequestStop)(CriVmpv* vmpv);                                                                       // +0x28
	void (*TerminateSupply)(CriVmpv* vmpv);                                                                   // +0x2C
	int (*GetNumPictureData)(CriVmpv* vmpv);                                                                  // +0x30
	int (*GetNumDecPool)(CriVmpv* vmpv);                                                                      // +0x34
	unsigned int (*GetNextFrameInfo)(CriVmpv* vmpv, CriMvFrameInfo* info);                                    // +0x38
	const void* m_getFrameBuffer;                                                                             // +0x3C empty in this version
	int (*CopyFrameYuvBuffers)(CriVmpv* vmpv, const CriMvPlane* planes, CriMvFrameInfo* info);                // +0x40
	unsigned int (*GetFramePointer)(CriVmpv* vmpv, CriMvFrameInfo* info);                                     // +0x44
	void (*ReleaseFramePointer)(CriVmpv* vmpv, const CriMvFrameInfo* frame);                                  // +0x48
	void (*GetVideoParameter)(CriVmpv* vmpv, CrivmpvVideoParameters* parameters);                             // +0x4C
	void (*GetOffsetConcatenated)(CriVmpv* vmpv, int picture, unsigned long long* time, unsigned long long* rate);  // +0x50
	void (*GetFramePoolInfo)(CriVmpv* vmpv, int* numPictures, int* lane1, int* lane3, int* lane2, int* lane0);  // +0x54
	void (*SetFramerate)(CriVmpv* vmpv, int framerate);                                                       // +0x58
	const void* m_setSeekPosition;                                                                            // +0x5C empty in this version
};

// the alpha channel decoder's interface (0x00BBCFC0): the same first twelve slots, then the
// alpha frames' own
struct CriVdecAlphaInterface
{
	void (*Initialize)();                                                                                     // +0x00
	void (*Finalize)();                                                                                       // +0x04
	CriVmpv* (*Create)(_criheap_struct* heap, int width, int height, int frames, void* buffer, int size, int extra);  // +0x08
	void (*Destroy)(CriVmpv* vmpv);                                                                           // +0x0C
	CriSjObject* (*GetInputSj)(CriVmpv* vmpv);                                                                 // +0x10
	int (*GetStatus)(CriVmpv* vmpv);                                                                          // +0x14
	void (*Execute)(CriVmpv* vmpv);                                                                           // +0x18
	int (*DecodeFrame)(CriVmpv* vmpv);                                                                        // +0x1C
	void (*SkipFrame)(CriVmpv* vmpv);                                                                         // +0x20
	void (*Start)(CriVmpv* vmpv);                                                                             // +0x24
	void (*RequestStop)(CriVmpv* vmpv);                                                                       // +0x28
	void (*TerminateSupply)(CriVmpv* vmpv);                                                                   // +0x2C
	int (*GetNumDecPool)(CriVmpv* vmpv);                                                                      // +0x30
	unsigned int (*GetNextFrameInfo)(CriVmpv* vmpv, CriMvAlphaFrameInfo* info);                               // +0x34
	unsigned int (*CopyFrameBuffers)(CriVmpv* vmpv, const CriMvPlane* target, CriMvAlphaFrameInfo* info);     // +0x38
	const void* m_getFrameBuffer;                                                                             // +0x3C empty in this version
	unsigned int (*GetFramePointer)(CriVmpv* vmpv, CriMvAlphaFrameInfo* info);                                // +0x40
	void (*ReleaseFramePointer)(CriVmpv* vmpv, const CriMvAlphaFrameInfo* frame);                             // +0x44
};
