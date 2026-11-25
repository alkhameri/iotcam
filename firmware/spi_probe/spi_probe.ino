// Register-only bench diagnostic. Never captures, transfers or publishes photos.
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <driver/gpio.h>

constexpr int Cs=10, Mosi=11, Sck=12, Miso=13;
Adafruit_SSD1306 oled(128,64,&Wire,-1);
bool screen=false, softwareSpi=false;
uint8_t exchange(uint8_t out) {
  if(!softwareSpi) return SPI.transfer(out);
  uint8_t in=0;
  for(int bit=7;bit>=0;--bit) {
    digitalWrite(Mosi,(out>>bit)&1); delayMicroseconds(5);
    digitalWrite(Sck,HIGH); delayMicroseconds(5);
    in=uint8_t((in<<1)|digitalRead(Miso));
    digitalWrite(Sck,LOW); delayMicroseconds(5);
  }
  return in;
}
uint8_t readRegister(uint8_t address) {
  digitalWrite(Cs,LOW); delayMicroseconds(2);
  exchange(address&0x7f); exchange(0);
  uint8_t value=exchange(0);
  digitalWrite(Cs,HIGH); delayMicroseconds(2);
  return value;
}
void writeRegister(uint8_t address,uint8_t value) {
  digitalWrite(Cs,LOW); delayMicroseconds(2);
  exchange(address|0x80); exchange(value);
  digitalWrite(Cs,HIGH); delayMicroseconds(2);
}
void show(const char* message) {
  if(!screen) return;
  oled.clearDisplay(); oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
  oled.setCursor(0,0); oled.println("Camera SPI diagnostic");
  oled.println(); oled.println(message); oled.println("Results on PC"); oled.display();
}
void probe(const char* label) {
  uint8_t before=readRegister(0x40), stateBefore=readRegister(0x44);
  uint8_t saved=readRegister(0x00);
  writeRegister(0x00,0x55); uint8_t a=readRegister(0x00);
  writeRegister(0x00,0xaa); uint8_t b=readRegister(0x00);
  writeRegister(0x00,saved);
  writeRegister(0x07,0x40); // Vendor FPGA/camera reset command.
  uint32_t started=millis(); uint8_t state=0;
  do { delay(20); state=readRegister(0x44); }
  while((state&3)!=2 && uint32_t(millis()-started)<2500);
  Serial.printf("PROBE %s before=%02x/%02x echo55=%02x echoAA=%02x after=%02x/%02x ms=%u\n",
                label,before,stateBefore,a,b,readRegister(0x40),state,unsigned(millis()-started));
}
void gpioProbe() {
  digitalWrite(Cs,HIGH);
  for(int pin: {Sck,Mosi,Cs}) {
    pinMode(pin,OUTPUT);
    gpio_set_direction(gpio_num_t(pin),GPIO_MODE_INPUT_OUTPUT);
    digitalWrite(pin,LOW); delayMicroseconds(20); int low=digitalRead(pin);
    digitalWrite(pin,HIGH); delayMicroseconds(20); int high=digitalRead(pin);
    digitalWrite(pin,pin==Cs ? HIGH : LOW);
    Serial.printf("PROBE GPIO%d output feedback low=%d high=%d\n",pin,low,high);
  }
  pinMode(Miso,INPUT);
  gpio_set_pull_mode(gpio_num_t(Miso),GPIO_PULLUP_ONLY); delay(10); int up=digitalRead(Miso);
  gpio_set_pull_mode(gpio_num_t(Miso),GPIO_PULLDOWN_ONLY); delay(10); int down=digitalRead(Miso);
  gpio_set_pull_mode(gpio_num_t(Miso),GPIO_FLOATING);
  Serial.printf("PROBE MISO deselected pullup=%d pulldown=%d\n",up,down);
}
void setup() {
  pinMode(6,INPUT); pinMode(4,INPUT_PULLUP);
  Serial.begin(921600); delay(500);
  Wire.begin(8,9);
  for(uint8_t address: {uint8_t(0x3c),uint8_t(0x3d)}) {
    Wire.beginTransmission(address);
    if(Wire.endTransmission()==0) { screen=oled.begin(SSD1306_SWITCHCAPVCC,address,true,false); break; }
  }
  show("Checking bus...");
  Serial.println("PROBE START register-only; no camera SDK or image buffers");
  pinMode(Cs,OUTPUT); digitalWrite(Cs,HIGH);
  gpioProbe();
  bool started=SPI.begin(Sck,Miso,Mosi,Cs);
  Serial.printf("PROBE hardware SPI begin=%d\n",started);
  if(started) {
    for(uint32_t hz: {uint32_t(1000000),uint32_t(8000000)}) {
      SPI.beginTransaction(SPISettings(hz,MSBFIRST,SPI_MODE0));
      probe(hz==1000000 ? "hardware 1MHz" : "hardware 8MHz");
      SPI.endTransaction();
    }
  }
  SPI.end();
  gpioProbe(); softwareSpi=true;
  probe("GPIO software SPI");
  digitalWrite(Cs,HIGH); digitalWrite(Sck,LOW); digitalWrite(Mosi,LOW);
  show("Bus test complete"); Serial.println("PROBE DONE");
}
void loop() { delay(100); }
