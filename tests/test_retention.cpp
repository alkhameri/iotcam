#include <cassert>
#include <cstdio>
#include <map>
#include <string>
#include <vector>
#include "../firmware/iotcam/retention.h"

static const char* Id="0123456789abcdef0123456789abcdef";
static const char* Other="aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa";
static const std::string Prefix=std::string("/")+Id;
struct Files {
  std::map<std::string,std::string> data;
  std::vector<std::string> removed;
  int failAt=-1, calls=0;
  bool readRecord(const char* path,JsonDocument& record) {
    auto it=data.find(path);
    return it!=data.end() && !deserializeJson(record,it->second);
  }
  bool exists(const char* path) { return data.count(path)!=0; }
  bool remove(const char* path) {
    if(calls++==failAt) return false;
    if(!data.erase(path)) return false;
    removed.push_back(path); return true;
  }
};
static std::string record(const char* state="posted",bool confirmed=true,const char* id=Id,const char* postId="provider-post-1") {
  JsonDocument d; d["id"]=id; d["confirmed"]=confirmed; d["state"]=state; d["post_id"]=postId;
  std::string text; serializeJson(d,text); return text;
}
static Files fixture(const std::string& receipt) {
  Files f;
  f.data[receipt]=record();
  for(const char* suffix: {".original.jpg",".posting.jpg",".original.jpg.tmp",".posting.jpg.tmp"}) f.data[Prefix+suffix]="photo";
  f.data[std::string("/")+Other+".original.jpg"]="unposted original";
  f.data[std::string("/")+Other+".json"]=record("pending",true,Other);
  f.data["/unrecorded.jpg"]="unclassified photo";
  return f;
}
int main() {
  for(const std::string receipt: {std::string("/pending.json"),Prefix+".json"}) {
    for(const char* state: {"queued","pending","publishing","failed","partial","uploaded"}) {
      auto f=fixture(receipt); f.data[receipt]=record(state);
      auto before=f.data;
      assert(!retention::erasePosted(f,Id,receipt.c_str()));
      assert(f.data==before && f.removed.empty());
    }
    for(const std::string bad: {std::string("{broken"),record("posted",false),record("posted",true,Other),record("posted",true,Id,"")}) {
      auto f=fixture(receipt); f.data[receipt]=bad; auto before=f.data;
      assert(!retention::erasePosted(f,Id,receipt.c_str()));
      assert(f.data==before && f.removed.empty());
    }
    // A failed durable status write leaves the receipt pending even if RAM says
    // posted. The cleanup function must re-read storage, not trust that RAM copy.
    auto failedWrite=fixture(receipt); failedWrite.data[receipt]=record("pending");
    JsonDocument ram; assert(!deserializeJson(ram,record()));
    assert(retention::posted(ram.as<JsonVariantConst>(),Id));
    auto unchanged=failedWrite.data;
    assert(!retention::erasePosted(failedWrite,Id,receipt.c_str()));
    assert(failedWrite.data==unchanged);

    // Interrupt/fail at each unlink, including removal of the receipt itself.
    // Simulate a restart using only the surviving disk contents, then resume.
    for(int fail=0;fail<5;++fail) {
      auto f=fixture(receipt); f.failAt=fail;
      assert(!retention::erasePosted(f,Id,receipt.c_str()));
      assert(f.data.count(receipt)==1);
      Files rebooted; rebooted.data=f.data;
      assert(retention::erasePosted(rebooted,Id,receipt.c_str()));
      assert(rebooted.removed.back()==receipt);
      assert(rebooted.data.size()==3); // The other pending capture and unknown file survived.
      assert(rebooted.data.at(std::string("/")+Other+".original.jpg")=="unposted original");
      assert(rebooted.data.at("/unrecorded.jpg")=="unclassified photo");
      for(const auto& file:rebooted.data) assert(file.first.find(Id)==std::string::npos);
    }
    auto f=fixture(receipt);
    assert(retention::erasePosted(f,Id,receipt.c_str()));
    assert(f.removed.back()==receipt);
    auto after=f.data;
    assert(!retention::erasePosted(f,Id,receipt.c_str())); // No durable proof left; do nothing.
    assert(f.data==after);
  }
  auto f=fixture("/pending.json"); auto before=f.data;
  for(const char* badId: {"../pending", "0123456789ABCDEF0123456789ABCDEF", "", Other})
    assert(!retention::erasePosted(f,badId,"/pending.json"));
  assert(!retention::erasePosted(f,Id,"/unrelated.json"));
  assert(f.data==before);
  puts("Posted-only deletion, durable proof, interrupted cleanup, receipt ordering and pending-photo protection passed.");
}
