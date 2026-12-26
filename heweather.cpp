#include "weather_icons.h"
#include <ESP8266WiFi.h>
#include <WiFiClient.h>
#include <cstring>
#include <cstdlib>
#include "heweather.h"
//#define debug 1;
//#define debug2 1;

extern float global_voltage;

heweatherclient::heweatherclient(const char* Serverurl,const char* langstring)
{
  server=Serverurl;
  lang=langstring;
  }
byte heweatherclient::getMeteoconIcon(int weathercodeindex) {
  return weatherIcon(weathercodeindex);
}

void heweatherclient::whitespace(char c) {
  ////Serial.println("whitespace");
}

void heweatherclient::startDocument() {
  ////Serial.println("start document");
}

void heweatherclient::key(String key) {
   currentKey=key;
  
  //Serial.println("key: " + key);
}

void heweatherclient::value(String value) {
if(currentParent=="now")
{
  if(currentKey=="cond") now_cond=value;
  if(currentKey=="cond_index") 
  {
    now_cond_index=value;
   if(value.toInt()>=19&&value.toInt()<=40)  rain=1;
  }
  if(currentKey=="hum") now_hum=value;
  if(currentKey=="tmp") now_tmp=value;
  if(currentKey=="dir") now_dir=value;
  if(currentKey=="sc") now_sc=value;

  if(currentKey=="fl") now_fl=value;
  if(currentKey=="pcpn") now_pcpn=value;
  if(currentKey=="vis") now_vis=value;
  if(currentKey=="pres") now_pres=value;


  
  }
if(currentParent=="today")
{
  if(currentKey=="cond_d") today_cond_d=value;
  if(currentKey=="cond_d_index") {today_cond_d_index=value;if(value.toInt()>=19&&value.toInt()<=40)  rain=1;}
  if(currentKey=="cond_n") today_cond_n=value;
  if(currentKey=="cond_n_index") {today_cond_n_index=value;if(value.toInt()>=19&&value.toInt()<=40)  rain=1;}
  if(currentKey=="tmpmax") today_tmp_max=value;
  if(currentKey=="tmpmin") today_tmp_min=value;
  if(currentKey=="txt_d") today_txt_d=value;
  if(currentKey=="txt_n") today_txt_n=value;
  }

if(currentParent=="tomorrow")
{
  if(currentKey=="cond_d") tomorrow_cond_d=value;
  if(currentKey=="cond_d_index") {tomorrow_cond_d_index=value;if(value.toInt()>=19&&value.toInt()<=40)  rain=1;}
    
  if(currentKey=="cond_n") tomorrow_cond_n=value;
  if(currentKey=="cond_n_index") tomorrow_cond_n_index=value;
  if(currentKey=="tmpmax") tomorrow_tmp_max=value;
  if(currentKey=="tmpmin") tomorrow_tmp_min=value;
  if(currentKey=="txt_d") tomorrow_txt_d=value;
  if(currentKey=="txt_n") tomorrow_txt_n=value;
  }

if(currentParent=="thedayaftertomorrow")
{
  if(currentKey=="cond_d") thedayaftertomorrow_cond_d=value;
  if(currentKey=="cond_d_index") thedayaftertomorrow_cond_d_index=value;
   
  if(currentKey=="cond_n") thedayaftertomorrow_cond_n=value;
  if(currentKey=="cond_n_index") thedayaftertomorrow_cond_n_index=value;
  if(currentKey=="tmpmax") thedayaftertomorrow_tmp_max=value;
  if(currentKey=="tmpmin") thedayaftertomorrow_tmp_min=value;
  }
if(currentParent=="daily")
{
  if(currentKey=="tmin") tmin_array=value;
  if(currentKey=="tmax") tmax_array=value;
   
  if(currentKey=="code_d_index") code_d_array=value;
  if(currentKey=="code_n_index") code_n_array=value;
  if(currentKey=="text_d") text_d_array=value;
  if(currentKey=="text_n") text_n_array=value;

  if(currentKey=="day") date_array=value;
  if(currentKey=="week") week_array=value;
  }

  
 if(currentKey=="aqi") aqi=value;
 long aqiint = aqi.toInt();
 if(aqiint<=50) {aqitext="Excellent";airconditionbits_index=0;}
 else if(aqiint>50&&aqiint<=100){ aqitext="Good";airconditionbits_index=1;}
 else if(aqiint>100&&aqiint<=150) {aqitext="Lightly Polluted";airconditionbits_index=2;}
 else if(aqiint>150&&aqiint<=200) {aqitext="Moderately Polluted";airconditionbits_index=3;}
 else if(aqiint>250&&aqiint<=300) {aqitext="Heavily Polluted";airconditionbits_index=4;}
 else {aqitext="Severely Poluuted";airconditionbits_index=5;}
 if(currentKey=="co") co=value;
 if(currentKey=="no2") no2=value;
 if(currentKey=="o3") o3=value;
 if(currentKey=="pm10") pm10=value;
 if(currentKey=="pm25") pm25=value;
 if(currentKey=="so2") so2=value;
 if(currentKey=="city") citystr=value;
 if(currentKey=="date") date=value;
   if(currentKey=="qlty") qlty=value;
   if(currentKey=="message") message=value;
   if(currentKey=="year") year=value;
   if(currentKey=="nongli") nongli=value;
   if(currentKey=="t") t=value;
   if(currentKey=="status") unknown=value;

}

void heweatherclient::endArray() {
  ////Serial.println("end array. ");
}

void heweatherclient::endObject() {
  ////Serial.println("end object. ");
  currentParent="";
}

void heweatherclient::endDocument() {
  documentComplete = true;
}

void heweatherclient::startArray() {
   ////Serial.println("start array. ");
}

void heweatherclient::startObject() {
   ////Serial.println("start object. ");
     currentParent = currentKey;
}
namespace {
String formEncode(const String& input) {
  const char hex[] = "0123456789ABCDEF";
  String output;
  for (unsigned int i=0; i<input.length(); ++i) {
    const uint8_t c = input[i];
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
        (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.') output += char(c);
    else { output += '%'; output += hex[c >> 4]; output += hex[c & 15]; }
  }
  return output;
}
}

void heweatherclient::update()
{
  timeout = true;
  documentComplete = false;
  currentKey = currentParent = "";
  now_cond_index = now_tmp = tmin_array = tmax_array = "";
  rain = false;
  String url(server);
  if (!url.startsWith("http://") && !url.startsWith("https://")) url = "https://" + url;
  const int authority = url.indexOf("://") + 3;
  const int path = url.indexOf('/', authority);
  if (path < 0) url += "/weather.php";
  else if (path == int(url.length()) - 1) url += "weather.php";

  WiFiClient plain;
  BearSSL::WiFiClientSecure secure;
  // Preserve the legacy pinned server certificate; remove invalid placeholder
  // client certificates and the unnecessary max-fragment-length probe.
  static const uint8_t fingerprint[20] = {
    0x20,0xb4,0x42,0xb3,0x08,0xc9,0x53,0x30,0x75,0x7f,
    0xdc,0x8d,0x94,0xf4,0x94,0x3b,0x03,0x8a,0x96,0x46
  };
  secure.setFingerprint(fingerprint);
  secure.setTimeout(5000);
  WiFiClient& client = url.startsWith("https://") ? static_cast<WiFiClient&>(secure) : plain;
  HTTPClient http;
  http.useHTTP10(true); // Request an unchunked, connection-close response.
  http.setReuse(false);
  http.setTimeout(5000);
  const char* headers[] = {"Transfer-Encoding"};
  http.collectHeaders(headers, 1);
  if (!http.begin(client, url)) return;
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  const String body = "lut1=" + formEncode(city) + "&lut2=" + formEncode(lang) +
    "&lut3=" + formEncode(client_name) + "&lut4=" + String(ESP.getChipId()) +
    "&voltage=" + String(global_voltage) + "&bssid=" + formEncode(bssid) +
    "&ssid=" + formEncode(ssid) + "&epd_type=" + formEncode(epd_type);
  const uint32_t started = millis();
  const int status = http.POST(body);
  Serial.printf("[weather] HTTP=%d length=%d heap=%u\n", status, http.getSize(), ESP.getFreeHeap());
  if (status != HTTP_CODE_OK || http.getSize() > 16384 ||
      http.header("Transfer-Encoding").length() > 0) { http.end(); return; }
  JsonStreamingParser parser;
  parser.setListener(this);
  WiFiClient* stream = http.getStreamPtr();
  int received = 0;
  const int expected = http.getSize();
  while (millis() - started < 30000 && received < 16384 && !documentComplete &&
         (stream->connected() || stream->available())) {
    // Read a bounded batch so a continuously transmitting server cannot bypass
    // the total request deadline or the watchdog yield.
    for (int n=0; n<256 && stream->available() && received<16384 && !documentComplete; ++n) {
      parser.parse(char(stream->read()));
      ++received;
    }
    if (expected >= 0 && received >= expected) break;
    delay(1);
  }
  timeout = !(documentComplete && now_tmp.length() && now_cond_index.length() &&
              tmin_array.length() && tmax_array.length());
  Serial.printf("[weather] bytes=%d complete=%u valid=%u\n", received, documentComplete, !timeout);
  http.end();
}
