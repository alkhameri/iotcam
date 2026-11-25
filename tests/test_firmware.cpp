#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include <JPEGDEC.h>
#undef INTELSHORT
#undef INTELLONG
#undef MOTOSHORT
#undef MOTOLONG
#include <JPEGENC.h>
#include "../firmware/iotcam/controls.h"

static std::vector<uint16_t> pixels(photo::MaxDecodeWidth*photo::MaxDecodeHeight);
static int width, height;
static int draw(JPEGDRAW* block) {
  for(int y=0;y<block->iHeight && block->y+y<height;++y)
    for(int x=0;x<block->iWidthUsed && block->x+x<width;++x)
      pixels[(block->y+y)*width+block->x+x]=block->pPixels[y*block->iWidth+x];
  return 1;
}

int main(int argc,char** argv) {
  Review review;
  assert(!review.next());
  assert(review.shutter()==Action::Capture);
  assert(review.shutter()==Action::None);
  review.captured();
  assert(review.shutter()==Action::None);
  review.rendered();
  for(int i=1;i<=photo::FilterCount;++i) {
    assert(review.next());
    assert(review.selected==i%photo::FilterCount);
    assert(review.shutter()==Action::None); // Cannot publish a stale preview.
    review.rendered();
  }
  assert(review.shutter()==Action::Confirm);
  assert(!review.next()); // Retry must preserve both filter and JPEG.
  assert(review.shutter()==Action::Resend);
  review.received();
  assert(review.mode==Mode::Saved);
  assert(review.shutter()==Action::Capture);
  Debounce button;
  assert(!button.update(true,1));
  assert(!button.update(false,5));
  assert(!button.update(true,10));
  assert(!button.update(true,44));
  assert(button.update(true,45));
  assert(!button.update(true,10000)); // Held shutter never confirms automatically.
  button.sync(true,10001);
  assert(!button.update(true,10100));
  button.sync(false,0xfffffff0);
  assert(!button.update(true,0xfffffff1));
  assert(button.update(true,40)); // millis() rollover.
  for(int value=0;value<=65535;++value) assert(photo::pack(photo::unpack(value))==value);

  assert(argc==3);
  std::ifstream file(argv[1],std::ios::binary);
  std::vector<uint8_t> original((std::istreambuf_iterator<char>(file)),{});
  const auto immutable=original;
  std::vector<uint8_t> output(1536*1024), previous;
  std::vector<uint8_t> preview(72*54);
  JPEGDEC decoder;
  JPEGENC encoder;
  for(int filter=0;filter<photo::FilterCount+1;++filter) {
    assert(decoder.openRAM(original.data(),original.size(),draw));
    width=decoder.getWidth()/2; height=decoder.getHeight()/2;
    decoder.setPixelType(RGB565_LITTLE_ENDIAN);
    decoder.setMaxOutputSize(8);
    assert(decoder.decode(0,0,JPEG_SCALE_HALF)==1);
    decoder.close();
    assert(photo::resize(pixels.data(),width,height));
    photo::filter(pixels.data(),filter%photo::FilterCount);
    JPEGENCODE job;
    assert(encoder.open(output.data(),output.size())==JPEGE_SUCCESS);
    assert(encoder.encodeBegin(&job,photo::Width,photo::Height,JPEGE_PIXEL_RGB565,JPEGE_SUBSAMPLE_420,JPEGE_Q_HIGH)==JPEGE_SUCCESS);
    for(int y=0;y<photo::Height;y+=job.cy)
      for(int x=0;x<photo::Width;x+=job.cx)
        assert(encoder.addMCU(&job,reinterpret_cast<uint8_t*>(pixels.data()+y*photo::Width+x),photo::Width*2)==JPEGE_SUCCESS);
    int size=encoder.close();
    assert(size>0 && size<int(output.size()));
    assert(encoder.getLastError()==JPEGE_SUCCESS);
    if(filter==0) previous.assign(output.begin(),output.begin()+size);
    if(filter==5) assert(std::vector<uint8_t>(output.begin(),output.begin()+size)==previous); // Full cycle, no accumulated edits.
    assert(original==immutable);
    std::ofstream out(std::string(argv[2])+"-"+std::to_string(filter)+".jpg",std::ios::binary);
    out.write(reinterpret_cast<char*>(output.data()),size);
    out.close();
    assert(decoder.openRAM(output.data(),size,draw));
    width=decoder.getWidth(); height=decoder.getHeight();
    assert(width==photo::Width && height==photo::Height);
    assert(decoder.decode(0,0,0)==1);
    decoder.close();
    photo::thumbnail(pixels.data(),preview.data());
    bool black=false,white=false;
    for(auto p:preview) { assert(p<=1); black|=p==0; white|=p==1; }
    assert(black && white);
  }
  puts("Controls, debounce, filter wrap, original preservation and JPEG round-trip passed.");
}
