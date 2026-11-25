#include <cassert>
#include <string>
#include "../firmware/iotcam/publication.h"
using publication::Result;
int main() {
  JsonDocument d;
  assert(publication::result(d)==Result::Pending);
  auto check=[&](const char* json,Result expected) { assert(!deserializeJson(d,json)); assert(publication::result(d)==expected); };
  check(R"({"status":"published"})",Result::Pending);
  check(R"({"status":"failed"})",Result::Failed);
  check(R"({"status":"publishing","platforms":[{"platform":"instagram","status":"pending"}]})",Result::Pending);
  check(R"({"status":"published","platforms":[{"platform":"instagram","status":"published"}]})",Result::Posted);
  check(R"({"post":{"status":"published","platforms":[{"platform":"instagram","success":true}]}})",Result::Posted);
  check(R"({"status":"published","platforms":[{"platform":"instagram","success":false}]})",Result::Failed);
  check(R"({"status":"partial","platforms":[{"platform":"instagram","success":true}]})",Result::Failed);
  check(R"({"status":"published","platforms":[{"platform":"instagram","success":true},{"platform":"instagram","success":false}]})",Result::Pending);
  const char* id="0123456789abcdef0123456789abcdef";
  assert(publication::id(id)); assert(!publication::id("../pending")); assert(!publication::id("0123456789ABCDEF0123456789ABCDEF"));
  publication::payload(d,id,"account-1","https://example.test/photo.jpg");
  std::string first; serializeJson(d,first);
  publication::payload(d,id,"account-1","https://example.test/photo.jpg");
  std::string retry; serializeJson(d,retry);
  assert(first==retry);
  assert(d["idempotencyKey"]==std::string("iotcam-")+id);
  assert(d["platforms"][0]["accountId"]=="account-1");
  assert(d["publishNow"]==true);
  assert(d["mediaItems"][0]["url"]=="https://example.test/photo.jpg");
  puts("Publication confirmation and stable retry payload checks passed.");
}
