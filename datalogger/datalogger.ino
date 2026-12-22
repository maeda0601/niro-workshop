// スタンドアロン型データロガー(ESP32 WROOM)
// 3秒ごとにOLEDへ表示し、10分ごと(毎時00,10,20...分)にSDカードへCSVで記録する。
// タッチセンサーに触れるたびに、SDカードへの書き込みの保留と再開を切り替える。
//
// シリアル(115200bps)のコマンド
//   R                               今の値をすぐに記録する
//   D                               今日の記録ファイルを表示する
//   T 年 月 日 曜日 時 分 秒        RTCの時刻を設定する(曜日は日曜=0)
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <U8g2lib.h>
#include <QMP6988.h>
#include <SHT3X.h>

const int PIN_SDA = 21, PIN_SCL = 22;
const int PIN_SD_CS = 27, PIN_SD_MOSI = 23, PIN_SD_CLK = 13, PIN_SD_MISO = 19;
const int PIN_TOUCH = 4;
const int PIN_LIGHT = 34;  // 増設する場合は35、32
const int PIN_USB = 33;

const uint8_t ADDR_RTC = 0x51;  // PCF8563
const uint32_t DISPLAY_MS = 3000;
const int RECORD_MINUTES = 10;
const int QUEUE_SIZE = 144;           // 保留できる件数(10分間隔で1日分)
const uint32_t LIGHT_DARK_MV = 3100;  // この電圧以上を明るさ0%とする

struct DateTime {
  int year, month, day, hour, minute, second;
  bool valid;
};

struct Record {
  DateTime time;
  float temp, humidity, pressure;  // 読み取れない値はNAN
  uint32_t lightMv;
  float usbVolt;
};

U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
SHT3X sht;
QMP6988 qmp;
bool shtReady = false, qmpReady = false;

Record latest;
Record queue[QUEUE_SIZE];
int queueHead = 0, queueCount = 0;
uint32_t droppedCount = 0;

bool holding = false;  // 書き込みの保留中
bool sdError = false;
long lastSlot = -1;

bool i2cExists(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

int fromBcd(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }
uint8_t toBcd(int v) { return (v / 10) * 16 + v % 10; }

DateTime readRtc() {
  DateTime t = {};
  Wire.beginTransmission(ADDR_RTC);
  Wire.write((uint8_t)0x02);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom((int)ADDR_RTC, 7) != 7) return t;
  uint8_t r[7];
  for (int i = 0; i < 7; i++) r[i] = Wire.read();
  t.second = fromBcd(r[0] & 0x7F);
  t.minute = fromBcd(r[1] & 0x7F);
  t.hour = fromBcd(r[2] & 0x3F);
  t.day = fromBcd(r[3] & 0x3F);
  t.month = fromBcd(r[5] & 0x1F);
  t.year = 2000 + fromBcd(r[6]);
  // 秒レジスタのbit7は、電圧低下で時刻が信用できないことを示す
  t.valid = !(r[0] & 0x80) && t.month >= 1 && t.month <= 12 && t.day >= 1;
  return t;
}

bool writeRtc(const int v[7]) {
  Wire.beginTransmission(ADDR_RTC);
  Wire.write((uint8_t)0x00);
  Wire.write((uint8_t)0x00);  // 制御レジスタ1: 時計を動作させる
  if (Wire.endTransmission() != 0) return false;
  const uint8_t r[] = {toBcd(v[6]), toBcd(v[5]), toBcd(v[4]), toBcd(v[2]),
                       (uint8_t)v[3], toBcd(v[1]), toBcd(v[0] % 100)};
  Wire.beginTransmission(ADDR_RTC);
  Wire.write((uint8_t)0x02);
  Wire.write(r, sizeof(r));
  return Wire.endTransmission() == 0;
}

void readSensors() {
  latest.time = readRtc();

  latest.temp = latest.humidity = NAN;
  if (!shtReady) shtReady = sht.begin(&Wire, 0x44, PIN_SDA, PIN_SCL, 400000U);
  if (shtReady && sht.update()) {
    latest.temp = sht.cTemp;
    latest.humidity = sht.humidity;
  }

  latest.pressure = NAN;
  if (!i2cExists(0x70)) {
    qmpReady = false;  // 抜き差しされた場合は初期化し直す
  } else {
    if (!qmpReady) {
      qmpReady = qmp.begin(&Wire, 0x70, PIN_SDA, PIN_SCL, 400000U);
      delay(100);  // 最初の測定が終わるまで待つ
    }
    if (qmpReady && qmp.update()) latest.pressure = qmp.pressure / 100.0f;
  }

  latest.lightMv = analogReadMilliVolts(PIN_LIGHT);
  latest.usbVolt = analogReadMilliVolts(PIN_USB) * (100.0f + 47.0f) / 47.0f / 1000.0f;
}

// 暗いほど電圧が高いので、反転して百分率にする
int brightness(uint32_t mv) {
  if (mv >= LIGHT_DARK_MV) return 0;
  return (LIGHT_DARK_MV - mv) * 100 / LIGHT_DARK_MV;
}

void enqueue(const Record &r) {
  if (queueCount == QUEUE_SIZE) {  // 満杯なら最も古い記録を捨てる
    queueHead = (queueHead + 1) % QUEUE_SIZE;
    queueCount--;
    droppedCount++;
  }
  queue[(queueHead + queueCount) % QUEUE_SIZE] = r;
  queueCount++;
}

String fileName(const DateTime &t) {
  char name[20];
  snprintf(name, sizeof(name), "/%04d%02d%02d.csv", t.year, t.month, t.day);
  return name;
}

String field(float v, int digits) { return isnan(v) ? String("") : String(v, digits); }

bool appendRecord(const Record &r) {
  String path = fileName(r.time);
  bool isNew = !SD.exists(path);
  File f = SD.open(path, FILE_APPEND);
  if (!f) return false;
  if (isNew) f.println("datetime,temp_c,humidity_pct,pressure_hpa,light_mv,brightness_pct,usb_v");
  char time[24];
  snprintf(time, sizeof(time), "%04d-%02d-%02d %02d:%02d:%02d", r.time.year, r.time.month,
           r.time.day, r.time.hour, r.time.minute, r.time.second);
  String line = String(time) + "," + field(r.temp, 1) + "," + field(r.humidity, 1) + "," +
                field(r.pressure, 1) + "," + r.lightMv + "," + brightness(r.lightMv) + "," +
                field(r.usbVolt, 2);
  bool ok = f.println(line) > 0;
  f.close();
  return ok;
}

// たまっている記録をSDカードへ書く。失敗した分は次の機会に書き直す
void flushQueue() {
  if (holding || queueCount == 0) return;
  // カードの差し替えに対応するため、書き込みのたびにマウントする
  sdError = !SD.begin(PIN_SD_CS, SPI, 4000000);
  while (!sdError && queueCount > 0) {
    if (!appendRecord(queue[queueHead])) {
      sdError = true;
    } else {
      queueHead = (queueHead + 1) % QUEUE_SIZE;
      queueCount--;
    }
  }
  SD.end();
  Serial.printf("SD write: %s, pending %d\n", sdError ? "NG" : "OK", queueCount);
}

void draw() {
  char s[32];
  oled.clearBuffer();
  oled.setFont(u8g2_font_6x10_tf);
  const DateTime &t = latest.time;
  if (t.valid)
    snprintf(s, sizeof(s), "%02d/%02d %02d:%02d:%02d", t.month, t.day, t.hour, t.minute, t.second);
  else
    snprintf(s, sizeof(s), "RTC ERROR");
  oled.drawStr(0, 9, s);
  snprintf(s, sizeof(s), "Temp %5.1f C", latest.temp);
  oled.drawStr(0, 20, s);
  snprintf(s, sizeof(s), "Humi %5.1f %%", latest.humidity);
  oled.drawStr(0, 30, s);
  snprintf(s, sizeof(s), "Pres %6.1f hPa", latest.pressure);
  oled.drawStr(0, 40, s);
  snprintf(s, sizeof(s), "Light %3d%%  USB %.2fV", brightness(latest.lightMv), latest.usbVolt);
  oled.drawStr(0, 50, s);
  if (holding)
    snprintf(s, sizeof(s), "HOLD: SD safe (%d)", queueCount);
  else if (sdError)
    snprintf(s, sizeof(s), "SD ERROR (%d)", queueCount);
  else if (droppedCount > 0)
    snprintf(s, sizeof(s), "REC  lost %lu", (unsigned long)droppedCount);
  else
    snprintf(s, sizeof(s), "REC");
  oled.drawStr(0, 62, s);
  oled.sendBuffer();
}

// タッチされた瞬間だけtrueを返す
bool touched() {
  static bool stable = false, lastRaw = false;
  static uint32_t changedAt = 0;
  bool raw = digitalRead(PIN_TOUCH);
  if (raw != lastRaw) {
    lastRaw = raw;
    changedAt = millis();
  }
  if (raw != stable && millis() - changedAt >= 30) {
    stable = raw;
    return stable;
  }
  return false;
}

void recordNow() {
  if (!latest.time.valid) {
    Serial.println("RTC invalid: not recorded");
    return;
  }
  enqueue(latest);
  Serial.printf("record: pending %d\n", queueCount);
  flushQueue();
}

void dumpToday() {
  if (holding) {
    Serial.println("holding: SD is not accessed");
    return;
  }
  if (!SD.begin(PIN_SD_CS, SPI, 4000000)) {
    Serial.println("SD NG");
    return;
  }
  File f = SD.open(fileName(latest.time));
  if (!f) Serial.println("no file");
  while (f && f.available()) Serial.write(f.read());
  f.close();
  SD.end();
}

void handleSerial() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c == 'R') {
    readSensors();
    recordNow();
  } else if (c == 'D') {
    dumpToday();
  } else if (c == 'T') {
    int v[7];
    for (int i = 0; i < 7; i++) v[i] = Serial.parseInt();
    bool ok = v[0] >= 2000 && v[1] >= 1 && v[2] >= 1 && writeRtc(v);
    Serial.println(ok ? "RTC set OK" : "RTC set NG");
    lastSlot = -1;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_TOUCH, INPUT);
  Wire.begin(PIN_SDA, PIN_SCL);
  SPI.begin(PIN_SD_CLK, PIN_SD_MISO, PIN_SD_MOSI, PIN_SD_CS);
  oled.begin();
}

void loop() {
  static uint32_t lastDisplay = 0;
  static bool first = true;

  if (touched()) {
    holding = !holding;
    Serial.println(holding ? "HOLD on" : "HOLD off");
    flushQueue();  // 再開したときは、たまった分をすぐに書く
    draw();
  }

  handleSerial();

  if (first || millis() - lastDisplay >= DISPLAY_MS) {
    first = false;
    lastDisplay = millis();
    readSensors();
    if (latest.time.valid) {
      // 「時」と「10分の区切り」が変わったら記録する(起動直後の区切りは記録しない)
      const DateTime &t = latest.time;
      long slot = (t.day * 24L + t.hour) * 60 / RECORD_MINUTES + t.minute / RECORD_MINUTES;
      if (lastSlot >= 0 && slot != lastSlot) recordNow();
      lastSlot = slot;
    }
    // 書き込みに失敗していた場合は再試行する
    if (sdError) flushQueue();
    draw();
  }
}
