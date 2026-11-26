#include "portable.h"
#include "publication.h"
#include "retention.h"
#include <WiFi.h>
#include <NetworkClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <WebServer.h>
#include <SHA2Builder.h>
#include <SHA1Builder.h>
#include <base64.h>
#include <esp_partition.h>
#include <esp_task_wdt.h>
#include <time.h>

namespace portable {
static constexpr int MotorPin=5;
static Display display;
static void(*onPosted)();
static JsonDocument cfg,job;
static bool configured=false,storage=false,checkRequested=true,webStarted=false;
static uint32_t nextTry=0,nextReconnect=0,nextCleanup=0;
static bool cleanupNeeded=false,notifyPosted=false;
static String csrf;
static WebServer web(80);

static void feed() { esp_task_wdt_reset(); delay(1); }
static void message(const char* title,const char* detail=nullptr) {
  Serial.printf("NET %s%s%s\n",title,detail ? ": " : "",detail ? detail : "");
  if(display) display(title,detail);
}
static String value(const char* key) { return cfg[key].as<String>(); }
bool enabled() { return configured; }
bool pending() { return !job.isNull() && job["id"].is<const char*>(); }
void vibrate() {
  if(configured && cfg["haptic"].is<bool>() && !cfg["haptic"].as<bool>()) return;
  for(int i=0;i<2;++i) {
    digitalWrite(MotorPin,HIGH); delay(120); digitalWrite(MotorPin,LOW); delay(120); feed();
  }
}
static bool validConfig(JsonVariantConst c) {
  for(const char* key:{"ssid","password","ppkey","account","cloud","cloudkey","secret","localpass"}) {
    const char* text=c[key] | "";
    size_t n=strlen(text);
    if(!n || n>256 || strchr(text,'\n') || strchr(text,'\r') || !strcmp(text,"replace_locally")) return false;
  }
  if(strlen(c["ssid"])>32 || strlen(c["password"])<8 || strlen(c["password"])>63 || strlen(c["localpass"])<12) return false;
  for(const char* key:{"cloud","account"}) {
    const char* p=c[key];
    for(;*p;++p) if(!isalnum(static_cast<unsigned char>(*p)) && *p!='_' && *p!='-') return false;
  }
  return true;
}
static String path(const char* kind) { return String("/")+job["id"].as<const char*>()+kind; }
static bool atomicJson(const char* name,JsonDocument& doc) {
  String temp=String(name)+".tmp";
  File f=LittleFS.open(temp,"w");
  if(!f) return false;
  size_t size=serializeJson(doc,f); f.flush(); bool ok=size==measureJson(doc) && f.size()==size; f.close();
  return ok && LittleFS.rename(temp,name);
}
static bool saveJob() {
  if(atomicJson("/pending.json",job)) return true;
  // Never proceed to another external effect after a failed durable update.
  job["paused"]=true; message("Queue save failed","Hold to retry"); return false;
}
static bool mountStorage() {
  if(LittleFS.begin(false,"/littlefs",6,"ffat")) return true;
  // Only initialize a wholly erased partition. Never auto-format corrupt/private data.
  const esp_partition_t* p=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_FAT,"ffat");
  if(!p || p->address!=0x610000 || p->size!=0x9e0000) return false;
  uint8_t block[4096];
  for(size_t offset=0;offset<p->size;offset+=sizeof(block)) {
    if(esp_partition_read(p,offset,block,sizeof(block))!=ESP_OK) return false;
    for(uint8_t b:block) if(b!=0xff) return false;
    feed();
  }
  return LittleFS.format() && LittleFS.begin(false,"/littlefs",6,"ffat");
}
static String fileHash(const String& name,size_t expected) {
  File file=LittleFS.open(name,"r");
  if(!file || file.size()!=expected) return "";
  SHA256Builder sha; sha.begin(); uint8_t block[4096];
  while(file.available()) {
    size_t n=file.read(block,sizeof(block)); if(!n) return "";
    sha.add(block,n); feed();
  }
  file.close(); sha.calculate(); return sha.toString();
}
static bool saveImage(const String& name,const uint8_t* bytes,size_t size,const char* hash) {
  // An existing capture ID is immutable, even after an interrupted save.
  if(LittleFS.exists(name)) return fileHash(name,size)==hash;
  String temp=name+".tmp";
  File f=LittleFS.open(temp,"w"); if(!f) return false;
  for(size_t pos=0;pos<size;) {
    size_t n=std::min<size_t>(4096,size-pos);
    if(f.write(bytes+pos,n)!=n) { f.close(); return false; }
    pos+=n; feed();
  }
  f.flush(); f.close();
  return fileHash(temp,size)==hash && LittleFS.rename(temp,name);
}
struct RetentionFiles {
  bool readRecord(const char* name,JsonDocument& record) {
    File f=LittleFS.open(name,"r");
    bool ok=f && !deserializeJson(record,f); f.close(); return ok;
  }
  bool exists(const char* name) { return LittleFS.exists(name); }
  bool remove(const char* name) { bool ok=LittleFS.remove(name); feed(); return ok; }
};
static String rootedName(const File& file) {
  String name=file.name(); return name.startsWith("/") ? name : "/"+name;
}
static void cleanupPostedArchives() {
  if(!storage) return;
  RetentionFiles files; unsigned removed=0;
  size_t before=LittleFS.usedBytes();
  cleanupNeeded=false;
  for(;;) {
    String candidate,id;
    // Close the directory before mutation, then restart iteration. Never erase
    // unrecorded JPEGs, mismatched receipts, or the current pending capture.
    {
      File dir=LittleFS.open("/");
      if(!dir) { cleanupNeeded=true; break; }
      File f=dir.openNextFile();
      while(f) {
        String name=rootedName(f);
        if(name.length()==38 && name.endsWith(".json")) {
          String possibleId=name.substring(1,33);
          JsonDocument record;
          if((!pending() || possibleId!=job["id"].as<String>()) &&
             !deserializeJson(record,f) && retention::posted(record.as<JsonVariantConst>(),possibleId.c_str())) {
            candidate=name; id=possibleId;
          }
        }
        f.close();
        if(!candidate.isEmpty()) break;
        f=dir.openNextFile(); feed();
      }
      dir.close();
    }
    if(candidate.isEmpty()) break;
    if(!retention::erasePosted(files,id.c_str(),candidate.c_str())) { cleanupNeeded=true; break; }
    ++removed;
  }
  size_t after=LittleFS.usedBytes();
  if(removed || cleanupNeeded)
    Serial.printf("NET posted cleanup removed=%u freed=%u free=%u retry=%d\n",removed,
                  unsigned(before>after ? before-after : 0),unsigned(LittleFS.totalBytes()-after),cleanupNeeded);
  nextCleanup=millis()+30000;
}
static bool finishPosted() {
  RetentionFiles files; JsonDocument durable;
  String id=job["id"] | "";
  if(!retention::posted(job.as<JsonVariantConst>(),id.c_str())) {
    job["paused"]=true; nextTry=millis()+30000; message("Cleanup record invalid","Photo kept"); return false;
  }
  // A save failure can leave state=posted in RAM only. Retry that durable write
  // before deleting anything; on reboot a valid posted receipt needs no rewrite.
  if(!files.readRecord("/pending.json",durable) || !retention::posted(durable.as<JsonVariantConst>(),id.c_str())) {
    if(!saveJob()) { nextTry=millis()+30000; return false; }
  }
  if(!retention::erasePosted(files,id.c_str(),"/pending.json")) {
    message("Posted to Instagram","Cleanup retrying"); nextTry=millis()+30000; return false;
  }
  job.clear(); message("Posted to Instagram");
  Serial.printf("NET posted photo removed; free=%u bytes\n",unsigned(LittleFS.totalBytes()-LittleFS.usedBytes()));
  if(notifyPosted) vibrate();
  notifyPosted=false;
  if(onPosted) onPosted();
  return true;
}
static bool authorize() {
  if(web.authenticate("camera",value("localpass").c_str())) return true;
  web.requestAuthentication(); return false;
}
static bool safeFile(const String& name) {
  if(name.length()<34 || name[0]!='/') return false;
  if(!publication::id(name.substring(1,33).c_str())) return false;
  return name.substring(33)==".original.jpg" || name.substring(33)==".posting.jpg" || name.substring(33)==".json";
}
static void startWeb() {
  // Local hotspot access only, authenticated; no service keys are exposed.
  csrf=String(esp_random(),HEX)+String(esp_random(),HEX);
  web.on("/",HTTP_GET,[] {
    if(!authorize()) return;
    String html="<!doctype html><meta name='viewport' content='width=device-width'><title>Camera photos</title><h1>Camera photos</h1><p>Photos awaiting publication stay saved here. After Instagram confirms publication, the camera automatically deletes its original and posting copy.</p><ul>";
    File dir=LittleFS.open("/"); File f=dir.openNextFile();
    while(f) {
      String name=rootedName(f);
      if(safeFile(name) && name.endsWith(".jpg")) html+="<li><a href='/download?file="+name+"'>"+name.substring(1)+"</a></li>";
      if(safeFile(name) && name.endsWith(".json")) {
        String id=name.substring(1,33);
        html+="<li><form method='post' action='/remove'><input type='hidden' name='id' value='"+id+"'><input type='hidden' name='csrf' value='"+csrf+"'><button>Remove posted capture "+id+"</button></form></li>";
      }
      f=dir.openNextFile();
    }
    html+="</ul><p>Free storage: "+String(LittleFS.totalBytes()-LittleFS.usedBytes())+" bytes</p>";
    web.sendHeader("Cache-Control","no-store"); web.send(200,"text/html",html);
  });
  web.on("/download",HTTP_GET,[] {
    if(!authorize()) return;
    String name=web.arg("file");
    if(!safeFile(name) || !name.endsWith(".jpg")) { web.send(400); return; }
    File f=LittleFS.open(name,"r"); if(!f) { web.send(404); return; }
    web.sendHeader("Cache-Control","no-store");
    web.sendHeader("Content-Disposition","attachment; filename=\""+name.substring(1)+"\"");
    web.streamFile(f,"image/jpeg"); f.close(); feed();
  });
  web.on("/remove",HTTP_POST,[] {
    if(!authorize()) return;
    String id=web.arg("id");
    if(web.arg("csrf")!=csrf || !publication::id(id.c_str()) || (pending() && id==job["id"].as<String>())) { web.send(403); return; }
    String prefix="/"+id;
    RetentionFiles files; JsonDocument record;
    if(!files.readRecord((prefix+".json").c_str(),record) || !retention::posted(record.as<JsonVariantConst>(),id.c_str())) {
      web.send(409,"text/plain","Only confirmed posted captures can be removed."); return;
    }
    if(!retention::erasePosted(files,id.c_str(),(prefix+".json").c_str())) {
      cleanupNeeded=true; nextCleanup=millis()+30000;
      web.send(500,"text/plain","Cleanup incomplete; it will be retried."); return;
    }
    web.sendHeader("Location","/"); web.send(303);
  });
  web.begin(); webStarted=true;
}
void begin(Display screen,void(*posted)()) {
  display=screen; onPosted=posted;
  digitalWrite(MotorPin,LOW); pinMode(MotorPin,OUTPUT);
  Preferences prefs; if(!prefs.begin("iotcam",true)) return;
  String data=prefs.getString("config",""); prefs.end();
  if(deserializeJson(cfg,data) || !validConfig(cfg.as<JsonVariantConst>())) { cfg.clear(); return; }
  configured=true;
  storage=mountStorage();
  if(storage && LittleFS.exists("/pending.json")) {
    File f=LittleFS.open("/pending.json","r");
    if(deserializeJson(job,f) || !publication::id(job["id"] | "")) { storage=false; job.clear(); }
    f.close();
  }
  if(!storage) message("Storage unavailable","No automatic erase");
  else {
    cleanupPostedArchives();
    Serial.printf("NET flash storage ready; free=%u bytes\n",unsigned(LittleFS.totalBytes()-LittleFS.usedBytes()));
  }
  WiFi.onEvent([](WiFiEvent_t event,WiFiEventInfo_t info) {
    if(event==ARDUINO_EVENT_WIFI_STA_DISCONNECTED)
      Serial.printf("NET WiFi disconnected; reason=%u\n",unsigned(info.wifi_sta_disconnected.reason));
  });
  WiFi.persistent(false); WiFi.mode(WIFI_STA); WiFi.setHostname("iotcam");
  WiFi.begin(value("ssid").c_str(),value("password").c_str());
  configTime(0,0,"time.cloudflare.com","pool.ntp.org");
  nextReconnect=millis()+30000;
  Serial.println("NET standalone enabled; service credentials not logged");
}
bool command(const String& line,bool mayProvision) {
  if(line=="NETSTATUS") {
    Serial.printf("NET status configured=%d wifi=%d storage=%d pending=%d clock=%d heap=%u\n",configured,int(WiFi.status()),storage,pending(),time(nullptr)>=1700000000,unsigned(ESP.getFreeHeap()));
    if(WiFi.status()==WL_CONNECTED) Serial.printf("NET address=%s RSSI=%d\n",WiFi.localIP().toString().c_str(),WiFi.RSSI());
    if(storage) Serial.printf("NET storage used=%u total=%u free=%u cleanup=%d\n",unsigned(LittleFS.usedBytes()),
                              unsigned(LittleFS.totalBytes()),unsigned(LittleFS.totalBytes()-LittleFS.usedBytes()),cleanupNeeded);
    return true;
  }
  if(line=="NETCHECK") { checkRequested=true; nextTry=0; return true; }
  if(line=="HAPTIC_TEST") { Serial.println("NET motor test (not a post)"); vibrate(); return true; }
  if(!line.startsWith("CONFIG ")) return false;
  JsonDocument incoming;
  if(!mayProvision || deserializeJson(incoming,line.substring(7)) || !validConfig(incoming.as<JsonVariantConst>())) {
    Serial.println("CONFIG REJECTED invalid settings or busy"); return true;
  }
  if(pending() && (incoming["account"]!=job["account"] || incoming["cloud"]!=job["cloud"])) {
    Serial.println("CONFIG REJECTED pending account mismatch"); return true;
  }
  String encoded; serializeJson(incoming,encoded);
  Preferences prefs;
  if(!prefs.begin("iotcam",false)) { Serial.println("CONFIG REJECTED storage"); return true; }
  size_t n=prefs.putString("config",encoded); prefs.end();
  if(n!=encoded.length()) { Serial.println("CONFIG REJECTED storage"); return true; }
  Serial.println("CONFIG SAVED"); Serial.flush(); delay(100); ESP.restart(); return true;
}
bool confirm(const char* id,const char* filter,const uint8_t* original,size_t originalSize,
             const uint8_t* posting,size_t postingSize,const char* originalHash,const char* postingHash) {
  if(pending()) {
    // A retry never makes a new job or changes a submitted payload.
    job["paused"]=false; if(!saveJob()) return false; nextTry=0; return true;
  }
  if(!storage || !publication::id(id) || !originalSize || !postingSize) { message("Cannot queue photo","Storage unavailable"); return false; }
  cleanupPostedArchives();
  String prefix=String("/")+id;
  size_t needed=65536;
  if(!LittleFS.exists(prefix+".original.jpg")) needed+=originalSize;
  if(!LittleFS.exists(prefix+".posting.jpg")) needed+=postingSize;
  if(LittleFS.totalBytes()-LittleFS.usedBytes()<needed) {
    message("Storage full","Unposted photos kept"); return false;
  }
  if(LittleFS.exists(prefix+".json")) { message("Capture ID exists"); return false; }
  message("Saving confirmed photo");
  if(!saveImage(prefix+".original.jpg",original,originalSize,originalHash) || !saveImage(prefix+".posting.jpg",posting,postingSize,postingHash)) {
    message("Photo save failed","Hold to retry"); return false;
  }
  job.clear(); job["id"]=id; job["filter"]=filter; job["confirmed"]=true;
  job["account"]=value("account"); job["cloud"]=value("cloud");
  job["original_size"]=originalSize; job["posting_size"]=postingSize;
  job["original_sha256"]=originalHash; job["posting_sha256"]=postingHash; job["state"]="queued";
  if(!saveJob()) { job.clear(); message("Queue save failed","Hold to retry"); return false; }
  nextTry=0; message("Photo saved","Waiting for hotspot"); return true;
}

struct WatchdogWindow {
  WatchdogWindow() { esp_task_wdt_config_t c={.timeout_ms=120000,.idle_core_mask=0,.trigger_panic=true}; esp_task_wdt_reconfigure(&c); feed(); }
  ~WatchdogWindow() { feed(); esp_task_wdt_config_t c={.timeout_ms=15000,.idle_core_mask=0,.trigger_panic=true}; esp_task_wdt_reconfigure(&c); }
};
// Multipart streaming keeps the original/render buffers untouched and bounds RAM use.
class Multipart : public Stream {
  String before,after; File file; size_t position=0,total=0,photoSize=0;
public:
  Multipart(String head,File image,String tail):before(head),after(tail),file(image) { photoSize=file.size(); total=before.length()+photoSize+after.length(); }
  int available() override { return int(total-position); }
  int peek() override { return -1; }
  int read() override { char c; return readBytes(&c,1)==1 ? uint8_t(c) : -1; }
  size_t write(uint8_t) override { return 0; }
  size_t readBytes(char* out,size_t length) override {
    size_t read=0;
    while(read<length && position<total) {
      size_t n;
      if(position<before.length()) {
        n=std::min(length-read,before.length()-position); memcpy(out+read,before.c_str()+position,n);
      } else if(position<before.length()+photoSize) {
        n=file.read(reinterpret_cast<uint8_t*>(out+read),std::min(length-read,before.length()+photoSize-position));
        if(!n) break;
      } else {
        size_t offset=position-before.length()-photoSize;
        n=std::min(length-read,after.length()-offset); memcpy(out+read,after.c_str()+offset,n);
      }
      position+=n; read+=n;
    }
    feed(); return read;
  }
};
static int request(const String& url,JsonDocument& response,const String* payload=nullptr,Stream* stream=nullptr,size_t size=0,const String& contentType="application/json",bool cloudAuth=false) {
  WatchdogWindow watchdog;
  NetworkClientSecure tls; tls.useBuiltinCACertBundle(); tls.setHandshakeTimeout(10);
  HTTPClient http; http.setConnectTimeout(10000); http.setTimeout(20000); http.setReuse(false); http.useHTTP10(true);
  http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
  if(!http.begin(tls,url)) return -1;
  if(url.startsWith("https://api.postpeer.dev/v1/")) http.addHeader("x-access-key",value("ppkey"));
  if(cloudAuth) http.setAuthorization(value("cloudkey").c_str(),value("secret").c_str());
  if(payload || stream) http.addHeader("Content-Type",contentType);
  int code=stream ? http.sendRequest("POST",stream,size) : payload ? http.POST(*payload) : http.GET();
  if(code>0 && http.getSize()<=24576) {
    // HTTP/1.0 avoids chunk framing; cap response storage even without Content-Length.
    String body; uint32_t started=millis(); int expected=http.getSize();
    auto* input=http.getStreamPtr();
    while(body.length()<24576 && uint32_t(millis()-started)<20000 && (http.connected() || input->available())) {
      while(input->available() && body.length()<24576) body+=char(input->read());
      if(expected>=0 && body.length()>=size_t(expected)) break;
      feed();
    }
    if(deserializeJson(response,body)) code=-2;
  } else if(code>0) code=-2;
  http.end(); return code;
}
static bool successful(int code) { return code>=200 && code<300; }
static void serviceFailure(const char* name,int code) {
  char detail[50]; snprintf(detail,sizeof(detail),"%s HTTP %d",name,code); message("Upload waiting",detail);
  if(pending() && (code==400 || code==401 || code==402 || code==403 || code==404 || code==413 || code==422)) {
    job["paused"]=true; saveJob(); message("Upload paused",detail);
  }
  nextTry=millis()+30000;
}
static String cloudBase() { return "https://api.cloudinary.com/v1_1/"+value("cloud"); }
static void checkServices() {
  checkRequested=false; JsonDocument response;
  int code=request("https://api.postpeer.dev/v1/health/auth",response);
  if(!successful(code)) { serviceFailure("PostPeer",code); return; }
  response.clear(); code=request("https://api.postpeer.dev/v1/connect/integrations",response);
  bool found=false;
  if(successful(code)) for(JsonVariant p:response["integrations"].as<JsonArray>())
    if(p["id"].as<String>()==value("account") && p["platform"]=="instagram") found=true;
  if(!successful(code) || !found) { serviceFailure("Account",code); return; }
  response.clear(); code=request(cloudBase()+"/ping",response,nullptr,nullptr,0,"",true);
  if(!successful(code) || response["status"]!="ok") { serviceFailure("Cloudinary",code); return; }
  message("WiFi/API ready",WiFi.localIP().toString().c_str());
}
static bool upload() {
  if(fileHash(path(".posting.jpg"),job["posting_size"])!=job["posting_sha256"].as<String>() ||
     fileHash(path(".original.jpg"),job["original_size"])!=job["original_sha256"].as<String>()) {
    job["paused"]=true; saveJob(); message("Saved photo corrupt","Upload stopped"); return false;
  }
  String stamp=String(static_cast<unsigned long>(time(nullptr)));
  String publicId="iotcam/"+job["id"].as<String>();
  String signedText="overwrite=false&public_id="+publicId+"&timestamp="+stamp+value("secret");
  SHA1Builder sha; sha.begin(); sha.add(signedText); sha.calculate(); String signature=sha.toString();
  const String boundary="iotcam-"+job["id"].as<String>();
  String head;
  auto field=[&](const char* name,const String& text) { head+="--"+boundary+"\r\nContent-Disposition: form-data; name=\""+name+"\"\r\n\r\n"+text+"\r\n"; };
  field("overwrite","false"); field("public_id",publicId); field("timestamp",stamp); field("signature",signature); field("api_key",value("cloudkey"));
  head+="--"+boundary+"\r\nContent-Disposition: form-data; name=\"file\"; filename=\"photo.jpg\"\r\nContent-Type: image/jpeg\r\n\r\n";
  File f=LittleFS.open(path(".posting.jpg"),"r");
  Multipart stream(head,f,"\r\n--"+boundary+"--\r\n"); JsonDocument response;
  message("Uploading photo...");
  int code=request(cloudBase()+"/image/upload",response,nullptr,&stream,stream.available(),"multipart/form-data; boundary="+boundary); f.close();
  String url=response["secure_url"] | "";
  if(!successful(code) || !url.startsWith("https://res.cloudinary.com/"+value("cloud")+"/")) { serviceFailure("Cloudinary",code); return false; }
  job["url"]=url; return saveJob();
}
static void processJob() {
  if(job["confirmed"]!=true || job["account"].as<String>()!=value("account") || job["cloud"].as<String>()!=value("cloud")) {
    job["paused"]=true; saveJob(); message("Queue account mismatch"); return;
  }
  if(job["state"]=="posted") {
    finishPosted();
    return;
  }
  if(!job["url"].is<const char*>()) { if(!upload()) { nextTry=millis()+30000; return; } nextTry=millis()+1000; return; }
  JsonDocument response; int code;
  String postId=job["post_id"] | "";
  if(postId.isEmpty()) {
    JsonDocument payload;
    publication::payload(payload,job["id"],job["account"],job["url"]);
    String body; serializeJson(payload,body);
    // Persist the exact request before the first attempt; retries reuse it.
    if(!job["payload"].is<const char*>()) { job["payload"]=body; if(!saveJob()) { message("Queue save failed"); return; } }
    body=job["payload"].as<String>(); message("Submitting post...");
    code=request("https://api.postpeer.dev/v1/posts",response,&body);
  } else { message("Checking Instagram..."); code=request("https://api.postpeer.dev/v1/posts/"+postId,response); }
  if(!successful(code)) { serviceFailure("PostPeer",code); return; }
  JsonVariantConst post=response["post"].is<JsonObject>() ? response["post"].as<JsonVariantConst>() : response.as<JsonVariantConst>();
  String returnedId=post["postId"] | "";
  if(!returnedId.isEmpty()) job["post_id"]=returnedId;
  if(!job["post_id"].is<const char*>()) { serviceFailure("PostPeer",-2); return; }
  auto result=publication::result(response.as<JsonVariantConst>());
  if(result==publication::Result::Posted) { job["state"]="posted"; notifyPosted=true; }
  else if(result==publication::Result::Failed) { job["state"]="failed"; job["paused"]=true; }
  else job["state"]="pending";
  if(!saveJob()) { message("Queue save failed"); return; }
  if(result==publication::Result::Posted) {
    finishPosted(); return;
  } else if(result==publication::Result::Failed) message("Instagram post failed","Details in PostPeer");
  else message("Instagram processing","Photo saved safely");
  nextTry=millis()+10000;
}
bool tick(bool canCheck) {
  if(!configured) return false;
  // Posted receipts need only local cleanup, even offline, without a valid
  // network clock, or after a previous disk failure set the paused flag.
  if(storage && pending() && job["state"]=="posted" && int32_t(millis()-nextTry)>=0) {
    finishPosted(); return true;
  }
  if(storage && cleanupNeeded && int32_t(millis()-nextCleanup)>=0) {
    cleanupPostedArchives(); return true;
  }
  if(WiFi.status()!=WL_CONNECTED) {
    if(int32_t(millis()-nextReconnect)>=0) {
      nextReconnect=millis()+30000; WiFi.reconnect();
      if(pending()) message("Waiting for hotspot","Photo saved safely");
    }
    return false;
  }
  if(storage && !webStarted) { startWeb(); Serial.printf("NET phone downloads http://%s/ user=camera\n",WiFi.localIP().toString().c_str()); }
  if(webStarted) { WatchdogWindow watchdog; web.handleClient(); }
  if(time(nullptr)<1700000000 || int32_t(millis()-nextTry)<0) return false;
  if(pending() && !job["paused"].as<bool>()) { processJob(); return true; }
  if(checkRequested && canCheck) { checkServices(); return true; }
  return false;
}
}
