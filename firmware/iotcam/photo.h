#pragma once
#include <stdint.h>
#include <stddef.h>
#include <algorithm>

namespace photo {
constexpr int Width = 1080, Height = 810;
constexpr int MaxDecodeWidth = 1296, MaxDecodeHeight = 972;
inline bool validOriginalDimensions(int width,int height) {
  return width==2592 && (height==1944 || height==1936);
}
constexpr int FilterCount = 5;
inline const char* name(int filter) {
  const char* names[] = {"Original", "Rio", "Paris", "New York", "Pixel"};
  return names[filter % FilterCount];
}
struct RGB { int r, g, b; };
inline RGB unpack(uint16_t pixel) {
  return {int((pixel >> 11) * 255 / 31), int(((pixel >> 5) & 63) * 255 / 63), int((pixel & 31) * 255 / 31)};
}
inline int clamp(int value) { return std::max(0, std::min(255, value)); }
inline uint16_t pack(RGB c) {
  return uint16_t((((clamp(c.r) * 31 + 127) / 255) << 11) | (((clamp(c.g) * 63 + 127) / 255) << 5) | ((clamp(c.b) * 31 + 127) / 255));
}
inline int luma(RGB c) { return (77 * c.r + 150 * c.g + 29 * c.b) >> 8; }

// Crop the decoded half-resolution original to 1280x960, then resize in place.
// The small central crop preserves 4:3 for both 1944- and 1936-row Mega revisions.
// Every source index is ahead of its destination, so forward writes are safe.
inline bool resize(uint16_t* pixels, int sourceWidth, int sourceHeight) {
  if (sourceWidth != MaxDecodeWidth || (sourceHeight != 972 && sourceHeight != 968)) return false;
  const int left = (sourceWidth - 1280) / 2, top = (sourceHeight - 960) / 2;
  for (int y = 0; y < Height; ++y) {
    int fy = (y * 960 * 256) / Height;
    int sy = top + (fy >> 8), wy = fy & 255;
    for (int x = 0; x < Width; ++x) {
      int fx = (x * 1280 * 256) / Width;
      int sx = left + (fx >> 8), wx = fx & 255;
      RGB a = unpack(pixels[sy * sourceWidth + sx]);
      RGB b = unpack(pixels[sy * sourceWidth + sx + 1]);
      RGB c = unpack(pixels[(sy + 1) * sourceWidth + sx]);
      RGB d = unpack(pixels[(sy + 1) * sourceWidth + sx + 1]);
      auto blend = [=](int av, int bv, int cv, int dv) {
        return ((av * (256-wx) + bv * wx) * (256-wy) + (cv * (256-wx) + dv * wx) * wy + 32768) >> 16;
      };
      pixels[y * Width + x] = pack({blend(a.r,b.r,c.r,d.r), blend(a.g,b.g,c.g,d.g), blend(a.b,b.b,c.b,d.b)});
    }
  }
  return true;
}

inline void filter(uint16_t* pixels, int selected) {
  if (selected == 0) return;
  if (selected == 4) {
    constexpr int block = 24;
    for (int y = 0; y < Height; y += block) {
      for (int x = 0; x < Width; x += block) {
        RGB sum{0,0,0}; int count = 0;
        for (int yy = y; yy < std::min(Height,y+block); ++yy)
          for (int xx = x; xx < std::min(Width,x+block); ++xx) {
            RGB c = unpack(pixels[yy * Width + xx]); sum.r += c.r; sum.g += c.g; sum.b += c.b; ++count;
          }
        uint16_t average = pack({sum.r/count, sum.g/count, sum.b/count});
        for (int yy = y; yy < std::min(Height,y+block); ++yy)
          for (int xx = x; xx < std::min(Width,x+block); ++xx) pixels[yy*Width+xx] = average;
      }
    }
    return;
  }
  for (int i = 0; i < Width * Height; ++i) {
    RGB c = unpack(pixels[i]); int lum = luma(c);
    if (selected == 3) {
      int v = clamp(128 + (lum-128) * 135/100);
      c = {v,v,v};
    } else {
      int saturation = selected == 1 ? 125 : 75;
      int contrast = selected == 1 ? 110 : 88;
      auto tone = [=](int v) { return 128 + ((lum+(v-lum)*saturation/100)-128)*contrast/100; };
      c = {tone(c.r) + (selected==1 ? 10 : 12), tone(c.g) + (selected==1 ? 1 : 7), tone(c.b) + (selected==1 ? -4 : 4)};
    }
    pixels[i] = pack(c);
  }
}

// Area average and ordered dither. The input is decoded from the exported JPEG.
inline void thumbnail(const uint16_t* pixels, uint8_t* output) {
  constexpr int w = 72, h = 54;
  const int bayer[16] = {0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
    int total=0, count=0;
    for (int sy=y*Height/h; sy<(y+1)*Height/h; ++sy)
      for (int sx=x*Width/w; sx<(x+1)*Width/w; ++sx) { total+=luma(unpack(pixels[sy*Width+sx])); ++count; }
    output[y*w+x] = total/count > bayer[(y&3)*4+(x&3)]*16+8;
  }
}
} // namespace photo
