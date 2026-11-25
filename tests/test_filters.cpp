#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
#include "../firmware/iotcam/photo.h"

using namespace photo;
static int pulses=0;
static void progressTick() { ++pulses; }
static int difference(RGB a,RGB b) { return std::abs(a.r-b.r)+std::abs(a.g-b.g)+std::abs(a.b-b.b); }

static void colors() {
  const char* expected[]={"Original","Rio","Paris","New York","Pixel","Golden","Coast","Rose","Film","Dusk","Edges"};
  assert(FilterCount==sizeof(expected)/sizeof(*expected));
  for(int i=0;i<FilterCount;++i) assert(std::strcmp(name(i),expected[i])==0);
  assert(std::strcmp(name(-1),"Unknown")==0);
  assert(std::strcmp(name(FilterCount),"Unknown")==0);
  for(int f: {Rio,Golden,Coast,Rose,Film,Dusk}) {
    // Preserve luminance ordering/detail on neutral ramps, including both ends.
    int previous=-1;
    for(int v=0;v<256;++v) {
      RGB out=color({v,v,v},f);
      assert(luma(out)>=previous-1); // Allow one 8-bit level from fixed-point cast rounding.
      previous=luma(out);
      assert(std::max({out.r,out.g,out.b})-std::min({out.r,out.g,out.b})<45);
    }
    assert(luma(color({255,255,255},f))-luma(color({0,0,0},f))>210);
    for(int p=0;p<65536;++p) {
      RGB out=color(unpack(uint16_t(p)),f);
      assert(out.r>=0 && out.r<=255 && out.g>=0 && out.g<=255 && out.b>=0 && out.b<=255);
    }
  }
  // Rio must be visibly stronger than its former small saturation/warmth bump.
  int before=0,after=0;
  for(RGB c: {RGB{120,90,70},RGB{70,115,75},RGB{90,130,170},RGB{160,100,110},RGB{140,145,130},RGB{100,100,100}}) {
    int lum=luma(c);
    auto oldTone=[&](int v) { return 128+((lum+(v-lum)*125/100)-128)*110/100; };
    RGB old={clamp(oldTone(c.r)+10),clamp(oldTone(c.g)+1),clamp(oldTone(c.b)-4)};
    before+=difference(c,old); after+=difference(c,color(c,Rio));
  }
  assert(after>before*3/2);
  RGB gold=color({140,140,140},Golden),coast=color({75,75,75},Coast),rose=color({140,140,140},Rose);
  assert(gold.r>gold.b+15 && coast.b>coast.r+15 && rose.r>rose.g+10);
  assert(luma(color({32,32,32},Film))>32 && luma(color({96,96,96},Dusk))<96);
}

static void contours() {
  std::vector<uint16_t> frame(Width*Height+2,0xbeef);
  uint16_t* pixels=frame.data()+1;
  std::vector<uint8_t> scratch(EdgeScratchBytes+2,0xa5);
  auto clear=[&](int v) { std::fill(pixels,pixels+Width*Height,pack({v,v,v})); };
  auto apply=[&]() {
    pulses=0;
    assert(filter(pixels,Edges,scratch.data()+1,EdgeScratchBytes,progressTick));
    assert(pulses>50); // Long passes cooperate with the hardware watchdog.
    assert(frame.front()==0xbeef && frame.back()==0xbeef);
    assert(scratch.front()==0xa5 && scratch.back()==0xa5);
  };
  clear(110);
  const auto unchanged=frame;
  assert(!filter(pixels,Edges));
  assert(!filter(pixels,Edges,scratch.data()+1,EdgeScratchBytes-1));
  assert(!filter(pixels,-1) && !filter(pixels,FilterCount));
  assert(frame==unchanged); // A workspace failure cannot corrupt an image.
  for(int v: {0,127,255}) {
    clear(v); apply();
    for(int i=0;i<Width*Height;++i) assert(pixels[i]==0); // No false border on uniform scenes.
  }
  // Full-contrast one-pixel texture and isolated dots should not become outlines.
  for(int y=0;y<Height;++y) for(int x=0;x<Width;++x) {
    int v=(x+y)%2 ? 240 : 16; pixels[y*Width+x]=pack({v,v,v});
  }
  apply();
  int64_t texture=0;
  for(int i=0;i<Width*Height;++i) texture+=luma(unpack(pixels[i]));
  assert(texture<Width*Height); // Mean below 1/255, despite 224-level source contrast.
  clear(30);
  for(int y=30;y<Height;y+=60) for(int x=30;x<Width;x+=60) pixels[y*Width+x]=pack({250,250,250});
  apply();
  for(int i=0;i<Width*Height;++i) assert(pixels[i]==0);

  // Preserve a medium-width subject and the major sides of a large rectangle.
  clear(40);
  for(int y=100;y<710;++y) for(int x=120;x<144;++x) pixels[y*Width+x]=pack({200,200,200});
  for(int y=180;y<630;++y) for(int x=270;x<810;++x) pixels[y*Width+x]=pack({200,200,200});
  apply();
  auto peak=[&](int left,int top,int w,int h) {
    int value=0;
    for(int y=top;y<top+h;++y) for(int x=left;x<left+w;++x) value=std::max(value,luma(unpack(pixels[y*Width+x])));
    return value;
  };
  assert(peak(110,300,20,100)>100 && peak(134,300,20,100)>100);
  assert(peak(260,300,20,100)>100 && peak(800,300,20,100)>100);
  assert(peak(400,170,100,20)>100 && peak(400,620,100,20)>100);
  assert(peak(400,300,100,100)==0 && peak(0,0,50,Height)==0);
  for(int y=0;y<Height;++y) for(int x=0;x<Width;++x) {
    int v=x>y+100 ? 200 : 40; pixels[y*Width+x]=pack({v,v,v});
  }
  apply();
  assert(peak(490,390,20,20)>100 && peak(200,400,100,100)==0);
  puts("Color range/detail, stronger Rio, edge scale/noise rejection, boundaries and workspace checks passed.");
}
int main() { colors(); contours(); }
