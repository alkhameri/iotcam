#pragma once
#include "photo.h"

namespace buffers {
// Detailed 5 MP camera JPEGs exceeded the former 2.5 MiB original limit.
// Keep sensor resolution/quality unchanged and retain the exact original.
constexpr size_t OriginalCapacity=3584*1024, PostingCapacity=1536*1024;
constexpr size_t PixelBytes=photo::MaxDecodeWidth*photo::MaxDecodeHeight*sizeof(uint16_t);
constexpr size_t FixedPsramBytes=OriginalCapacity+PostingCapacity+PixelBytes;
static_assert(photo::EdgeScratchBytes<=PostingCapacity,"Edge scratch must fit the unused posting buffer");
static_assert(FixedPsramBytes+512*1024<=8*1024*1024,
              "Image buffers must leave at least 512 KiB of the target PSRAM");
inline bool validCaptureSize(size_t size) { return size>=4 && size<=OriginalCapacity; }
}
