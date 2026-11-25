#pragma once
#include <stdint.h>

namespace camera_config {
constexpr uint8_t FormatReg=0x20, ResolutionReg=0x21, StateReg=0x44;
constexpr uint8_t Jpeg=0x01;
// SDK 3.0 uses 0x0d for sensor 0x85, 0x09 for legacy 5 MP sensors.
inline uint8_t stillMode(uint8_t sensor) {
  return sensor==0x85 ? 0x0d : (sensor==0x81 || sensor==0x83) ? 0x09 : 0xff;
}
enum class Result { Ready, UnsupportedSensor, BusyBefore, FormatTimeout, ResolutionTimeout };
// Prototype guards, not vendor timing guarantees. A single idle sample can
// precede a command's busy transition; require a settling delay and stable idle.
constexpr uint32_t CommandGuardMs=10, StableIdleMs=20, TimeoutMs=3000;
template<class Bus> bool waitIdle(Bus& bus) {
  const uint32_t start=bus.now();
  uint32_t idleSince=start;
  bool idle=false;
  while(uint32_t(bus.now()-start)<TimeoutMs) {
    if((bus.read(StateReg)&0x03)==0x02) {
      if(!idle) { idleSince=bus.now(); idle=true; }
      if(uint32_t(bus.now()-idleSince)>=StableIdleMs) return true;
    } else idle=false;
    bus.pause(2);
  }
  return false;
}
template<class Bus> Result apply5MP(Bus& bus,uint8_t sensor) {
  const uint8_t mode=stillMode(sensor);
  if(mode==0xff) return Result::UnsupportedSensor;
  if(!waitIdle(bus)) return Result::BusyBefore;
  // Reapply both commands on every capture. Cached SDK fields cannot prove
  // that the camera accepted a previous write or retained it through a reset.
  bus.write(FormatReg,Jpeg);
  bus.pause(CommandGuardMs);
  if(!waitIdle(bus)) return Result::FormatTimeout;
  bus.write(ResolutionReg,mode);
  bus.pause(CommandGuardMs);
  if(!waitIdle(bus)) return Result::ResolutionTimeout;
  return Result::Ready;
}
}
