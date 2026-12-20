#include "Headless.h"
#include <WiFi.h>
#include <WebServer.h>
#include "HeadlessCore.h"
#include "TFT_eSPI.h"   // the shim — only used here for its TFT_WIDTH/TFT_HEIGHT macros

static const char* AP_SSID = "esp32_div";
static const char* AP_PASS = "12345678";
static WebServer server(80);

// ---- known nav-bar geometry, from ESP32-DIV.ino's layoutTouchNavBtns() ---
// FeatureUI::FOOTER_H (utils.h) = 34  ->  TOUCH_NAV_BAR_H = (34*4)/5 = 27.
// Screen is TFT_WIDTH x TFT_HEIGHT (240x320) for TFT_ROTATION 0 or 2 (both
// keep width < height). If that geometry changes in the .ino later, these
// five constants need updating to match — they're independent of it, not
// read from it.
static const int16_t NAV_BAR_H    = 27;
static const int16_t NAV_CELL_W   = TFT_WIDTH / 5;                // 48
static const int16_t NAV_BAR_Y    = TFT_HEIGHT - NAV_BAR_H;        // 293
static const int16_t NAV_CENTER_Y = NAV_BAR_Y + NAV_BAR_H / 2;     // ~306

enum NavSlot { NAV_LEFT = 0, NAV_DOWN = 1, NAV_SELECT = 2, NAV_UP = 3, NAV_RIGHT = 4 };

static void tapNavSlot(int slot) {
  int16_t cx = slot * NAV_CELL_W + NAV_CELL_W / 2;
  headless.pushTouch(cx, NAV_CENTER_Y, true);
}
static void releaseTouch() { headless.pushTouch(0, 0, false); }

static bool wordIsNav(const String& w) {
  return w == "left" || w == "down" || w == "select" || w == "ok" || w == "enter" || w == "up" || w == "right";
}
static void handleNavWord(const String& word) {
  String w = word; w.trim(); w.toLowerCase();
  if (w == "left") tapNavSlot(NAV_LEFT);
  else if (w == "down") tapNavSlot(NAV_DOWN);
  else if (w == "select" || w == "ok" || w == "enter") tapNavSlot(NAV_SELECT);
  else if (w == "up") tapNavSlot(NAV_UP);
  else if (w == "right") tapNavSlot(NAV_RIGHT);
  else return;
  delay(120);
  releaseTouch();
}

// ---- status / serial CLI -------------------------------------------------
static bool watchMode = false;

static void printStatus() {
  Serial.printf("--- frame #%u (%u marks) ---\n", (unsigned)headless.frameId(), (unsigned)headless.markCount());
  for (size_t i = 0; i < headless.markCount(); i++) {
    const HcMark& m = headless.mark(i);
    if (m.kind == HC_MARK_TEXT && m.text[0]) {
      Serial.printf("  [%2u] text @(%d,%d): %s\n", (unsigned)i, m.x, m.y, m.text);
    }
  }
  Serial.printf("uptime: %lus\n", (unsigned long)headless.uptimeSeconds());
}

static void handleSerialCommand(String cmd) {
  cmd.trim();
  if (cmd.length() == 0) return;
  String lc = cmd; lc.toLowerCase();

  if (lc == "help" || lc == "?") {
    Serial.println(F(
      "Commands:\n"
      "  help                      this list\n"
      "  status                    current screen's text, frame #, uptime\n"
      "  up / down / left / right / select   press that nav button\n"
      "  tap <x> <y>               tap raw screen coordinate (0-239, 0-319)\n"
      "  log                       dump recent event log\n"
      "  watch on|off              auto-print status on every new frame\n"
      "  wifi                      show AP SSID/IP/client count\n"
      "  reboot                    restart the board"));
  } else if (lc == "status") {
    printStatus();
  } else if (lc == "log") {
    for (size_t i = 0; i < headless.logCount(); i++) Serial.println(headless.logLine(i));
  } else if (lc == "wifi") {
    Serial.printf("SSID: %s  IP: %s  clients: %d\n", AP_SSID, WiFi.softAPIP().toString().c_str(), WiFi.softAPgetStationNum());
  } else if (lc == "reboot") {
    Serial.println("Rebooting...");
    delay(200);
    ESP.restart();
  } else if (lc.startsWith("watch")) {
    watchMode = lc.endsWith("on");
    Serial.printf("watch %s\n", watchMode ? "on" : "off");
  } else if (lc.startsWith("tap ")) {
    int sp = cmd.indexOf(' ', 4);
    if (sp > 0) {
      int16_t x = cmd.substring(4, sp).toInt();
      int16_t y = cmd.substring(sp + 1).toInt();
      headless.pushTouch(x, y, true);
      delay(120);
      releaseTouch();
      Serial.printf("tapped (%d,%d)\n", x, y);
    } else {
      Serial.println("usage: tap <x> <y>");
    }
  } else if (wordIsNav(lc)) {
    handleNavWord(lc);
  } else {
    Serial.println("Unknown command. Type 'help'.");
  }
}

// ---- Web UI ---------------------------------------------------------------
static void handleRoot() {
  String html = R"HTML(<!DOCTYPE html><html><head>
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32-DIV Headless</title>
<style>
  body{font-family:monospace;background:#111;color:#0f0;margin:0;padding:10px}
  #mirror{width:100%;max-width:360px;border:1px solid #333;touch-action:none;background:#000}
  .navrow{display:flex;gap:6px;margin:8px 0}
  button{flex:1;background:#222;color:#0f0;border:1px solid #0f0;padding:14px;font-size:16px;border-radius:5px}
  button:active{background:#0f0;color:#000}
  input{background:#222;color:#0f0;border:1px solid #0f0;padding:8px;width:70%;font-family:monospace}
  #log{height:140px;overflow-y:scroll;font-size:11px;border:1px solid #333;padding:5px;margin-top:8px}
</style></head><body>
<h3>ESP32-DIV — headless</h3>
<svg id="mirror" viewBox="0 0 240 320"></svg>
<div class="navrow">
  <button onclick="nav('left')">&#8592;</button>
  <button onclick="nav('up')">&#8593;</button>
  <button onclick="nav('down')">&#8595;</button>
  <button onclick="nav('right')">&#8594;</button>
</div>
<div class="navrow"><button onclick="nav('select')" style="flex:2">SELECT</button></div>
<div class="navrow">
  <input id="cmd" placeholder="serial command, e.g. help">
  <button onclick="sendCmd()" style="flex:1">SEND</button>
</div>
<div id="log"></div>
<script>
const svg = document.getElementById('mirror');
function nav(dir){ fetch('/api/nav?dir='+dir, {method:'POST'}); }
function sendCmd(){
  const v = document.getElementById('cmd').value;
  document.getElementById('cmd').value = '';
  fetch('/api/cmd', {method:'POST', body:v});
}
function svgPoint(evt){
  const pt = svg.createSVGPoint();
  pt.x = evt.clientX; pt.y = evt.clientY;
  return pt.matrixTransform(svg.getScreenCTM().inverse());
}
svg.addEventListener('pointerdown', e => {
  const p = svgPoint(e);
  fetch('/api/tap?x='+Math.round(p.x)+'&y='+Math.round(p.y)+'&down=1', {method:'POST'});
});
svg.addEventListener('pointerup', () => { fetch('/api/tap?down=0', {method:'POST'}); });
function refresh(){
  fetch('/api/state').then(r=>r.json()).then(d=>{
    let s = '';
    (d.marks||[]).forEach(m=>{
      if (m.kind===1) s += `<rect x="${m.x}" y="${m.y}" width="${m.w}" height="${m.h}" fill="none" stroke="#0f0" stroke-width="1"/>`;
      else s += `<text x="${m.x}" y="${m.y+8}" fill="#0f0" font-size="9">${(m.text||'').replace(/&/g,'&amp;').replace(/</g,'&lt;')}</text>`;
    });
    svg.innerHTML = s;
    document.getElementById('log').innerHTML = (d.log||[]).join('<br>');
  }).catch(()=>{});
}
setInterval(refresh, 700); refresh();
</script></body></html>)HTML";
  server.send(200, "text/html", html);
}

static void handleApiState() {
  String json = "{\"marks\":[";
  for (size_t i = 0; i < headless.markCount(); i++) {
    const HcMark& m = headless.mark(i);
    if (i) json += ",";
    json += "{\"kind\":" + String((int)m.kind) + ",\"x\":" + String(m.x) + ",\"y\":" + String(m.y) +
            ",\"w\":" + String(m.w) + ",\"h\":" + String(m.h) + ",\"text\":\"";
    for (const char* p = m.text; *p; p++) {
      if (*p == '"' || *p == '\\') json += '\\';
      json += *p;
    }
    json += "\"}";
  }
  json += "],\"log\":[";
  for (size_t i = 0; i < headless.logCount(); i++) {
    if (i) json += ",";
    json += "\"" + String(headless.logLine(i)) + "\"";
  }
  json += "]}";
  server.send(200, "application/json", json);
}

static void handleApiTap() {
  bool down = server.hasArg("down") ? (server.arg("down").toInt() != 0) : true;
  int16_t x = server.hasArg("x") ? server.arg("x").toInt() : 0;
  int16_t y = server.hasArg("y") ? server.arg("y").toInt() : 0;
  headless.pushTouch(x, y, down);
  server.send(200, "text/plain", "ok");
}

static void handleApiNav() {
  handleNavWord(server.arg("dir"));
  server.send(200, "text/plain", "ok");
}

static void handleApiCmd() {
  handleSerialCommand(server.arg("plain"));
  server.send(200, "text/plain", "ok");
}

// ---- lifecycle --------------------------------------------------------
static String serialBuf;
static uint32_t lastSeenFrame = 0;

void headlessSetup() {
  Serial.begin(115200);
  delay(200);
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.println();
  Serial.println(F("==== ESP32-DIV HEADLESS ===="));
  Serial.printf("AP SSID : %s\n", AP_SSID);
  Serial.printf("AP pass : %s\n", AP_PASS);
  Serial.print("Web UI  : http://"); Serial.println(WiFi.softAPIP());
  Serial.println(F("Serial  : type 'help'"));
  Serial.println(F("============================"));

  server.on("/", handleRoot);
  server.on("/api/state", HTTP_GET, handleApiState);
  server.on("/api/tap", HTTP_POST, handleApiTap);
  server.on("/api/nav", HTTP_POST, handleApiNav);
  server.on("/api/cmd", HTTP_POST, handleApiCmd);
  server.begin();
  headless.log("[headless] Wi-Fi AP + web UI + serial CLI up");
}

void headlessLoop() {
  server.handleClient();

  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (serialBuf.length()) handleSerialCommand(serialBuf);
      serialBuf = "";
    } else if (serialBuf.length() < 120) {
      serialBuf += c;
    }
  }

  if (watchMode && headless.frameId() != lastSeenFrame) {
    lastSeenFrame = headless.frameId();
    printStatus();
  }
}
