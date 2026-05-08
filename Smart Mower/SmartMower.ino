#include <WiFi.h>
#include <WebServer.h>

// YOUR HOTSPOT DETAILS
const char* ssid = "Andrei Piso WiFi 5G"; 
const char* pass = "raprap19";

WebServer server(80);

// REVISED Safe Pin Definitions (Avoiding Strapping Pins 2, 12, 15)
const int RPWM = 25;      // Forward (Moved from 12 to 25)
const int LPWM = 26;      // Backward (Moved from 14 to 26)
const int RELAY_PIN = 27; // Cutter 
// LED_PIN (GPIO 2) removed to prevent boot/upload conflicts

// Variables
int currentSpeed = 255;
unsigned long lastCommunicationTime = 0;
const unsigned long TIMEOUT_MS = 2000; // 2 seconds safety cutoff

// HTML/CSS/JS Interface remains the same
const char HTML_CONTENT[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>Smart Mower Pro</title>
  <meta name="viewport" content="width=device-width, initial-scale=1, user-scalable=no">
  <style>
    body { font-family: Arial; text-align: center; background-color: #1a1a1a; color: #eee; margin: 0; padding: 0; user-select: none; touch-action: none; overflow: hidden; }
    h1 { color: #4CAF50; margin-top: 15px; font-size: 22px; }
    .container { display: flex; flex-direction: column; align-items: center; justify-content: center; height: 90vh; }
    .btn { display: inline-block; width: 150px; padding: 20px; font-size: 18px; margin: 10px; cursor: pointer; border: none; border-radius: 12px; color: white; font-weight: bold; box-shadow: 0 4px #222; }
    .btn:active { transform: translateY(4px); box-shadow: none; }
    .forward { background-color: #4CAF50; }
    .backward { background-color: #ff9800; }
    .cutter-on { background-color: #e91e63; }
    .cutter-off { background-color: #607d8b; }
    .slider { width: 80%; height: 35px; margin: 20px 0; }
    .status-bar { font-size: 12px; color: #888; position: fixed; bottom: 10px; width: 100%; }
  </style>
</head>
<body>
  <h1>Smart Mower Controller</h1>
  <div class="container">
    <h3>Speed: <span id="val">100</span>%</h3>
    <input type="range" min="0" max="255" value="255" class="slider" oninput="setSpeed(this.value)">
    
    <div>
      <button class="btn forward" onmousedown="drive(1)" onmouseup="drive(0)" ontouchstart="drive(1)" ontouchend="drive(0)">FORWARD</button>
      <br>
      <button class="btn backward" onmousedown="drive(-1)" onmouseup="drive(0)" ontouchstart="drive(-1)" ontouchend="drive(0)">REVERSE</button>
    </div>

    <hr style="width:80%; border:0.5px solid #333; margin:20px;">
    
    <div>
      <button class="btn cutter-on" onclick="action('cutter=on')">CUTTER ON</button>
      <button class="btn cutter-off" onclick="action('cutter=off')">CUTTER OFF</button>
    </div>
  </div>
  <div class="status-bar" id="stat">System Ready</div>

  <script>
    let activeSpeed = 255;
    function setSpeed(v) { 
      activeSpeed = v; 
      document.getElementById('val').innerText = Math.round((v/255)*100);
      fetch('/action?setspeed=' + v);
    }
    function drive(dir) { fetch('/action?move=' + (dir * activeSpeed)); }
    function action(q) { fetch('/action?' + q); }
    
    setInterval(() => { fetch('/action?ping=1'); }, 1000);
  </script>
</body>
</html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  pinMode(RPWM, OUTPUT); 
  pinMode(LPWM, OUTPUT); 
  pinMode(RELAY_PIN, OUTPUT);

  // Initialize motors to STOP
  analogWrite(RPWM, 0); 
  analogWrite(LPWM, 0);
  digitalWrite(RELAY_PIN, LOW);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, pass);
  
  Serial.print("Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); 
    Serial.print(".");
  }
  
  Serial.println("\nCONNECTED!");
  Serial.print("IP: "); 
  Serial.println(WiFi.localIP());

  server.on("/", HTTP_GET, []() { server.send(200, "text/html", HTML_CONTENT); });
  
  server.on("/action", HTTP_GET, []() {
    lastCommunicationTime = millis(); 
    
    if (server.hasArg("setspeed")) currentSpeed = server.arg("setspeed").toInt();
    
    if (server.hasArg("move")) {
      int val = server.arg("move").toInt();
      if (val > 0) { analogWrite(RPWM, val); analogWrite(LPWM, 0); }
      else if (val < 0) { analogWrite(RPWM, 0); analogWrite(LPWM, abs(val)); }
      else { analogWrite(RPWM, 0); analogWrite(LPWM, 0); }
    }
    
    if (server.hasArg("cutter")) {
      if (server.arg("cutter") == "on") digitalWrite(RELAY_PIN, HIGH);
      else digitalWrite(RELAY_PIN, LOW);
    }
    
    server.send(200, "text/plain", "OK");
  });

  server.begin();
}

void loop() {
  server.handleClient();

  // SAFETY FAILSAFE
  if (millis() - lastCommunicationTime > TIMEOUT_MS) {
    analogWrite(RPWM, 0);
    analogWrite(LPWM, 0);
    digitalWrite(RELAY_PIN, LOW); 
  }
}
