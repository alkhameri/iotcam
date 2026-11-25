#pragma once
#include <stdint.h>
#include <stddef.h>
#include <algorithm>
#include <cstdlib>

namespace photo {
constexpr int Width = 1080, Height = 810;
constexpr int MaxDecodeWidth = 1296, MaxDecodeHeight = 972;
inline bool validOriginalDimensions(int width,int height) {
  return width==2592 && (height==1944 || height==1936);
}
// Append presets so the original five indices keep their meaning.
enum Filter { Original, Rio, Paris, NewYork, Pixel, Golden, Coast, Rose, Film, Dusk, Edges, FilterCount };
inline const char* name(int filter) {
  const char* names[] = {"Original", "Rio", "Paris", "New York", "Pixel", "Golden", "Coast", "Rose", "Film", "Dusk", "Edges"};
  return filter>=0 && filter<FilterCount ? names[filter] : "Unknown";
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

// Tone curves and luminance-dependent color casts retain scene detail. These
// are our own looks, not proprietary Instagram LUTs. All math is fixed point.
struct Grade {
  uint8_t curve[9]; // Input knots: 0,32,64,96,128,160,192,224,255.
  int saturation;
  RGB shadows, midtones, highlights;
};
inline RGB grade(RGB c, const Grade& look) {
  int lum=luma(c), segment=std::min(7,lum/32), span=segment==7 ? 31 : 32;
  int tone=look.curve[segment]+(look.curve[segment+1]-look.curve[segment])*(lum-segment*32)/span;
  int shadows=std::max(0,128-lum)*2, highlights=std::max(0,lum-128)*2;
  int mids=256-shadows-highlights;
  auto channel=[&](int v,int s,int m,int h) {
    return (v-lum)*look.saturation/100+(s*shadows+m*mids+h*highlights)/256;
  };
  RGB delta{channel(c.r,look.shadows.r,look.midtones.r,look.highlights.r),
            channel(c.g,look.shadows.g,look.midtones.g,look.highlights.g),
            channel(c.b,look.shadows.b,look.midtones.b,look.highlights.b)};
  // Compress chroma together at the gamut boundary instead of clipping each
  // channel independently and losing highlight color/detail.
  int scale=256;
  for(int d: {delta.r,delta.g,delta.b}) {
    if(d>0) scale=std::min(scale,(255-tone)*256/d);
    if(d<0) scale=std::min(scale,tone*256/-d);
  }
  return {tone+delta.r*scale/256,tone+delta.g*scale/256,tone+delta.b*scale/256};
}
inline RGB color(RGB c,int selected) {
  static constexpr Grade rio={{2,24,58,99,144,185,218,241,253},155,{-6,0,6},{16,4,-14},{10,5,-8}};
  static constexpr Grade golden={{6,35,66,99,134,168,200,228,250},108,{-9,0,8},{10,2,-14},{18,9,-17}};
  static constexpr Grade coast={{3,25,56,92,132,173,210,237,252},112,{-15,6,18},{-6,5,13},{8,4,-5}};
  static constexpr Grade rose={{10,42,72,104,136,168,199,227,250},96,{10,-8,9},{13,-5,5},{15,2,7}};
  static constexpr Grade film={{19,44,71,100,130,160,189,217,242},76,{6,9,-6},{6,3,-7},{11,7,-12}};
  static constexpr Grade dusk={{3,19,43,74,110,150,191,226,250},90,{-3,-11,18},{9,-6,13},{12,2,-7}};
  switch(selected) {
    case Rio: return grade(c,rio);
    case Golden: return grade(c,golden);
    case Coast: return grade(c,coast);
    case Rose: return grade(c,rose);
    case Film: return grade(c,film);
    case Dusk: return grade(c,dusk);
    case NewYork: {
      int v=clamp(128+(luma(c)-128)*135/100);
      return {v,v,v};
    }
    case Paris: {
      int lum=luma(c);
      auto tone=[=](int v) { return 128+((lum+(v-lum)*75/100)-128)*88/100; };
      return {tone(c.r)+12,tone(c.g)+7,tone(c.b)+4};
    }
    default: return c;
  }
}

using Progress = void (*)();
inline void progress(Progress callback,int row) { if(callback && row%16==0) callback(); }
constexpr int EdgeScale=3, EdgeWidth=Width/EdgeScale, EdgeHeight=Height/EdgeScale;
constexpr size_t EdgePlaneBytes=EdgeWidth*EdgeHeight, EdgeScratchBytes=2*EdgePlaneBytes;
static_assert(Width%EdgeScale==0 && Height%EdgeScale==0,"Edge grid must cover the complete image");

// 3x3 area reduction -> separable 5x5 Gaussian -> 3x3 Sobel -> soft threshold.
// The combined footprint is 21 posting pixels, suppressing fine texture rather
// than tracing every sensor/JPEG speckle. White contours on black; no geometry change.
// Scratch must not overlap pixels. Firmware borrows its unused posting buffer.
inline bool edges(uint16_t* pixels,uint8_t* scratch,size_t bytes,Progress callback) {
  if(!scratch || bytes<EdgeScratchBytes) return false;
  uint8_t* gray=scratch;
  uint8_t* work=scratch+EdgePlaneBytes;
  for(int y=0;y<EdgeHeight;++y) {
    for(int x=0;x<EdgeWidth;++x) {
      int sum=0;
      for(int dy=0;dy<EdgeScale;++dy) for(int dx=0;dx<EdgeScale;++dx)
        sum+=luma(unpack(pixels[(y*EdgeScale+dy)*Width+x*EdgeScale+dx]));
      gray[y*EdgeWidth+x]=uint8_t((sum+4)/9);
    }
    progress(callback,y);
  }
  constexpr int weights[]={1,4,6,4,1};
  for(int y=0;y<EdgeHeight;++y) {
    for(int x=0;x<EdgeWidth;++x) {
      int sum=0;
      for(int k=-2;k<=2;++k) sum+=weights[k+2]*gray[y*EdgeWidth+std::max(0,std::min(EdgeWidth-1,x+k))];
      work[y*EdgeWidth+x]=uint8_t((sum+8)/16);
    }
    progress(callback,y);
  }
  for(int y=0;y<EdgeHeight;++y) {
    for(int x=0;x<EdgeWidth;++x) {
      int sum=0;
      for(int k=-2;k<=2;++k) sum+=weights[k+2]*work[std::max(0,std::min(EdgeHeight-1,y+k))*EdgeWidth+x];
      gray[y*EdgeWidth+x]=uint8_t((sum+8)/16);
    }
    progress(callback,y);
  }
  for(int y=0;y<EdgeHeight;++y) {
    for(int x=0;x<EdgeWidth;++x) {
      auto at=[&](int dx,int dy) { return int(gray[std::max(0,std::min(EdgeHeight-1,y+dy))*EdgeWidth+std::max(0,std::min(EdgeWidth-1,x+dx))]); };
      int gx=at(1,-1)+2*at(1,0)+at(1,1)-at(-1,-1)-2*at(-1,0)-at(-1,1);
      int gy=at(-1,1)+2*at(0,1)+at(1,1)-at(-1,-1)-2*at(0,-1)-at(1,-1);
      int magnitude=(std::abs(gx)+std::abs(gy))/4;
      work[y*EdgeWidth+x]=uint8_t(clamp((magnitude-18)*4));
    }
    progress(callback,y);
  }
  // Bilinear enlargement avoids blocky stair steps on the reduced contour map.
  for(int y=0;y<Height;++y) {
    int sy=y/EdgeScale, wy=y%EdgeScale, bottom=std::min(EdgeHeight-1,sy+1);
    for(int x=0;x<Width;++x) {
      int sx=x/EdgeScale, wx=x%EdgeScale, right=std::min(EdgeWidth-1,sx+1);
      int a=work[sy*EdgeWidth+sx]*(3-wx)+work[sy*EdgeWidth+right]*wx;
      int b=work[bottom*EdgeWidth+sx]*(3-wx)+work[bottom*EdgeWidth+right]*wx;
      int v=(a*(3-wy)+b*wy+4)/9;
      pixels[y*Width+x]=pack({v,v,v});
    }
    progress(callback,y);
  }
  return true;
}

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

inline bool filter(uint16_t* pixels,int selected,uint8_t* scratch=nullptr,size_t scratchBytes=0,Progress callback=nullptr) {
  if(!pixels || selected<0 || selected>=FilterCount) return false;
  if (selected == Original) return true;
  if (selected == Edges) return edges(pixels,scratch,scratchBytes,callback);
  if (selected == Pixel) {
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
      progress(callback,y);
    }
    return true;
  }
  for (int y=0;y<Height;++y) {
    for(int x=0;x<Width;++x) pixels[y*Width+x]=pack(color(unpack(pixels[y*Width+x]),selected));
    progress(callback,y);
  }
  return true;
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
