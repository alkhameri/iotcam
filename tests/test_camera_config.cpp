#include <cassert>
#include <cstdio>
#include <vector>
#include "../firmware/iotcam/camera_config.h"
#include "../firmware/iotcam/photo.h"

struct Bus {
  uint32_t time=0,commandAt=0;
  int busyStage=0; // 1: initially busy, 2: format busy forever, 3: resolution busy forever.
  struct Write { uint32_t at; uint8_t reg,value; };
  std::vector<Write> writes;
  uint32_t now() { return time; }
  void pause(uint32_t ms) { time+=ms; }
  uint8_t read(uint8_t reg) {
    assert(reg==camera_config::StateReg);
    if(writes.empty()) return busyStage==1 ? 0 : 0x22;
    uint32_t elapsed=time-commandAt;
    // The device initially still reports idle, then starts processing later.
    if(elapsed<18) return 0x22;
    if((writes.back().reg==0x20 && busyStage==2) ||
       (writes.back().reg==0x21 && busyStage==3)) return 0;
    return elapsed<70 ? 0 : 0x22;
  }
  void write(uint8_t reg,uint8_t value) {
    assert((read(camera_config::StateReg)&3)==2); // No command sent during busy.
    if(!writes.empty()) assert(uint32_t(time-commandAt)>=90); // Processing plus stable idle.
    commandAt=time; writes.push_back({time,reg,value});
  }
};

int main() {
  using namespace camera_config;
  for(uint8_t sensor:{0x81,0x83,0x85}) {
    Bus bus;
    assert(apply5MP(bus,sensor)==Result::Ready);
    assert(bus.writes.size()==2);
    assert(bus.writes[0].reg==0x20 && bus.writes[0].value==1);
    assert(bus.writes[1].reg==0x21 && bus.writes[1].value==(sensor==0x85 ? 0x0d : 0x09));
    assert(uint32_t(bus.time-bus.commandAt)>=90);
    assert(apply5MP(bus,sensor)==Result::Ready);
    assert(bus.writes.size()==4); // Repeated capture reasserts the configuration.
  }
  for(int phase=1;phase<=3;++phase) {
    Bus bus;bus.busyStage=phase;
    assert(apply5MP(bus,0x85)==(phase==1 ? Result::BusyBefore : phase==2 ? Result::FormatTimeout : Result::ResolutionTimeout));
    assert(bus.writes.size()==size_t(phase-1));
    assert(bus.time<4000); // A disconnected/stuck device has a bounded exit.
  }
  Bus wrong;
  assert(apply5MP(wrong,0x87)==Result::UnsupportedSensor);
  assert(wrong.writes.empty());
  Bus rollover;rollover.time=0xfffffff0;
  assert(apply5MP(rollover,0x85)==Result::Ready);
  assert(photo::validOriginalDimensions(2592,1944));
  assert(photo::validOriginalDimensions(2592,1936));
  assert(!photo::validOriginalDimensions(1600,1200));
  assert(!photo::validOriginalDimensions(1944,2592));
  puts("Camera delayed-busy, repeated configuration, timeout, mode mapping and 5 MP guard checks passed.");
}
