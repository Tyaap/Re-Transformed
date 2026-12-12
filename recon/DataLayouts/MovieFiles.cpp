// MovieFiles.cpp: the ADX audio of the movies (.usm), whose header and blocks the decoder reads as they are.
// Changing one of these sizes or member offsets breaks reading that data.

#include <stddef.h>

#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriAdxDec/CriAdx.h"

// ExternalLibraries/cri/dev_libs/CriBase2/src/CriAdxDec/CriAdx.h
static_assert(sizeof(CriAdxBlock) == 0x12, "layout of CriAdxBlock");
static_assert(offsetof(CriAdxBlock, m_scale) == 0x0, "layout of CriAdxBlock");
static_assert(offsetof(CriAdxBlock, m_nibbles) == 0x2, "layout of CriAdxBlock");
static_assert(sizeof(CriAdxFileHeader) == 0x38, "layout of CriAdxFileHeader");
static_assert(offsetof(CriAdxFileHeader, m_signature) == 0x0, "layout of CriAdxFileHeader");
static_assert(offsetof(CriAdxFileHeader, m_headerSize) == 0x2, "layout of CriAdxFileHeader");
static_assert(offsetof(CriAdxFileHeader, m_encoding) == 0x4, "layout of CriAdxFileHeader");
static_assert(offsetof(CriAdxFileHeader, m_blockSize) == 0x5, "layout of CriAdxFileHeader");
static_assert(offsetof(CriAdxFileHeader, m_bits) == 0x6, "layout of CriAdxFileHeader");
static_assert(offsetof(CriAdxFileHeader, m_channels) == 0x7, "layout of CriAdxFileHeader");
static_assert(offsetof(CriAdxFileHeader, m_rate) == 0x8, "layout of CriAdxFileHeader");
static_assert(offsetof(CriAdxFileHeader, m_samples) == 0xC, "layout of CriAdxFileHeader");
static_assert(offsetof(CriAdxFileHeader, m_cutoff) == 0x10, "layout of CriAdxFileHeader");
static_assert(offsetof(CriAdxFileHeader, m_version) == 0x12, "layout of CriAdxFileHeader");
static_assert(offsetof(CriAdxFileHeader, m_flags) == 0x13, "layout of CriAdxFileHeader");
static_assert(offsetof(CriAdxFileHeader, m_unknown14) == 0x14, "layout of CriAdxFileHeader");
static_assert(offsetof(CriAdxFileHeader, m_delays) == 0x18, "layout of CriAdxFileHeader");
