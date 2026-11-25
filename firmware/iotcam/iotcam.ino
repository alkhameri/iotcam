#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Arducam_Mega.h>
#include <JPEGDEC.h>
#undef INTELSHORT
#undef INTELLONG
#undef MOTOSHORT
#undef MOTOLONG
#include <JPEGENC.h>
#include <esp_task_wdt.h>
#include <esp_random.h>
#include <esp_psram.h>
#include <SHA2Builder.h>
#include "controls.h"
#include "buffers.h"
#include "camera_config.h"
#include "portable.h"

constexpr int ButtonPin=4, ButtonGroundPin=6, SdaPin=8, SclPin=9;
constexpr int CsPin=10, MosiPin=11, SckPin=12, MisoPin=13;
constexpr uint32_t CameraSpiHz=8000000; // Vendor-recommended mode-0 clock.
using buffers::OriginalCapacity;
using buffers::PostingCapacity;
Adafruit_SSD1306 oled(128,64,&Wire,-1);
Arducam_Mega* camera=nullptr;
JPEGDEC decoder;
JPEGENC encoder;
Review review;
Button button;
uint8_t *original=nullptr, *posting=nullptr;
uint16_t* pixels=nullptr;
uint8_t preview[72*54];
size_t originalSize=0, postingSize=0;
int decodeWidth=0, decodeHeight=0;
char captureId[33]={0}, originalHash[65]={0}, postingHash[65]={0};
bool oledReady=false, hardwareReady=false, previewReady=false;
String incoming;
bool incomingOverflow=false;
char buzzedId[33]={0};

void feedWatchdog() { esp_task_wdt_reset(); }
void filterProgress() { feedWatchdog(); delay(1); }
void syncButton() {
  button.sync(digitalRead(ButtonPin)==LOW,millis());
}
void show(const char* title, const char* detail=nullptr) {
  if (!oledReady) return;
  oled.clearDisplay(); oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
  oled.setCursor(0,0); oled.print(title);
  if (detail) { oled.setCursor(0,20); oled.print(detail); }
  else if (previewReady) {
    for (int y=0;y<54;++y) for(int x=0;x<72;++x)
      if(preview[y*72+x]) oled.drawPixel(x+28,y+10,SSD1306_WHITE);
  }
  oled.display();
}
void error(const char* message) {
  Serial.print("ERROR "); Serial.println(message);
  show("Error",message);
}
bool fail(const char* message) { error(message); return false; }
uint8_t cameraDiagnostics(const char* stage) {
  auto* instance=camera->getCameraInstance();
  auto read=instance->arducamCameraOp->readReg;
  uint8_t id=read(instance,0x40);
  Serial.printf("DIAG camera %s id=%02x state=%02x fifo=%02x%02x%02x lowPower=%u\n",stage,
                id,read(instance,0x44),read(instance,0x47),read(instance,0x46),read(instance,0x45),
                unsigned(instance->lowPowerMode));
  return id;
}
bool isMega5MP(uint8_t id) {
  return id==SENSOR_5MP || id==SENSOR_5MP_1 || id==SENSOR_5MP_2;
}
struct CameraConfigBus {
  ArducamCamera* instance;
  uint32_t now() { return millis(); }
  void pause(uint32_t ms) { feedWatchdog(); delay(ms); }
  uint8_t read(uint8_t reg) { return instance->arducamCameraOp->readReg(instance,reg); }
  void write(uint8_t reg,uint8_t value) { instance->arducamCameraOp->writeReg(instance,reg,value); }
};
bool configureStill(uint8_t sensor) {
  auto* instance=camera->getCameraInstance();
  instance->currentPixelFormat=CAM_IMAGE_PIX_FMT_NONE;
  instance->currentPictureMode=CAM_IMAGE_MODE_NONE;
  CameraConfigBus bus{instance};
  uint32_t started=millis();
  auto result=camera_config::apply5MP(bus,sensor);
  Serial.printf("DIAG configure sensor=%02x format=%02x resolution=%02x result=%d elapsed=%u state=%02x\n",
                sensor,camera_config::Jpeg,camera_config::stillMode(sensor),int(result),
                unsigned(millis()-started),bus.read(camera_config::StateReg));
  if(result!=camera_config::Result::Ready) return fail("Camera config timeout");
  // The explicit sequence has completed. Prevent takePicture() from immediately
  // rewriting format/resolution using its cached, single-idle-sample path.
  instance->currentPixelFormat=CAM_IMAGE_PIX_FMT_JPG;
  instance->currentPictureMode=CAM_IMAGE_MODE_WQXGA2;
  return true;
}
int decodedBlock(JPEGDRAW* block) {
  for(int y=0;y<block->iHeight && block->y+y<decodeHeight;++y) {
    for(int x=0;x<block->iWidthUsed && block->x+x<decodeWidth;++x) {
      pixels[(block->y+y)*decodeWidth+block->x+x]=block->pPixels[y*block->iWidth+x];
    }
  }
  if(block->x==0) { feedWatchdog(); delay(1); }
  return 1;
}
bool decode(uint8_t* data,size_t size,bool half) {
  if(!decoder.openRAM(data,size,decodedBlock)) return fail("JPEG header invalid");
  int w=decoder.getWidth(),h=decoder.getHeight();
  Serial.printf("DIAG JPEG %dx%d bytes=%u half=%d\n",w,h,unsigned(size),half);
  bool valid = half ? photo::validOriginalDimensions(w,h) : (w==photo::Width && h==photo::Height);
  if(!valid) { decoder.close(); return fail("JPEG dimensions"); }
  decodeWidth=half ? w/2 : w; decodeHeight=half ? h/2 : h;
  decoder.setPixelType(RGB565_LITTLE_ENDIAN);
  decoder.setMaxOutputSize(8);
  bool ok=decoder.decode(0,0,half ? JPEG_SCALE_HALF : 0)==1;
  int code=decoder.getLastError();
  decoder.close();
  if(!ok) { Serial.printf("DIAG decode error=%d\n",code); return fail("JPEG decode failed"); }
  return true;
}
void hashImage(const uint8_t* data,size_t size,char* output) {
  SHA256Builder hash;
  hash.begin();
  hash.add(data,size);
  hash.calculate();
  hash.toString().toCharArray(output,65);
}
bool render() {
  show("Rendering filter",photo::name(review.selected));
  postingSize=0; // Never allow a stale JPEG to be confirmed after a failed render.
  if(!decode(original,originalSize,true)) return false;
  if(!photo::resize(pixels,decodeWidth,decodeHeight)) return fail("Resize dimensions");
  feedWatchdog();
  uint32_t filterStarted=millis();
  if(!photo::filter(pixels,review.selected,posting,PostingCapacity,filterProgress)) return fail("Filter workspace");
  Serial.printf("DIAG filter %s ms=%u\n",photo::name(review.selected),unsigned(millis()-filterStarted));
  feedWatchdog();
  JPEGENCODE job;
  if(encoder.open(posting,PostingCapacity)!=JPEGE_SUCCESS) return fail("JPEG encoder open");
  if(encoder.encodeBegin(&job,photo::Width,photo::Height,JPEGE_PIXEL_RGB565,JPEGE_SUBSAMPLE_420,JPEGE_Q_HIGH)!=JPEGE_SUCCESS) return fail("JPEG encoder start");
  for(int y=0;y<photo::Height;y+=job.cy) {
    for(int x=0;x<photo::Width;x+=job.cx) {
      if(encoder.addMCU(&job,reinterpret_cast<uint8_t*>(pixels+y*photo::Width+x),photo::Width*2)!=JPEGE_SUCCESS) return fail("JPEG encode failed");
    }
    feedWatchdog(); delay(1);
  }
  int size=encoder.close();
  if(size<=0 || size>int(PostingCapacity) || encoder.getLastError()!=JPEGE_SUCCESS) return fail("JPEG export failed");
  postingSize=size;
  if(!decode(posting,postingSize,false)) { postingSize=0; return false; }
  photo::thumbnail(pixels,preview);
  previewReady=true;
  hashImage(posting,postingSize,postingHash);
  review.rendered();
  char title[24]; snprintf(title,sizeof(title),"%s  %d/%d",photo::name(review.selected),review.selected+1,photo::FilterCount);
  show(title);
  Serial.print("REVIEW "); Serial.println(photo::name(review.selected));
  return true;
}
bool capture() {
  previewReady=false;
  originalSize=postingSize=0;
  show("Capturing 5 MP...");
  SPI.beginTransaction(SPISettings(CameraSpiHz,MSBFIRST,SPI_MODE0));
  uint8_t sensor=cameraDiagnostics("before");
  if(!isMega5MP(sensor)) {
    SPI.endTransaction(); return fail("Camera SPI/power");
  }
  if(!configureStill(sensor)) { SPI.endTransaction(); return false; }
  CamStatus status=camera->takePicture(CAM_IMAGE_MODE_WQXGA2,CAM_IMAGE_PIX_FMT_JPG);
  uint32_t size=camera->getTotalLength();
  cameraDiagnostics("after");
  Serial.printf("DIAG capture status=%d bytes=%u\n",int(status),unsigned(size));
  if(status!=CAM_ERR_SUCCESS) {
    SPI.endTransaction(); return fail("Camera capture failed");
  }
  if(!buffers::validCaptureSize(size)) {
    Serial.printf("DIAG camera length=%u capacity=%u\n",unsigned(size),unsigned(OriginalCapacity));
    SPI.endTransaction(); return fail(size>OriginalCapacity ? "Camera JPEG too large" : "Camera JPEG empty");
  }
  uint32_t offset=0;
  while(offset<size) {
    uint8_t got=camera->readBuff(original+offset,std::min<uint32_t>(240,size-offset));
    if(!got) { SPI.endTransaction(); return fail("Camera FIFO stalled"); }
    offset+=got;
    if((offset%3840)==0) { feedWatchdog(); delay(1); }
  }
  SPI.endTransaction();
  // Discard FIFO framing outside JPEG SOI/EOI markers, preserving JPEG bytes.
  uint32_t start=0;
  while(start+1<size && !(original[start]==0xff && original[start+1]==0xd8)) ++start;
  uint32_t end=size;
  while(end>start+2 && !(original[end-2]==0xff && original[end-1]==0xd9)) --end;
  if(end<=start+2) return fail("Camera JPEG missing");
  originalSize=end-start;
  memmove(original,original+start,originalSize);
  for(int i=0;i<4;++i) snprintf(captureId+i*8,9,"%08lx",static_cast<unsigned long>(esp_random()));
  hashImage(original,originalSize,originalHash);
  review.captured();
  return render();
}
void sendBytes(const uint8_t* data,size_t size) {
  size_t offset=0;
  while(offset<size) {
    offset+=Serial.write(data+offset,std::min<size_t>(4096,size-offset));
    feedWatchdog(); delay(1);
  }
}
void transfer() {
  if(portable::enabled()) {
    portable::confirm(captureId,photo::name(review.selected),original,originalSize,posting,postingSize,originalHash,postingHash);
    return;
  }
  if(!postingSize || !originalSize) { error("No rendered photo"); return; }
  show("Sending to PC...");
  Serial.printf("IOTCAM1 {\"id\":\"%s\",\"confirmed\":true,\"filter\":\"%s\",\"original_size\":%u,\"posting_size\":%u,\"original_sha256\":\"%s\",\"posting_sha256\":\"%s\"}\n",
                captureId,photo::name(review.selected),unsigned(originalSize),unsigned(postingSize),originalHash,postingHash);
  sendBytes(original,originalSize); sendBytes(posting,postingSize); Serial.write('\n'); Serial.flush();
  show("Awaiting PC receipt");
  // A fresh long press retries the same immutable ID/files until receipt.
}
void receiveStatus() {
  while(Serial.available()) {
    char c=char(Serial.read());
    if(c=='\n') {
      if(incomingOverflow) { incoming=""; incomingOverflow=false; continue; }
      if(portable::command(incoming,review.mode==Mode::Ready || review.mode==Mode::Saved || portable::pending())) { incoming=""; continue; }
      int space=incoming.indexOf(' ');
      if(space>0 && incoming.substring(space+1)==captureId) {
        String status=incoming.substring(0,space);
        if(status=="RECEIVED") { review.received(); show("Saved on PC"); }
        else if(status=="POSTED") {
          show("Posted to Instagram");
          if(strcmp(buzzedId,captureId)!=0) { portable::vibrate(); strcpy(buzzedId,captureId); }
        }
        else if(status=="FAILED") show("Post failed: see PC");
        else if(status=="PAUSED") show("Upload paused: PC");
      }
      incoming="";
    } else if(c!='\r') {
      if(incoming.length()<4096) incoming+=c;
      else incomingOverflow=true;
    }
  }
}
void setup() {
  // GPIO6 is a button-wiring junction tied externally to real GND, not an output.
  pinMode(ButtonGroundPin,INPUT);
  digitalWrite(5,LOW); pinMode(5,OUTPUT); // V919 driver's IN; never the motor winding.
  Serial.begin(921600);
  pinMode(ButtonPin,INPUT_PULLUP); syncButton();
  esp_task_wdt_config_t watchdog={.timeout_ms=15000,.idle_core_mask=0,.trigger_panic=true};
  if(esp_task_wdt_reconfigure(&watchdog)==ESP_ERR_INVALID_STATE) esp_task_wdt_init(&watchdog);
  esp_task_wdt_add(nullptr);
  Wire.begin(SdaPin,SclPin); Wire.setClock(400000);
  for(uint8_t address: {uint8_t(0x3c),uint8_t(0x3d)}) {
    Wire.beginTransmission(address);
    if(Wire.endTransmission()==0) { oledReady=oled.begin(SSD1306_SWITCHCAPVCC,address,true,false); break; }
  }
  if(!oledReady) { error("OLED not found"); return; }
  show("Starting camera...");
  if(!psramFound() || esp_psram_get_size()<8*1024*1024) { error("8MB PSRAM required"); return; }
  original=static_cast<uint8_t*>(ps_malloc(OriginalCapacity));
  posting=static_cast<uint8_t*>(ps_malloc(PostingCapacity));
  pixels=static_cast<uint16_t*>(ps_malloc(buffers::PixelBytes));
  if(!original || !posting || !pixels) { error("PSRAM allocation"); return; }
  Serial.printf("DIAG buffers original=%u posting=%u freePSRAM=%u\n",
                unsigned(OriginalCapacity),unsigned(PostingCapacity),unsigned(ESP.getFreePsram()));
  SPI.begin(SckPin,MisoPin,MosiPin,CsPin);
  camera=new Arducam_Mega(CsPin);
  // The vendor constructor leaves this flag uninitialized; capture polls consult it.
  camera->getCameraInstance()->lowPowerMode=CAM_POWER_MODE_NORMAL;
  SPI.beginTransaction(SPISettings(CameraSpiHz,MSBFIRST,SPI_MODE0));
  // Match the vendor reset/idle sequence before judging the sensor ID. Bound
  // this first wait so a disconnected/unpowered camera shows an error.
  auto* instance=camera->getCameraInstance();
  instance->arducamCameraOp->writeReg(instance,0x07,0x40);
  uint32_t resetStarted=millis();
  bool cameraIdle=false;
  while(uint32_t(millis()-resetStarted)<5000) {
    if((instance->arducamCameraOp->readReg(instance,0x44)&0x03)==0x02) {
      cameraIdle=true; break;
    }
    feedWatchdog(); delay(2);
  }
  uint8_t resetSensor=cameraDiagnostics("reset");
  if(!cameraIdle || !isMega5MP(resetSensor)) {
    SPI.endTransaction(); error("Camera SPI/power"); return;
  }
  CamStatus status=camera->begin();
  uint8_t sensor=camera->getCameraInstance()->cameraId;
  cameraDiagnostics("boot");
  Serial.printf("DIAG camera firmware date=%u/%u/%u version=%02x sdkMode5MP=%02x\n",
                unsigned(instance->verDateAndNumber[0]),unsigned(instance->verDateAndNumber[1]),
                unsigned(instance->verDateAndNumber[2]),instance->verDateAndNumber[3],CAM_IMAGE_MODE_WQXGA2);
  SPI.endTransaction();
  if(status!=CAM_ERR_SUCCESS || !isMega5MP(sensor)) {
    error("5MP Mega not found"); return;
  }
  Serial.printf("READY Mega sensor=0x%02x PSRAM=%u\n",sensor,unsigned(esp_psram_get_size()));
  hardwareReady=true;
  portable::begin(show,[] { review.received(); show("Posted to Instagram"); });
  if(portable::pending()) review.mode=Mode::AwaitReceipt;
  show(portable::pending() ? "Resuming saved upload" : "Camera ready","Press: capture\nTap: next filter\nHold 1.5s: upload");
  syncButton();
}
void loop() {
  feedWatchdog(); receiveStatus();
  if(!hardwareReady) { delay(10); return; }
  if(portable::tick(review.mode==Mode::Ready || review.mode==Mode::Saved)) syncButton();
  ButtonEvent event=button.update(digitalRead(ButtonPin)==LOW,millis());
  Action action=review.onButton(event);
  if(action==Action::Render) {
    if(!render()) review.mode=Mode::Rendering;
  } else if(action==Action::Capture) {
    if(!capture()) review.mode=Mode::Ready;
  } else if(action==Action::Confirm || action==Action::Resend) {
    transfer();
  }
  // Discard the gesture used to start a blocking operation and wait for release.
  if(action!=Action::None) syncButton();
  delay(2);
}
