#pragma once
#include "publication.h"

namespace retention {
// Only a durable, matching record of confirmed publication authorizes removal.
// Cloud hosting, HTTP acceptance, pending/failed jobs and RAM-only state do not.
inline bool posted(JsonVariantConst record,const char* expectedId) {
  return publication::id(expectedId) &&
         std::strcmp(record["id"] | "",expectedId)==0 &&
         record["confirmed"].is<bool>() && record["confirmed"].as<bool>() &&
         std::strcmp(record["state"] | "","posted")==0 &&
         record["post_id"].is<const char*>() && std::strlen(record["post_id"].as<const char*>())>0;
}

template<class Files>
bool erasePosted(Files& files,const char* expectedId,const char* receipt) {
  if(!publication::id(expectedId) || !receipt) return false;
  const std::string prefix=std::string("/")+expectedId;
  if(std::string(receipt)!="/pending.json" && std::string(receipt)!=prefix+".json") return false;
  JsonDocument durable;
  if(!files.readRecord(receipt,durable) || !posted(durable.as<JsonVariantConst>(),expectedId)) return false;
  // Leave the receipt until every image is gone. After a reset or a failed
  // remove, missing files are harmless and the posted receipt prevents reposting.
  for(const char* suffix: {".original.jpg",".posting.jpg",".original.jpg.tmp",".posting.jpg.tmp"}) {
    const std::string name=prefix+suffix;
    if(files.exists(name.c_str()) && !files.remove(name.c_str())) return false;
  }
  return files.remove(receipt);
}
} // namespace retention
