#pragma once
#include <ArduinoJson.h>
#include <cstring>
#include <string>

namespace publication {
enum class Result { Pending, Posted, Failed };
inline Result result(JsonVariantConst body) {
  JsonVariantConst post=body["post"].is<JsonObjectConst>() ? body["post"] : body;
  const char* status=post["status"] | "pending";
  if(std::strcmp(status,"failed")==0 || std::strcmp(status,"partial")==0) return Result::Failed;
  JsonVariantConst target;
  unsigned count=0;
  for(JsonVariantConst p:post["platforms"].as<JsonArrayConst>()) {
    if(std::strcmp(p["platform"] | "", "instagram")==0) { target=p; ++count; }
  }
  if(count!=1) return Result::Pending;
  const char* state=target["status"] | "pending";
  // A generic HTTP 200/202 or overall status alone is never publication proof.
  if(std::strcmp(state,"failed")==0 || std::strcmp(status,"failed")==0 ||
     std::strcmp(status,"partial")==0 || (target["success"].is<bool>() && !target["success"].as<bool>()))
    return Result::Failed;
  if(std::strcmp(status,"published")==0 && (std::strcmp(state,"published")==0 ||
     (target["success"].is<bool>() && target["success"].as<bool>()))) return Result::Posted;
  return Result::Pending;
}
inline bool id(const char* value) {
  if(!value || std::strlen(value)!=32) return false;
  for(unsigned i=0;i<32;++i) if(!((value[i]>='0' && value[i]<='9') || (value[i]>='a' && value[i]<='f'))) return false;
  return true;
}
inline void payload(JsonDocument& doc,const char* id,const char* account,const char* url) {
  doc.clear(); doc["content"]=""; doc["publishNow"]=true;
  doc["idempotencyKey"]=std::string("iotcam-")+id;
  auto platform=doc["platforms"].to<JsonArray>().add<JsonObject>();
  platform["platform"]="instagram"; platform["accountId"]=account;
  auto image=doc["mediaItems"].to<JsonArray>().add<JsonObject>();
  image["type"]="image"; image["url"]=url;
}
}
