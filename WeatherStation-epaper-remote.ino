/**
GPL v3.0
Copyright (c) 2017 by Hui Lu
*/

#include <ESP8266WiFi.h>
#include "JsonListener.h"
#include "Wire.h"
#include "TimeClient.h"
#include <ESP8266WebServer.h>
#include "heweather.h"
#include <SPI.h>
#include "webpage.h"
#include "EPD_drive.h"
#include "EPD_drive_gpio.h"
#include "bitmaps.h"
#include "lang.h"
#include "FS.h"
#include <LittleFS.h>
#include <ArduinoJson.h>
#define ADC_ON digitalWrite(12, 1);
#define ADC_OFF digitalWrite(12, 0);
#define debug 0 ///< 调试模式，打开串口输出
#define SDA_PIN 13
#define SCL_PIN 14
ADC_MODE(0);
/***************************
  全局设置
 **************************/
bool exit_portal = 0;
String wifi_ssid;
String wifi_password;
byte contrast = 0x15;
String cdkey;
String update_time_range;
byte showtime = 0; // Legacy configuration response; WF42 uses full refresh only.
int sleeptime = 60; // Successful weather refresh interval, in minutes.
const float UTC_OFFSET = 8;                       ///< 时区，北京时间 UTC+8
const char *server = "http://192.168.0.143:8010"; ///< 提供天气信息的服务器
String client_name = "news";                      ///< 消息用户名设置，news为显示新闻，可以填写自定义用户名，通过duckweather.tk/client.php更新消息

/***************************
 **************************/
String city;
String lastUpdate = "--";
TimeClient timeClient(UTC_OFFSET, server);
Duck_EPD EPD = Duck_EPD();
heweatherclient heweather(server, lang);
ESP8266WebServer web(80);
StaticJsonDocument<2048> doc;
File uploadFile;

float accX=0,accY=0,accZ=0;
float global_voltage;

/****************/
// SHT4x I2C 地址
#define SHT4X_ADDR 0x44
// 测量模式命令
#define SHT4X_HIGH_PRECISION 0xFD
#define SHT4X_MED_PRECISION  0xF6
#define SHT4X_LOW_PRECISION  0xE0

// LIS2DW12 I2C 地址
#define LIS2DW12_ADDR 0x19  // 如果 SA0 接地则为0x18
// 寄存器定义
#define LIS2DW12_CTRL1 0x20
#define LIS2DW12_CTRL3 0x22
#define LIS2DW12_CTRL6 0x25
#define LIS2DW12_STATUS 0x27
#define LIS2DW12_OUT_X_L 0x28
#define LIS2DW12_OUT_X_H 0x29
#define LIS2DW12_OUT_Y_L 0x2A
#define LIS2DW12_OUT_Y_H 0x2B
#define LIS2DW12_OUT_Z_L 0x2C
#define LIS2DW12_OUT_Z_H 0x2D

// CTRL1配置: ODR=0001(1.6Hz), MODE=10(单次转换模式), LP_MODE=00(低功耗模式1, 12位分辨率)
#define LIS2DW12_CTRL1_CONFIG 0x18

//传感器检测flag
uint8_t errorSHT40 = 0;
bool lowBattery = false;
bool displayInitialized = false;
const uint32_t RETRY_SECONDS = 60UL * 60UL;
const uint32_t WIFI_TIMEOUT_MS = 15000;
const uint32_t PORTAL_TIMEOUT_MS = 5UL * 60UL * 1000UL;

bool readSHT4xData(float &temperature, float &humidity, uint8_t cmd = SHT4X_HIGH_PRECISION) {
  Wire.beginTransmission(SHT4X_ADDR);
  Wire.write(cmd);
  if (Wire.endTransmission() != 0) {
    return false; // I2C 传输错误
  }

  // 根据 datasheet，高精度测量约 8.3ms
  delay(10);

  Wire.requestFrom(SHT4X_ADDR, 6);
  if (Wire.available() != 6) {
    return false; // 读取字节数不对
  }

  uint8_t rx_bytes[6];
  for (int i = 0; i < 6; i++) {
    rx_bytes[i] = Wire.read();
  }

  uint16_t temp_raw = ((uint16_t)rx_bytes[0] << 8) | rx_bytes[1];
  uint16_t humid_raw = ((uint16_t)rx_bytes[3] << 8) | rx_bytes[4];

  // 转换为物理值
  temperature = -45.0 + 175.0 * temp_raw / 65535.0;
  humidity = -6.0 + 125.0 * humid_raw / 65535.0;

  // 限制范围
  if (humidity > 100.0) humidity = 100.0;
  if (humidity < 0.0)   humidity = 0.0;

  pinMode(CLK, OUTPUT);
  pinMode(DIN, OUTPUT);
  
  return true;
}
/**
 * @brief 初始化LIS2DW12传感器
 * 
 * 配置为:
 * - 低功耗模式1 (12位分辨率)
 * - 单次转换模式
 * - 软件触发 (SLP_MODE_SEL=1)
 * - ±2g量程
 */
bool initLIS2DW12() {
   Wire.begin(SDA_PIN, SCL_PIN);               // 确保 I2C 激活（若已激活也没事）
  // 配置CTRL1: 低功耗模式1 + 单次转换模式
  if (!writeRegister(LIS2DW12_CTRL1, LIS2DW12_CTRL1_CONFIG)) {
    return false;
  }
  
  // 配置CTRL3: 使能软件触发 (SLP_MODE_SEL=1)
  // 初始状态SLP_MODE_1=0
  if (!writeRegister(LIS2DW12_CTRL3, 0x02)) {
    return false;
  }
  
  // 配置CTRL6: ±2g满量程, 禁用低噪声模式
  if (!writeRegister(LIS2DW12_CTRL6, 0x00)) {
    return false;
  }
  pinMode(CLK, OUTPUT);
  pinMode(DIN, OUTPUT);
  digitalWrite(CLK, LOW);
  digitalWrite(DIN, LOW);
  yield();
  return true;
}

/**
 * @brief 触发单次转换
 * 
 * 设置SLP_MODE_1=1启动转换, 转换完成后硬件自动清零
 */
bool triggerSingleConversion() {
  Wire.begin(SDA_PIN, SCL_PIN);
  // 设置SLP_MODE_SEL=1 和 SLP_MODE_1=1
  return writeRegister(LIS2DW12_CTRL3, 0x03);

}

/**
 * @brief 等待数据就绪标志
 * 
 * @return true 数据就绪
 * @return false 超时
 */
bool waitForDataReady() {
  Wire.begin(SDA_PIN, SCL_PIN);
  const unsigned long timeout = 10; // 超时时间10ms
  unsigned long startTime = millis();
  
  while (millis() - startTime < timeout) {
    uint8_t status = readRegister(LIS2DW12_STATUS);
    if (status & 0x01) { // 检查DRDY位(bit0)
      return true;
    }
    delayMicroseconds(100); // 短暂延时后重试
  }
    // 关闭I2C并重置引脚状态
  pinMode(CLK, OUTPUT);
  pinMode(DIN, OUTPUT);
  digitalWrite(CLK, LOW);
  digitalWrite(DIN, LOW);
  yield();
  return false;
}

/**
 * @brief 读取三轴加速度数据
 * @param x 用于存储X轴加速度的指针（单位：g）
 * @param y 用于存储Y轴加速度的指针（单位：g）
 * @param z 用于存储Z轴加速度的指针（单位：g）
 * @return true 读取成功，false 读取失败
 */
bool readAcceleration(float* x, float* y, float* z) {
    // 检查指针有效性
    if (x == nullptr || y == nullptr || z == nullptr) {
        return false;
    }

    Wire.begin(SDA_PIN, SCL_PIN);
    
    // 从OUT_X_L寄存器开始连续读取6个字节
    Wire.beginTransmission(LIS2DW12_ADDR);
    Wire.write(LIS2DW12_OUT_X_L);
    bool transmissionOk = (Wire.endTransmission(false) == 0);
    
    if (!transmissionOk || Wire.requestFrom((uint8_t)LIS2DW12_ADDR, (uint8_t)6) != 6) {
        // 读取失败时重置引脚状态
        pinMode(SCL_PIN, OUTPUT);
        pinMode(SDA_PIN, OUTPUT);
        digitalWrite(SCL_PIN, LOW);
        digitalWrite(SDA_PIN, LOW);
        yield();
        return false;
    }
    
    // 读取原始数据
    uint8_t xlo = Wire.read();
    uint8_t xhi = Wire.read();
    uint8_t ylo = Wire.read();
    uint8_t yhi = Wire.read();
    uint8_t zlo = Wire.read();
    uint8_t zhi = Wire.read();
    
    // 关闭I2C并重置引脚状态
  pinMode(CLK, OUTPUT);
  pinMode(DIN, OUTPUT);
  digitalWrite(CLK, LOW);
  digitalWrite(DIN, LOW);
  yield();
    
    // 组合为16位值 (12位数据左对齐, 低4位为0)
    int16_t x_raw = (int16_t)((xhi << 8) | xlo) >> 4;
    int16_t y_raw = (int16_t)((yhi << 8) | ylo) >> 4;
    int16_t z_raw = (int16_t)((zhi << 8) | zlo) >> 4;
    
    // 转换为g值 (灵敏度: 0.976 mg/digit = 0.000976 g/digit)
    const float sensitivity = 0.000976f;
    *x = x_raw * sensitivity;
    *y = y_raw * sensitivity;
    *z = z_raw * sensitivity;

  #if debug
  // 打印数据（注意指针需要解引用*）
  Serial.print("X: "); Serial.print(*x, 3); Serial.print(" g\t");  // 保留3位小数更易读
  Serial.print("Y: "); Serial.print(*y, 3); Serial.print(" g\t");
  Serial.print("Z: "); Serial.print(*z, 3); Serial.println(" g");
  #endif

    
    return true;
}
/**
 * @brief 向寄存器写入数据
 */
bool writeRegister(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(LIS2DW12_ADDR);
  Wire.write(reg);
  Wire.write(value);
  return (Wire.endTransmission() == 0);
}

/**
 * @brief 从寄存器读取数据
 */
uint8_t readRegister(uint8_t reg) {
  Wire.beginTransmission(LIS2DW12_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  
  if (Wire.requestFrom((uint8_t)LIS2DW12_ADDR, (uint8_t)1) != 1) {
    return 0xFF;
  }
  
  return Wire.read();
}

// Every boot refreshes. EN is a hardware reset, so it must never be skipped
// because of a retained RTC counter, low-battery flag, or pending partial refresh.
void sleepFor(uint32_t seconds, const char* reason)
{
  Serial.printf("[sleep] reason=%s seconds=%lu voltage=%.3fV\n", reason,
                static_cast<unsigned long>(seconds), global_voltage);
  if (displayInitialized) EPD.deepsleep();
  WiFi.mode(WIFI_OFF);
  // Exceeding the RTC hardware limit can disable timed wake completely.
  const uint64_t requested = uint64_t(seconds) * 1000000ULL;
  const uint64_t maximum = ESP.deepSleepMax() - 1000000ULL;
  Serial.flush();
  ESP.deepSleep(requested < maximum ? requested : maximum, WAKE_RF_DEFAULT);
  while (true) delay(1000);
}

void setup()
{
  Serial.begin(74880); // Match ROM boot logs so one baud rate captures all stages.
  Serial.println("\n[boot] WF42 diagnostic 8010");
  Serial.printf("[boot] reset=%s heap=%u\n", ESP.getResetReason().c_str(), ESP.getFreeHeap());
  pinMode(CS, OUTPUT);
  pinMode(DC, OUTPUT);
  pinMode(RST, OUTPUT);
  pinMode(BUSY, INPUT);
  pinMode(CLK, OUTPUT);
  pinMode(DIN, OUTPUT);
  pinMode(12, OUTPUT);
  digitalWrite(CS, HIGH);
  digitalWrite(RST, HIGH);
  ADC_OFF;
  // RF is enabled for every wake; no extra reset/wake is needed after EN.
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);

  Serial.println("[fs] mounting LittleFS (auto-format disabled)");
  LittleFSConfig fsConfig;
  fsConfig.setAutoFormat(false);
  LittleFS.setConfig(fsConfig);
  if (!LittleFS.begin()) sleepFor(RETRY_SECONDS, "filesystem_mount_failed");
  Serial.println("[fs] mounted");
  bool configured = false;
  if (LittleFS.exists("/config.json")) {
    File configFile = LittleFS.open("/config.json", "r");
    if (configFile && configFile.size() <= 2048 &&
        !deserializeJson(doc, configFile)) {
      city = doc["city"].as<String>();
      client_name = doc["client_name"] | "news";
      cdkey = doc["cdkey"].as<String>();
      wifi_ssid = doc["wifi_ssid"].as<String>();
      wifi_password = doc["wifi_password"].as<String>();
      sleeptime = doc["sleeptime"] | 60;
      contrast = doc["contrast"] | 0x15;
      update_time_range = doc["update_time"] | "1";
      configured = wifi_ssid.length() > 0 && city.length() > 0;
    }
  }
  Serial.printf("[config] valid=%u font12=%u icon32=%u icon80=%u\n", configured,
                LittleFS.exists("/font12"), LittleFS.exists("/weathericon32"),
                LittleFS.exists("/weathericon80"));
  // Keep old config files readable, but WF42 uses full weather refresh only.
  if (sleeptime < 60 || sleeptime > 24 * 60) sleeptime = 60;
  get_batt();
  Serial.printf("[battery] %.3fV\n", global_voltage);
  // Check actual voltage on each boot; never latch a permanent sleep flag.
  if (global_voltage <= 3.6) sleepFor(RETRY_SECONDS, "battery_below_3.6V");

  bool faceUp = false;
  const bool accelOk = initLIS2DW12() && triggerSingleConversion() && waitForDataReady() &&
                       readAcceleration(&accX, &accY, &accZ);
  if (accelOk) faceUp = accZ > 0.8;
  Serial.printf("[sensor] accelerometer=%u z=%.3f face_up=%u\n", accelOk, accZ, faceUp);
  // Retain the existing face-up configuration gesture and first-boot portal.
  if (!configured || faceUp) StartPortal();
  if (wifi_ssid.length() == 0 || city.length() == 0) sleepFor(RETRY_SECONDS, "missing_config");

  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  Serial.println("[wifi] connecting (15 second deadline)");
  WiFi.begin(wifi_ssid.c_str(), wifi_password.c_str());
  const uint32_t started = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - started < WIFI_TIMEOUT_MS) {
    delay(100);
  }
  // Preserve the last screen on failure, and retry with RF enabled in one hour.
  Serial.printf("[wifi] status=%d\n", int(WiFi.status()));
  if (WiFi.status() != WL_CONNECTED) sleepFor(RETRY_SECONDS, "wifi_failed");
  Serial.printf("[wifi] ip=%s\n", WiFi.localIP().toString().c_str());

  heweather.city = city;
  heweather.client_name = client_name;
  heweather.bssid = WiFi.BSSIDstr();
  heweather.ssid = WiFi.SSID();
  heweather.epd_type = "8";
  Serial.printf("[weather] requesting %s/weather.php\n", server);
  updateData();
  if (heweather.timeout) sleepFor(RETRY_SECONDS, "weather_failed");
  Serial.println("[display] drawing weather");
  updatedisplay();
  Serial.println("[display] weather refresh complete");
}

void loop()
{
  sleepFor(lowBattery ? RETRY_SECONDS : uint32_t(sleeptime) * 60UL,
           lowBattery ? "battery_low_after_refresh" : "refresh_complete");
}

bool safeReadSHT4x(float &temperature, float &humidity) {
  Wire.begin(SDA_PIN, SCL_PIN);               // 确保 I2C 激活（若已激活也没事）
  bool ok = readSHT4xData(temperature, humidity);
  // 等待 I2C 总线稳定并释放
  delay(5);
  // 释放 TwoWire（若实现提供 end()）
  #if defined(TWOWIRE_H) || defined(WIRE_H) || defined(Wire)
  // Some TwoWire implementations provide end(); use if available
  Wire.end();
  #endif
  pinMode(CLK, OUTPUT);
  pinMode(DIN, OUTPUT);
  digitalWrite(CLK, LOW);
  digitalWrite(DIN, LOW);
  yield();
  return ok;
}

void updatedisplay()
{
  float Hum, Temp;
   if (safeReadSHT4x(Temp,Hum)) {
    #if debug
    Serial.print("Temperature: ");
    Serial.print(Temp, 2);
    Serial.print(" °C, Humidity: ");
    Serial.print(Hum, 2);
    Serial.println(" %");
    #endif
  }
  else
  {
    errorSHT40 = 1;
  }
 

  EPD.clearbuffer();
  if (heweather.citystr == "null")
    heweather.citystr = "未知城市,请重新设置";
    if (heweather.timeout == false)
    {
      EPD.fontscale = 1;
      EPD.SetFont(FONT12);
      EPD.DrawXbm_P(2, 2, 12, 12, (unsigned char *)city_icon);

      EPD.DrawUTF(2, 14, heweather.citystr + " 更新时间：" + lastUpdate);
       #if debug
      Serial.println(String(heweather.citystr));
      #endif
      // 日历部分
      EPD.fontscale = 2;
      EPD.DrawUTF(20, 2, heweather.year.substring(7, 17)); // 日期
      EPD.DrawUTF(47, 2, heweather.year.substring(18));    // 星期
      EPD.fontscale = 1;
      EPD.DrawUTF(76, 2, heweather.nongli); // 农历

      // 天气信息栏2
      int x = 20;
      int y = 0;
      EPD.DrawXbm_P(x, 280, 12, 12, (unsigned char *)fl);
      EPD.DrawUTF(x, 294, "体感温度" + heweather.now_fl + "°");
      EPD.DrawXbm_P(x += 14, 280, 12, 12, (unsigned char *)dir);
      EPD.DrawUTF(x, 294, "风向" + heweather.now_dir);
      EPD.DrawXbm_P(x += 14, 280, 12, 12, (unsigned char *)sc);
      EPD.DrawUTF(x, 294, "风力" + heweather.now_sc + "级");
      EPD.DrawXbm_P(x += 14, 280, 12, 12, (unsigned char *)pcpn);
      EPD.DrawUTF(x, 294, "降水量" + heweather.now_pcpn + "mm");
      EPD.DrawXbm_P(x += 14, 280, 12, 12, (unsigned char *)vis);
      EPD.DrawUTF(x, 294, "能见度" + heweather.now_vis + "km");
      EPD.DrawXbm_P(x += 14, 280, 12, 12, (unsigned char *)pres);
      EPD.DrawUTF(x, 294, "气压" + heweather.now_pres + "hPa");

      EPD.SetFont(ICON80);
      unsigned char code[] = {0x00, heweather.getMeteoconIcon(heweather.now_cond_index.toInt())};
      EPD.DrawUnicodeStr(12, 120, 80, 80, 1, code);
      // 天气信息栏1
      x = 20;
      y = 210;
      EPD.SetFont(FONT12);
      EPD.fontscale = 2;
      EPD.DrawUTF(x, y, heweather.now_tmp + "°");
      EPD.DrawUTF(x += 27, y, heweather.now_cond);
      EPD.fontscale = 1;
            if(errorSHT40 == 0)
      {
      EPD.DrawUTF(x=76,y,"室温"+String(Temp,1)+"°");
      EPD.DrawUTF(x+=14,y,"湿度"+String(Hum,0)+"%");
      }
      else
      {
      EPD.DrawUTF(x+=14,y,"室外湿度"+heweather.now_hum+"%");
      }   
      EPD.fontscale = 1;

      EPD.DrawYline(20, 100, 114);
      EPD.DrawYline(20, 100, 275);

      EPD.DrawWeatherChart(190, 216, 25, 375, 6, 6, heweather.tmax_array, heweather.tmin_array, heweather.code_d_array, heweather.code_n_array, heweather.text_d_array, heweather.text_n_array, heweather.date_array, heweather.week_array);

      EPD.DrawXbm_P(285, 1, 12, 12, (unsigned char *)message);
      EPD.DrawUTF(285, 14, heweather.message);
      dis_batt(3, 377);
      EPD.Inverse(0, 16, 0, 400);
    }

  if (heweather.city != "" && heweather.timeout == false)
  {
    EPD.EPD_init_Full();
    displayInitialized = true;
    EPD.EPD_Dis_Full((unsigned char *)EPD.EPDbuffer, 1);
  }
}

/**
 * @brief 获取电池电量
 * @param void
 */

void get_batt()
{
  /*attention! calibrate it yourself */
  float voltage;
  float batt_voltage;
  long sum = 0;

  ADC_ON;
  delay(20); // Let the switched divider settle before sampling.
  for (int i = 0; i < 100; i++)
    sum += analogRead(A0);
  voltage = (float)sum * 5.7 / 102400;
  batt_voltage = voltage;
#if debug
  Serial.println(String(batt_voltage) + "V");
#endif
  ADC_OFF;
  sum = 0;
  global_voltage=batt_voltage;
}


/**
 * @brief 显示电池电量
 * @param x,y 显示位置
 */

void dis_batt(int16_t x, int16_t y)
{
  /*attention! calibrate it yourself */
  float voltage;
  float batt_voltage;
  long sum = 0;

  ADC_ON;
  for (int i = 0; i < 100; i++)
    sum += analogRead(A0);
  voltage = (float)sum * 5.7 / 102400;
  batt_voltage = voltage;
#if debug
  Serial.println(String(batt_voltage) + "V");
#endif
  ADC_OFF;
  sum = 0;
  global_voltage=batt_voltage;
  if (batt_voltage <= 3.6)
  {
    EPD.clearbuffer();
    EPD.DrawXbm_P(39, 98, 100, 50, (unsigned char *)needcharge);
    lowBattery = true;
#if debug
    Serial.println("baterry low");
#endif
  }
  if (batt_voltage > 3.6 && batt_voltage <= 3.7)
    EPD.DrawXbm_P(x, y, 20, 10, (unsigned char *)batt_1);
  if (batt_voltage > 3.7 && batt_voltage <= 3.8)
    EPD.DrawXbm_P(x, y, 20, 10, (unsigned char *)batt_2);
  if (batt_voltage > 3.8 && batt_voltage <= 3.9)
    EPD.DrawXbm_P(x, y, 20, 10, (unsigned char *)batt_3);
  if (batt_voltage > 3.9 && batt_voltage <= 4.0)
    EPD.DrawXbm_P(x, y, 20, 10, (unsigned char *)batt_4);
  if (batt_voltage > 4.0)
    EPD.DrawXbm_P(x, y, 20, 10, (unsigned char *)batt_5);
}
void updateData()
{
  heweather.cdkey = cdkey;
  heweather.update();
  timeClient.updateTime(heweather.t);
  lastUpdate = timeClient.getHours() + ":" + timeClient.getMinutes();
  #if debug
  Serial.print("lastUpdate:");
  Serial.println(lastUpdate);

    Serial.print("H:");
  Serial.println(timeClient.getHours());

    Serial.print("M:");
  Serial.println(timeClient.getMinutes());

  #endif
}

void handleJs()
{
  String page;
  page += FPSTR(INDEX_JS);
  web.send(200, "text/html", page);
}
void handleRoot()
{
#if debug
  Serial.println("root page\n\n");
#endif
  String page;
  page += FPSTR(INDEX);

  web.send(200, "text/html", page);
}
void handleSaveConfig()
{
  city = web.arg("city");
  wifi_ssid = web.arg("wifi_ssid");
  wifi_password = web.arg("wifi_password");
  client_name = web.arg("client_name");
  showtime = 0;
  sleeptime = 60 * web.arg("update_interval").toInt();
  if (sleeptime < 60 || sleeptime > 24 * 60) sleeptime = 60;
  update_time_range = "1";
  contrast = web.arg("contrast").toInt();
  cdkey = web.arg("cdkey");
#if debug
  Serial.print("arg.city:");
  Serial.println(city);
  Serial.print("arg.client_name:");
  Serial.println(client_name);
#endif
  doc.clear();
  doc["client_name"] = client_name;
  doc["city"] = city;
  doc["epd_type"] = "wf42";
  doc["showtime"] = showtime;
  doc["sleeptime"] = sleeptime;
  doc["start_time"] = 0;
  doc["end_time"] = 0;
  doc["update_time"] = update_time_range;
  doc["wifi_ssid"] = wifi_ssid;
  doc["wifi_password"] = wifi_password;
  doc["contrast"] = contrast;
  doc["cdkey"] = cdkey;

  doc["epd_type_index"] = 8; // Legacy config compatibility; no model switch.

  File configFile = LittleFS.open("/config.json", "w+");
  if (!configFile)
  {
#if debug
    Serial.println("Failed to open config file for writing");
#endif
    web.send(500, "text/plain", "保存失败");
    return;
  }
  serializeJson(doc, configFile);
  configFile.close();

#if debug
  Serial.println("Trying to read config.json");
  if (LittleFS.exists("/config.json"))
  {
    configFile = LittleFS.open("/config.json", "r");
    String temp = configFile.readString();
    Serial.println(temp);
    configFile.close();
  }
  else
  {
    Serial.println("config json not exist");
  }
#endif

#if debug
  Serial.println(wifi_ssid);

#endif
  if (wifi_password != "")
  {

    WiFi.begin(wifi_ssid, wifi_password);
  }
  else
  {
    WiFi.begin(wifi_ssid);
  }

  if (WiFi.status() != WL_CONNECTED)
  {
#if debug
    Serial.println("Wifi connect faild");
#endif
  }

  String page = "设置已保存，稍等在此页面上方查看是否连接成功";
  web.send(200, "text/html", page);
}
void handleReadSetting()
{
  StaticJsonDocument<2048> settings;
  settings["cdkey"] = cdkey;
  settings["city"] = city;
  settings["client_name"] = client_name;
  settings["contrast"] = contrast;
  settings["epd"] = "wf42";
  settings["showtime"] = 0;
  settings["update_interval"] = sleeptime / 60;
  settings["update_time"] = "1";
  settings["wifi_ssid"] = wifi_ssid;
  settings["wifi_password"] = wifi_password;
  String out;
  serializeJson(settings, out);
  web.send(200, "application/json", out);
}
void handleReset()
{
  web.send(200, "text/plain", "正在刷新");
  exit_portal = 1;
}
void handleReadStatus()
{
  float voltage;
  long sum = 0;
  ADC_ON;
  for (int i = 0; i < 1000; i++)
    sum += analogRead(A0);
  ADC_OFF;
  voltage = (float)sum * 5.7 / 1024000;
  String sta_ssid;
  if (WiFi.SSID() != "")
    sta_ssid = WiFi.SSID();
  else
    sta_ssid = "未连接";
#if debug
// Serial.println(sta_ssid);
#endif
  String page = "{\"sta_ssid\":\"" + sta_ssid + "\",\"onenet_id\":\"" + showtime + "\",\"batt_vol\":\"" + String(voltage) + "V\"}";
  web.send(200, "text/html", page);
}
void handleFile()
{
  String page;
  page += FPSTR(FILE_WEBPAGE);
  web.send(200, "text/html", page);
}

void handleFileList()
{
  String page = "";
  FSInfo fs_info;
  LittleFS.info(fs_info);
  page += "{\"used\":\"" + String(fs_info.usedBytes) + "/" + String(fs_info.totalBytes) + "\",\"percentage\":\"" + String(fs_info.usedBytes * 100 / fs_info.totalBytes) + "\",";
  page += "\"file_list\":[";
  Dir dir = LittleFS.openDir("/");
  byte i = 0;
  while (dir.next())
  {
    if (i != 0)
      page += ",";
    page += "{\"name\":\"" + dir.fileName() + "\",\"size\":\"" + dir.fileSize() + "\"}";
    i++;
  }
  page += "]}";
  web.send(200, "text/html", page);
#if debug
  Serial.println(page);
#endif
}
void handleFileUpload()
{
  Serial.println("uploadpage");

  HTTPUpload &upload = web.upload();
  if (upload.status == UPLOAD_FILE_START)
  {
    String filename = upload.filename;
    // Make sure paths always start with "/"
    if (!filename.startsWith("/"))
    {
      filename = "/" + filename;
    }
    Serial.println(String("handleFileUpload Name: ") + filename);
    uploadFile = LittleFS.open(filename, "w+");
    if (!uploadFile)
    {
      return web.send(500, "CREATE FAILED");
    }
    Serial.println(String("Upload: START, filename: ") + filename);
  }
  else if (upload.status == UPLOAD_FILE_WRITE)
  {
    if (uploadFile)
    {
      size_t bytesWritten = uploadFile.write(upload.buf, upload.currentSize);
      Serial.printf("currentsize=%d", upload.currentSize);
      /*for(int i=0;i<upload.currentSize;i++)
      {
        uploadFile.write(upload.buf[i]);
        Serial.print(upload.buf[i]+"  ");
        }*/
      if (bytesWritten != upload.currentSize)
      {
        return web.send(500, "WRITE FAILED");
      }
    }
    Serial.println(String("Upload: WRITE, Bytes: ") + upload.currentSize);
  }
  else if (upload.status == UPLOAD_FILE_END)
  {
    if (uploadFile)
    {
      /*uploadFile.seek(0,SeekSet);
      while(uploadFile.available()){
     Serial.println(uploadFile.read());
         }*/
      uploadFile.close();
      Serial.println("closed1");
    }

    Serial.println(String("Upload: END, Size: ") + upload.totalSize);
  }
}
void StartPortal()
{

#if debug
  Serial.println("Changing to AP Mode");
#endif
  WiFi.setOutputPower(10.5);
  delay(10);
  WiFi.mode(WIFI_AP_STA);
  delay(10);
  const bool apStarted = WiFi.softAP("Epaper Weather Station", "", 11, 0, 4);
  Serial.printf("[portal] started=%u ip=%s timeout=300s\n", apStarted,
                WiFi.softAPIP().toString().c_str());
  delay(10);
  web.on("/", handleRoot);
  web.on("/index", handleRoot);
  web.on("/js", handleJs);
  web.on("/saveconfig", handleSaveConfig);
  web.on("/readsettings", handleReadSetting);
  web.on("/reset", handleReset);
  web.on("/readstatus", handleReadStatus);
  web.on("/file", handleFile);
  web.on("/get_file_list", handleFileList);
  web.on("/upload", HTTP_POST, []()
         { web.send(200); }, handleFileUpload);
  web.begin();
  // Keep the previous weather visible during configuration and networking.
  // Only a successfully fetched weather page may initialize/refresh the panel.
  const uint32_t portalStarted = millis();
  while (millis() - portalStarted < PORTAL_TIMEOUT_MS)
  {
    web.handleClient();
    delay(1);
    if (exit_portal == 1)
    {
      break;
    }
  }
  if (!exit_portal) sleepFor(RETRY_SECONDS, "portal_timeout");
  Serial.println("[portal] closed; continuing weather update");
  web.stop();
}
