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
#include "../firmware/iotcam/buffers.h"

static std::vector<uint16_t> pixels(photo::MaxDecodeWidth*photo::MaxDecodeHeight);
static int width, height;
static int draw(JPEGDRAW* block) {
  for(int y=0;y<block->iHeight && block->y+y<height;++y)
    for(int x=0;x<block->iWidthUsed && block->x+x<width;++x)
      pixels[(block->y+y)*width+block->x+x]=block->pPixels[y*block->iWidth+x];
  return 1;
}

struct ControlsTest {
  Button button;
  Review review;
  ControlsTest() { button.sync(false,0); tick(false,35); }
  Action tick(bool down,uint32_t now) { return review.onButton(button.update(down,now)); }
  Action press(uint32_t now) {
    assert(tick(true,now)==Action::None);
    return tick(true,now+Button::DebounceMs);
  }
  Action release(uint32_t now) {
    assert(tick(false,now)==Action::None);
    return tick(false,now+Button::DebounceMs);
  }
  void finishRender(bool held,uint32_t now) { review.rendered(); button.sync(held,now); }
};

static void testControls() {
  ControlsTest c;
  assert(c.press(100)==Action::Capture); // Capture on press, without waiting for release.
  c.review.captured();
  assert(c.tick(true,2000)==Action::None);
  c.finishRender(true,2100);
  assert(c.tick(true,7000)==Action::None); // Initial capture hold never confirms.
  assert(c.release(7100)==Action::None); // Nor does releasing it change the filter.
  assert(c.review.selected==0 && c.review.mode==Mode::Review);
  for(int i=1;i<=photo::FilterCount;++i) {
    uint32_t start=8000+i*1000;
    assert(c.press(start)==Action::None);
    assert(c.review.selected==(i-1)%photo::FilterCount); // No filter change on down edge.
    assert(c.release(start+100)==Action::Render);
    assert(c.review.selected==i%photo::FilterCount);
    c.finishRender(false,start+200);
    c.tick(false,start+235);
  }
  const uint32_t confirmAt=9000+photo::FilterCount*1000;
  assert(c.press(confirmAt)==Action::None);
  assert(c.tick(true,confirmAt+1534)==Action::None);
  assert(c.tick(true,confirmAt+1535)==Action::Confirm);
  assert(c.review.selected==0 && c.review.mode==Mode::AwaitReceipt);
  assert(c.tick(true,confirmAt+5000)==Action::None); // Confirm exactly once per hold.
  c.review.received();
  assert(c.release(confirmAt+5100)==Action::None); // No new capture when releasing after receipt.
  assert(c.review.mode==Mode::Saved);
  assert(c.press(confirmAt+6000)==Action::Capture);

  ControlsTest retry;
  retry.review.mode=Mode::AwaitReceipt; retry.review.selected=3;
  assert(retry.press(100)==Action::None);
  assert(retry.release(200)==Action::None); // A short press cannot resend.
  assert(retry.press(300)==Action::None);
  assert(retry.tick(true,1835)==Action::Resend);
  assert(retry.tick(true,3000)==Action::None);
  assert(retry.review.selected==3);

  ControlsTest receipt;
  receipt.review.mode=Mode::AwaitReceipt;
  receipt.press(100);
  receipt.review.received(); // Receipt while the retry button is held.
  assert(receipt.tick(true,1635)==Action::None);
  assert(receipt.release(2000)==Action::None);
  assert(receipt.press(2100)==Action::Capture);

  ControlsTest failed;
  failed.review.mode=Mode::Rendering;
  failed.press(100);
  assert(failed.tick(true,1635)==Action::None); // Failed/stale export cannot publish.
  failed.release(2000);
  failed.press(2100);
  assert(failed.release(2200)==Action::Render);

  // Release debounce must not turn a just-short hold into an upload.
  ControlsTest boundary;
  boundary.review.mode=Mode::Review;
  boundary.press(100);
  assert(boundary.release(1634)==Action::Render); // 1499 ms from debounced press.
  ControlsTest threshold;
  threshold.review.mode=Mode::Review;
  threshold.press(100);
  assert(threshold.release(1635)==Action::Confirm); // Crossing threshold between polls.
  assert(threshold.tick(false,2000)==Action::None);

  Button button;
  button.sync(false,0);
  assert(button.update(false,35)==ButtonEvent::None);
  assert(button.update(true,100)==ButtonEvent::None);
  assert(button.update(false,120)==ButtonEvent::None);
  assert(button.update(true,130)==ButtonEvent::None);
  assert(button.update(true,164)==ButtonEvent::None);
  assert(button.update(true,165)==ButtonEvent::Pressed);
  assert(button.update(false,200)==ButtonEvent::None);
  assert(button.update(true,210)==ButtonEvent::None); // Release bounce.
  assert(button.update(false,300)==ButtonEvent::None);
  assert(button.update(false,335)==ButtonEvent::ShortPress);
  button.sync(true,400);
  assert(button.update(true,10000)==ButtonEvent::None); // Held across boot/busy sync.
  assert(button.update(false,10001)==ButtonEvent::None);
  assert(button.update(false,10036)==ButtonEvent::None);
  assert(button.update(true,10100)==ButtonEvent::None);
  assert(button.update(true,10135)==ButtonEvent::Pressed);

  // After processing, require a stable release even if the switch was sampled up.
  button.sync(false,12000);
  assert(button.update(true,12010)==ButtonEvent::None);
  assert(button.update(true,14000)==ButtonEvent::None);
  assert(button.update(false,14100)==ButtonEvent::None);
  assert(button.update(false,14135)==ButtonEvent::None);
  assert(button.update(true,14200)==ButtonEvent::None);
  assert(button.update(true,14235)==ButtonEvent::Pressed);

  const uint32_t start=0xfffffff0;
  button.sync(false,start);
  assert(button.update(false,start+35)==ButtonEvent::None);
  assert(button.update(true,start+100)==ButtonEvent::None);
  assert(button.update(true,start+135)==ButtonEvent::Pressed);
  assert(button.update(true,start+1635)==ButtonEvent::LongPress); // millis() rollover.
}

int main(int argc,char** argv) {
  if(argc==2 && std::string(argv[1])=="--list-filters") {
    for(int i=0;i<photo::FilterCount;++i) puts(photo::name(i));
    return 0;
  }
  testControls();
  for(int value=0;value<=65535;++value) assert(photo::pack(photo::unpack(value))==value);

  assert(argc==3);
  std::ifstream file(argv[1],std::ios::binary);
  std::vector<uint8_t> original((std::istreambuf_iterator<char>(file)),{});
  // Enforce the actual camera buffer limit, which the old codec-only test missed.
  assert(buffers::validCaptureSize(original.size()));
  assert(buffers::validCaptureSize(2805792)); // November 25 rejected captures.
  assert(buffers::validCaptureSize(2846752));
  assert(buffers::validCaptureSize(buffers::OriginalCapacity));
  assert(!buffers::validCaptureSize(buffers::OriginalCapacity+1));
  assert(!buffers::validCaptureSize(3));
  const auto immutable=original;
  std::vector<uint8_t> output(buffers::PostingCapacity), previous;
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
    assert(photo::filter(pixels.data(),filter%photo::FilterCount,output.data(),output.size()));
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
    if(filter==photo::FilterCount) assert(std::vector<uint8_t>(output.begin(),output.begin()+size)==previous); // Full cycle, no accumulated edits.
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
    assert(black);
    if(filter%photo::FilterCount!=photo::Edges) assert(white); // Edges may suppress an entire noise-only image.
  }
  puts("Controls, debounce, filter wrap, original preservation and JPEG round-trip passed.");
}
