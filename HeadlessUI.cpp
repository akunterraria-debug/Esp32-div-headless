#include "HeadlessUI.h"
#include "shared.h"

HeadlessTFT tft;

static WebServer server(80);
static DNSServer dnsServer;
static const char* apSSID = "esp32_div";
static const char* apPassword = "12345678";

static volatile int virtualButtonPin = -1;
static unsigned long virtualButtonReleaseTime = 0;

void HeadlessTFT::logLine(const char* s) {
  if (!s || !s[0]) return;
  if (screenLinesCount < 10) {
    strncpy(screenLines[screenLinesCount++], s, sizeof(screenLines[0]) - 1);
  }
  addLog(s);
}

void HeadlessTFT::addLog(const char* s) {
  if (!s || !s[0]) return;
  memmove(logBuffer + 1, logBuffer, sizeof(logBuffer) - sizeof(logBuffer[0]));
  strncpy(logBuffer[0], s, sizeof(logBuffer[0]) - 1);
}

static void handleRoot() {
  String html = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width, initial-scale=1">
<title>ESP32-DIV Headless</title>
<style>
body { font-family: monospace; background: #111; color: #0f0; margin: 0; padding: 10px; }
.box { border: 1px solid #333; padding: 10px; margin-bottom: 10px; border-radius: 5px; }
.btn { background: #222; color: #0f0; border: 1px solid #0f0; padding: 15px; margin: 5px; font-size: 18px; border-radius: 5px; width: 30%; }
.btn:active { background: #0f0; color: #000; }
.row { display: flex; justify-content: space-between; }
input { background: #222; color: #0f0; border: 1px solid #0f0; padding: 10px; width: 70%; }
</style></head><body>
<h2>ESP32-DIV Headless</h2>
<div class="box" id="screen">Loading...</div>
<div class="row">
  <button class="btn" onclick="sendAction('up')">UP</button>
  <button class="btn" onclick="sendAction('select')">SELECT</button>
  <button class="btn" onclick="sendAction('down')">DOWN</button>
</div>
<div class="row">
  <button class="btn" onclick="sendAction('left')">LEFT</button>
  <button class="btn" onclick="sendAction('home')">HOME</button>
  <button class="btn" onclick="sendAction('right')">RIGHT</button>
</div>
<div class="box">
  <input type="text" id="cmd" placeholder="Ketik perintah (cth: help)">
  <button class="btn" style="width:25%" onclick="sendCmd()">KIRIM</button>
</div>
<div class="box" id="log" style="height:150px; overflow-y:scroll; font-size:12px;"></div>
<script>
function sendAction(action) { fetch('/api/action?action=' + action, {method: 'POST'}); }
function sendCmd() {
  let cmd = document.getElementById('cmd').value;
  fetch('/api/cmd?cmd=' + encodeURIComponent(cmd), {method: 'POST'});
  document.getElementById('cmd').value = '';
}
function updateState() {
  fetch('/api/state').then(r => r.json()).then(data => {
    let html = '<b>' + data.title + '</b><br>';
    data.lines.forEach(l => html += l + '<br>');
    document.getElementById('screen').innerHTML = html;
    document.getElementById('log').innerHTML = data.log.join('<br>');
  }).catch(() => {});
}
setInterval(updateState, 1000); updateState();
</script></body></html>
)rawliteral";
  server.send(200, "text/html", html);
}

static void handleAction() {
  String action = server.arg("action");
  if (action == "up") virtualButtonPin = 7;
  else if (action == "down") virtualButtonPin = 5;
  else if (action == "left") virtualButtonPin = 3;
  else if (action == "right") virtualButtonPin = 4;
  else if (action == "select") virtualButtonPin = 6;
  else if (action == "home") virtualButtonPin = 6;
  
  virtualButtonReleaseTime = millis() + 150;
  server.send(200, "text/plain", "OK");
}

static void handleCmd() {
  String cmd = server.arg("cmd");
  tft.addLog(("CMD: " + cmd).c_str());
  server.send(200, "text/plain", "Executed: " + cmd);
}

static void handleState() {
  String json = "{";
  json += "\"title\":\"" + tft.currentScreenTitle + "\",";
  json += "\"lines\":[";
  for (int i = 0; i < tft.screenLinesCount; i++) {
    json += "\"" + String(tft.screenLines[i]) + "\"";
    if (i < tft.screenLinesCount - 1) json += ",";
  }
  json += "],\"log\":[";
  int logCount = 0;
  for (int i = 0; i < 20; i++) {
    if (strlen(tft.logBuffer[i]) > 0) {
      json += "\"" + String(tft.logBuffer[i]) + "\"";
      logCount++;
      if (logCount < 20 && i < 19 && strlen(tft.logBuffer[i+1]) > 0) json += ",";
    }
  }
  json += "]}";
  server.send(200, "application/json", json);
}

void headlessInit() {
  Serial.println("\n========================================");
  Serial.println("  ESP32-DIV HEADLESS MODE ACTIVATED");
  Serial.println("========================================");
  Serial.print("Wi-Fi AP SSID : "); Serial.println(apSSID);
  Serial.print("Wi-Fi Password: "); Serial.println(apPassword);
  Serial.println("Web UI URL    : http://192.168.4.1");
  Serial.println("Serial CLI    : Ketik 'help' untuk daftar perintah.");
  Serial.println("========================================\n");

  WiFi.softAP(apSSID, apPassword);
  delay(100);
  dnsServer.start(53, "*", WiFi.softAPIP());
  
  server.on("/", handleRoot);
  server.on("/api/action", HTTP_POST, handleAction);
  server.on("/api/cmd", HTTP_POST, handleCmd);
  server.on("/api/state", HTTP_GET, handleState);
  server.begin();
  Serial.println("[HEADLESS] HTTP server started.");
}

void headlessLoop() {
  dnsServer.processNextRequest();
  server.handleClient();

  if (Serial.available()) {
    static String input = "";
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (input.length() > 0) {
        tft.addLog(("SERIAL: " + input).c_str());
        String cmd = input;
        cmd.trim();
        
        if (cmd.equalsIgnoreCase("help")) {
          Serial.println("Commands: help, status, menu, up, down, left, right, select, home, log, reboot");
        } else if (cmd.equalsIgnoreCase("status")) {
          Serial.println("Title: " + tft.currentScreenTitle);
          for (int i = 0; i < tft.screenLinesCount; i++) Serial.println(tft.screenLines[i]);
        } else if (cmd.equalsIgnoreCase("up")) virtualButtonPin = 7;
        else if (cmd.equalsIgnoreCase("down")) virtualButtonPin = 5;
        else if (cmd.equalsIgnoreCase("left")) virtualButtonPin = 3;
        else if (cmd.equalsIgnoreCase("right")) virtualButtonPin = 4;
        else if (cmd.equalsIgnoreCase("select")) virtualButtonPin = 6;
        else if (cmd.equalsIgnoreCase("reboot")) ESP.restart();
        else Serial.println("Unknown command. Type 'help'.");
        
        virtualButtonReleaseTime = millis() + 150;
      }
      input = "";
    } else {
      input += c;
    }
  }

  if (virtualButtonPin != -1 && millis() > virtualButtonReleaseTime) {
    virtualButtonPin = -1;
  }
}

void headlessUpdateMenuState() {
  tft.currentScreenTitle = "Main Menu";
  tft.clearScreen();
  tft.logLine("WiFi");
  tft.logLine("2.4GHz");
  tft.logLine("More");
  tft.logLine("Settings");
  tft.logLine("Bluetooth");
  tft.logLine("SubGHz");
  tft.logLine("Tools");
  tft.logLine("About");
}

bool headlessGetVirtualButton(int buttonPin) {
  return (virtualButtonPin == buttonPin);
}