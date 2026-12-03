/** 
 * Web http/https/UDP/TCP servers
 */

#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include "ESPmDNS.h"
#include <PsychicHttp.h>
#include "AsyncUDP.h"
#include <ArduinoJson.h>

#include "config.h"
#include "defines.h"
#include "html.cpp"
#include "webservers.h"

extern Preferences config;
extern String processor(const String &var);
extern bool flagRestart;
extern volatile uint8_t ph_hop;
extern volatile bool ph_test;
extern volatile bool ph_debug;
extern volatile uint8_t ph_preamble;
extern void ph_setup_sync();
extern bool got2ndRadio;
extern void fatal_error(const char * err);
extern void printNetInfo();

PsychicHttpServer webServer(80); // for config page & and link'ed files
PsychicWebSocketHandler websocketHandler; // for map page
int16_t WSopenClients = 0;
QueueHandle_t nmeaSentences;  // queue for NMEA sentences (AIS & GPS).  +1 for null terminator.  Each sentence is a complete NMEA sentence with checksum, CRLF and null termination .  Sentences are sent to UDP, TCP, Serial and terminal (NOT to map!). Size is less than min network packet (1200bytes)

AsyncUDP UDPserver; // UDP server
WiFiServer TCPserver; // TCP server
// handle up to 4 clients (ESP32 resource limited)
static constexpr size_t TCP_MAX_CLIENTS = 4;
static WiFiClient TCPclients[TCP_MAX_CLIENTS];

String errStr = ""; // error string from web page POST


// called by web server index.html template to fill variables in page template with current settings
String processor(const String &var)
{
  if (var.equals("VERSION"))
    return VERSION;
  else if (var.equals("nSSID"))
    return config.getString("nSSID");
  else if (var.equals("nPASSW"))
    return config.getString("nPASSW");
  else if (var.equals("aSSID"))
    return config.getString("aSSID");
  else if (var.equals("aIP"))
    return IPAddress(config.getUInt("aIP")).toString();
  else if (var.equals("aPASSW"))
    return config.getString("aPASSW");
  else if (var.equals("aSUBNET"))
    return IPAddress(config.getUInt("aSUBNET")).toString();
  else if (var.equals("NMEA_PORT"))
    return String(config.getUInt("NMEA_PORT"));
  else if (var.equals("GEO"))
    return String(config.getUInt("GPS") == GPS_WEB); // true if geolocation is enabled
  else if (var.startsWith("B"))
  {
    if (var.endsWith(String(config.getUInt("NMEA_BAUD"))))
      return "selected";
  }
  else if (var.startsWith("IB"))
  {
    if (var.endsWith(String(config.getUInt("NMEAIN_BAUD"))))
      return "selected";
  }
  else if (var.startsWith("GP"))
  {
    if (var.endsWith(String(config.getUInt("GPS"))))
      return "selected";
  }
  else if (var.startsWith("P"))
  {
    if (var.substring(1) == String(config.getUInt("PREAMBLE")))
      return "selected";
  }
  else if (var.equals("HOPCH"))
    return got2ndRadio ? "none" : "block";
  else if (var.startsWith("H"))
  {
    if (var.substring(1) == String(config.getUInt("HOP")))
      return "selected";
  }
  else if (var.equals("ERR"))
    return errStr.isEmpty() ? "none" : "block";
  else if (var.equals("ERRSTR"))
    return errStr;
  else if (var.equals("TEST"))
    return config.getBool("TEST") ? "checked" : "";
  else if (var.equals("DEBUG"))
    return config.getBool("DEBUG") ? "checked" : "";
  else if (var.equals("URL"))
    return  WiFi.softAPIP().toString(); // return the access point IP address (can't be network IP as not allowed) for the web page
  else if (var.equals("LOCALCNCT"))
    return String(WiFi.status() == WL_CONNECTED ? "" : "NOT");
  else if (var.equals("LOCALIP"))
    return String(WiFi.status() == WL_CONNECTED ? " at http://" + WiFi.localIP().toString() : "");
  else if (var.equals("CPA"))
    return String(config.getFloat("CPA"));
  else if (var.equals("MAPSIZE"))
    return String(config.getUInt("MAPSIZE"));

  return "";
}

static esp_err_t sendTemplate(PsychicRequest *request, const char *contentType, const char *content)
{
  PsychicStreamResponse response(request->response(), contentType);
  response.beginSend();
  TemplatePrinter printer(response, [](Print &output, const char *parameter) {
    output.print(processor(String(parameter)));
    return true;
  });
  printer.print(content);
  printer.flush();
  return response.endSend();
}

static esp_err_t updateConfig(PsychicRequest *request, PsychicResponse *)
{
  errStr = "";
  request->loadParams();
  bool tempTest = request->hasParam("TEST", true);
  bool tempDebug = request->hasParam("DEBUG", true);
  const char *fields[] = {"nSSID", "nPASSW", "aSSID", "aPASSW", "aIP", "aSUBNET", "NMEA_PORT", "NMEA_BAUD", "NMEAIN_BAUD", "GPS", "PREAMBLE", "HOP"};

  for (const char *field : fields) {
    PsychicWebParameter *param = request->getParam(field, true);
    if (!param)
      continue;

    String name = field;
    String value = param->value();
    if (name == "nSSID" || name == "aSSID") {
      if (value.length() <= MAX_SSID_LEN && value.length() >= MIN_SSID_LEN) {
        config.putString(name.c_str(), value);
        flagRestart = true;
      } else
        errStr = name == "nSSID" ? "Network SSID too long" : "Access point SSID too long";
    } else if (name == "nPASSW" || name == "aPASSW") {
      if (value.length() <= MAX_PASSW_LEN) {
        config.putString(name.c_str(), value);
        flagRestart = true;
      } else
        errStr = name == "nPASSW" ? "Network password too long" : "Access point password too long";
    } else if (name == "aIP" || name == "aSUBNET") {
      IPAddress address;
      if (address.fromString(value)) {
        config.putUInt(name.c_str(), static_cast<uint32_t>(address));
        flagRestart = true;
      } else
        errStr = name == "aIP" ? "Invalid Access Point IP address format" : "Invalid Access Point Subnet Mask format";
    } else if (name == "NMEA_PORT") {
      int port = value.toInt();
      if (port > 0 && port <= 65535) {
        config.putUInt("NMEA_PORT", port);
        flagRestart = true;
      } else
        errStr = "Invalid NMEA Port number";
    } else if (name == "NMEA_BAUD" || name == "NMEAIN_BAUD") {
      uint32_t baud = value.toInt();
      if (baud == 48 || baud == 96 || baud == 384 || baud == 576 || baud == 1152) {
        config.putUInt(name.c_str(), baud);
        if (name == "NMEA_BAUD")
          Serial.begin(baud * 100);
        else
          Serial1.begin(baud * 100, SERIAL_8N1, SERIAL1_RXPIN, SERIAL1_TXPIN);
      } else
        errStr = name == "NMEA_BAUD" ? "Invalid NMEA output baud rate" : "Invalid NMEA input baud rate";
    } else if (name == "GPS") {
      uint32_t gps = value.toInt();
      if (gps < GPS_MAX) {
        config.putUInt(name.c_str(), gps);
      } else
        errStr = "Invalid GPS source specified";
    } else if (name == "PREAMBLE") {
      uint32_t preamble = value.toInt();
      if (preamble == 4 || preamble == 8 || preamble == 12 || preamble == 16 || preamble == 20) {
        config.putUInt("PREAMBLE", preamble);
        ph_preamble = preamble;
        ph_setup_sync();
      } else
        errStr = "Invalid preamble length";
    } else if (name == "HOP") {
      uint32_t hopMode = value.toInt();
      if (hopMode < HOP_MAX) {
        config.putUInt("HOP", hopMode);
        ph_hop = hopMode;
      } else
        errStr = "Invalid channel mode";
    }
  }

  if (errStr.isEmpty()) {
    flagRestart = flagRestart || (tempTest != config.getBool("TEST"));
    config.putBool("TEST", tempTest);
    ph_test = tempTest;
    config.putBool("DEBUG", tempDebug);
    ph_debug = tempDebug;
  } else {
    errStr = "ERROR: " + errStr;
    if (config.getBool("DEBUG")) Serial.println(errStr + "\n");
  }

  return sendTemplate(request, "text/html", index_html);
}

static esp_err_t updateMapSettings(PsychicRequest *request, PsychicResponse *)
{
  request->loadParams();
  bool valid = true;
  PsychicWebParameter *cpaParam = request->getParam("CPA", true);
  PsychicWebParameter *mapSizeParam = request->getParam("MAPSIZE", true);
  float cpa = config.getFloat("CPA");
  int mapSize = config.getUInt("MAPSIZE");

  if (cpaParam) {
    cpa = cpaParam->value().toFloat();
    valid = valid && cpa >= 0.01 && cpa < 20;
  }
  if (mapSizeParam) {
    mapSize = mapSizeParam->value().toInt();
    valid = valid && mapSize >= 1 && mapSize <= 20;
  }

  errStr = "";
  if (!valid) {
    errStr = "ERROR: Invalid map settings received";
    if (config.getBool("DEBUG"))
      Serial.println("Invalid map settings received");
  } else {
    if (cpaParam)
      config.putFloat("CPA", cpa);
    if (mapSizeParam)
      config.putUInt("MAPSIZE", mapSize);
  }

  return request->response()->send(200, "text/plain", "OK");
}

void webServers_setup()
{
  if (!(nmeaSentences = xQueueCreate(MAX_NMEA_QUEUE_LEN, NMEA_MAX_SENTENCE_LEN + 1)))  // queue for NMEA sentences 
    fatal_error("Unable to create NMEA sentence queue"); // bail...
  
  errStr = ""; // remove any web errors after a restart!
  
  // setup WiFi
  WiFi.setHostname("AISWIFI");
  WiFi.mode(WIFI_MODE_APSTA);
  IPAddress apIp = IPAddress(config.getUInt("aIP"));
  IPAddress apSubnet = IPAddress(config.getUInt("aSUBNET"));
  WiFi.softAPConfig(apIp, apIp, apSubnet);
  WiFi.softAP(config.getString("aSSID").c_str(), config.getString("aPASSW").c_str());
  // https://github.com/wellenvogel/esp32-nmea2000/commit/e2fdaf630f8249b5f030cf073750a322eec9dc40
  esp_wifi_set_bandwidth(WIFI_IF_AP, WIFI_BW_HT20); // limit AP bandwidth to 20MHz to avoid UDP packet loss on broadcast
  esp_wifi_set_ps(WIFI_PS_NONE); // disable power saving mode for AP & STA - otherwise we get dropped packets on the UDP broadcast!
  if (config.getBool("DEBUG"))
    Serial.printf("\n==================\nAIS v%s Startup\n==================\n\nActivating WiFi :\n  Access point %s started.\n", VERSION, config.getString("aSSID").c_str());

  // connect to users network if specified & avail.
  uint8_t timeout = 0; // default no network
  if (strlen(config.getString("nSSID").c_str())) {
    if (config.getBool("DEBUG"))
      Serial.printf("  Connecting to local network %s", config.getString("nSSID").c_str());
    timeout = NETWORK_TIMEOUT; // allow 5 seconds to connect to the local network
    WiFi.begin(config.getString("nSSID").c_str(), config.getString("nPASSW").c_str());
    while (timeout && WiFi.status() != WL_CONNECTED) {
      delay(250);
      if (config.getBool("DEBUG"))
        Serial.print(".");
      timeout--;
    }
    if (timeout) {
      if (config.getBool("DEBUG"))
        Serial.printf(" : IP is https://%s\n", WiFi.localIP().toString().c_str());
    } else {
      WiFi.disconnect();       // disconnect if we were unable to connect to the network
      WiFi.mode(WIFI_MODE_AP); // switch to Access Point mode only
      if (config.getBool("DEBUG"))
        Serial.print(" : unable to connect to local network, only Access Point AISWIFI available.\n");
    }
  }

  // Start mDNS
  if (WiFi.status() == WL_CONNECTED) {
      if (!MDNS.begin(DNS_NAME))
      Serial.println("  Error setting up mDNS responder!");
    else {
      MDNS.addService("http", "tcp", 80);
      MDNS.addService("https", "tcp", 443);
      Serial.printf("  mDNS responder started. Access device at https://%s.local\n", DNS_NAME);
    }
  }

  if (config.getBool("DEBUG"))
    printNetInfo();

    // HTTP (non-SSL) server endpoints
  webServer.on("/style.css", HTTP_GET, [](PsychicRequest *request, PsychicResponse *) {
    return request->response()->send(200, "text/css", style_css);
  });
  // config page ONLY on AP!
  webServer.on("/", HTTP_GET, [](PsychicRequest *request, PsychicResponse *) {
    return sendTemplate(request, "text/html", index_html);
  })->addFilter(ON_AP_FILTER);
  webServer.on("/", HTTP_POST, updateConfig)->addFilter(ON_AP_FILTER);
  
  webServer.on("/map", HTTP_GET, [](PsychicRequest *request, PsychicResponse *) {
    PsychicResponse response(request);
    return sendTemplate(request, "text/html", map_html);
  });
  webServer.on("/map", HTTP_POST, updateMapSettings);
  
  webServer.on("/map.js", HTTP_GET, [](PsychicRequest *request, PsychicResponse *) {
    PsychicResponse response(request);
//    response.addHeader("Connection", "close");
    return sendTemplate(request, "text/javascript", map_js);
  });

  // websocket endpoint
  // a websocket echo server
  //  npm install -g wscat
  //  wscat -c ws://psychic.local/ws
  websocketHandler.onOpen([](PsychicWebSocketClient* client) {
    Serial.printf("[socket] connection #%u connected from %s\n", client->socket(), client->remoteIP().toString().c_str());
    WSopenClients++;
    if (WSopenClients < 0) WSopenClients = INT8_MAX;

    client->sendMessage("Hello!"); });
  websocketHandler.onFrame([](PsychicWebSocketRequest* request, httpd_ws_frame_t* frame) {
    Serial.printf("[socket] #%d sent: %.*s\n", request->client()->socket(), frame->len, (char *)frame->payload);

    // this is a geolocation coord message from the map page (no other messages come from client)
    // NOT null terminated!  Construct NMEA sentence and add to nmea queue
    if (config.getUInt("GPS") == GPS_WEB) {
      JsonDocument doc;
      DeserializationError error =
          deserializeJson(doc, frame->payload, frame->len);

      if (error)
        return ESP_OK;

      JsonVariantConst longitude = doc["longitude"];
      JsonVariantConst latitude = doc["latitude"];
      JsonVariantConst speed = doc["speed"];
      JsonVariantConst heading = doc["heading"];
      JsonVariantConst date = doc["date"];
      JsonVariantConst time = doc["time"];

      if (!longitude.is<float>() ||
          !latitude.is<float>() ||
          !speed.is<float>() ||
          !heading.is<float>() ||
          !date.is<const char *>() ||
          !time.is<const char *>())
        return ESP_OK;

      float latitudeValue = latitude.as<float>();
      float longitudeValue = longitude.as<float>();
      float speedValue = speed.as<float>();
      float headingValue = heading.as<float>();

      if (!isfinite(latitudeValue) || latitudeValue < -90.0f || latitudeValue > 90.0f ||
          !isfinite(longitudeValue) || longitudeValue < -180.0f || longitudeValue > 180.0f ||
          !isfinite(speedValue) || speedValue < 0.0f ||
          !isfinite(headingValue) || headingValue < 0.0f || headingValue >= 360.0f)
        return ESP_OK;

      const char *timeValue = time.as<const char *>();
      const char *dateValue = date.as<const char *>();

      if (strlen(timeValue) < 9 || strlen(timeValue) > 12 ||
          strlen(dateValue) != 6)
        return ESP_OK;
      // use xQueue as we are not running in same task as main loop (which broadcasts NMEA sentences)
      char nmeaSentence[NMEA_MAX_SENTENCE_LEN + 1] = {0}; 
      int bufLen = snprintf(nmeaSentence, NMEA_MAX_SENTENCE_LEN + 1, "$GPRMC,%.*s,A,%.3f,%c,%.3f,%c,%.1f,%.1f,%.*s,,,A*00\r\n",
        10, (const char *)doc["time"], 
        abs((float)doc["latitude"]),
        doc["latitude"] >= 0 ? 'N' : 'S',
        abs((float)doc["longitude"]),
        doc["longitude"] >= 0 ? 'E' : 'W',
        (float)doc["speed"],
        (float)doc["heading"],
        6, (const char *)doc["date"]
        // + mag variation + direction
      );
      if (bufLen < 25 || bufLen >= NMEA_MAX_SENTENCE_LEN) 
        return ESP_OK; // sentence too long or didn't parse so bail
      // checksum the sentence
      uint8_t crc = 'G' ^ 'P' ^ 'R' ^ 'M' ^ 'C' ^ ',';
      for (int i = 7; i < bufLen - 5; i++) // stop before * chr
        crc ^= nmeaSentence[i];
      nmeaSentence[bufLen - 4] = nmea_hex[crc >> 4]; // add hex crc to sentence
      nmeaSentence[bufLen - 3] = nmea_hex[crc & 0x0f];

      // add $GPRMC sentence to queue
      xQueueSend(nmeaSentences, nmeaSentence, 0);
    }
    //send a throttle message if we're full
    if (!uxQueueSpacesAvailable(nmeaSentences))
      return request->reply("NMEA sentence queue full");
    return ESP_OK; 
  });
  websocketHandler.onClose([](PsychicWebSocketClient* client) 
    { 
      Serial.printf("[socket] connection #%u closed from %s\n", client->socket(), client->remoteIP().toString().c_str());
      WSopenClients--; 
      if (WSopenClients < 0) WSopenClients = 0;

    }
  );
  
  // websocket handler
  webServer.on("/ws", &websocketHandler);

  // only start servers AFTER all endpoint handlers defined!
  if (webServer.begin()) {
    if (config.getBool("DEBUG"))
      Serial.printf("  HTTP server started on network %s at http://%s/map port 443\n\n", config.getString("aSSID").c_str(), WiFi.softAPIP().toString().c_str());
  }

  TCPserver.begin(config.getUInt("NMEA_PORT")); // start the TCP server
}

void webServers_stop()
{
  webServer.end();
  TCPserver.end();          // stop TCP server
  UDPserver.close();      // stop UDP server
}

void WSsend(const char * message) {
  if (WSopenClients)
    websocketHandler.sendAll(message); // to any connected clients
}

void UDPsend(const char* sentence) {
  // UDP only broadcasts on one network at a time. TCPIP_ADAPTER_IF__MAX should broadcast on all (undocumented) but 
  // doesn't so we do them separately.
  UDPserver.broadcastTo(sentence, config.getUInt("NMEA_PORT"), TCPIP_ADAPTER_IF_AP); // broadcast on AP first
  if (WiFi.status() == WL_CONNECTED)
    UDPserver.broadcastTo(sentence, config.getUInt("NMEA_PORT"), TCPIP_ADAPTER_IF_STA); // broadcast on STA network if connected
}

void TCPsend(const char *message) {
  while (TCPserver.hasClient()) {
    WiFiClient newClient = TCPserver.accept();

    bool accepted = false;
    for (WiFiClient &client : TCPclients) {
      if (!client || !client.connected()) {
        client = newClient;
        accepted = true;
        break;
      }
    }

    if (!accepted)
      newClient.stop();
  }

  for (WiFiClient &client : TCPclients) {
    if (client) {
      if (!client.connected() || !client.print(message)) {
        client.stop();
        client = WiFiClient(); // reset the client object
      }
    }
  }
}

