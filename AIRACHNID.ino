#include <WiFi.h>
#include <WebServer.h>

// ==========================================
// Hotspot Credentials
// ==========================================
const char* ssid = "AIRACHNID";
const char* password = "transform"; 

WebServer server(80);

// ==========================================
// Motor Pins
// ==========================================
// Motor A (Left Side)
const int leftDir1 = 14;
const int leftDir2 = 27;
const int leftPWM = 13;

// Motor B (Right Side)
const int rightDir1 = 26;
const int rightDir2 = 33;
const int rightPWM = 25;

// PWM Settings
const int freq = 5000;
const int resolution = 8;
int currentSpeed = 200; // Default speed (100-255)

// ==========================================
// HTML, CSS & JS (The Web Interface)
// ==========================================
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML><html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no">
  <title>Theo Jansen Control</title>
  <style>
    body { 
      font-family: Arial, sans-serif; text-align: center; background-color: #1a1a1a; color: white; margin-top: 20px; 
      -webkit-touch-callout: none; user-select: none; touch-action: manipulation; 
    }
    h2 { color: #f39c12; }
    
    /* Grid Layout for 5 Columns */
    .grid-container { 
      display: grid; grid-template-columns: repeat(5, 1fr); gap: 8px; max-width: 600px; margin: 0 auto; 
    }
    
    /* Button Styling */
    .btn { 
      border: none; color: white; padding: 15px 5px; font-size: 16px; font-weight: bold; border-radius: 8px; 
      cursor: pointer; -webkit-tap-highlight-color: transparent; transition: transform 0.1s;
    }
    .btn:active { transform: scale(0.95); box-shadow: none !important; }
    
    .btn-hold { background-color: #4CAF50; box-shadow: 0px 5px 0px #2e6c31; }
    .btn-const { background-color: #008CBA; box-shadow: 0px 5px 0px #005f7a; }
    .btn-stop { background-color: #d9534f; box-shadow: 0px 5px 0px #ad413e; font-size: 18px; }
    
    /* Speed Control Styling */
    .speed-wrapper { display: flex; justify-content: center; align-items: center; gap: 15px; margin-top: 30px; }
    .speed-btn { background-color: #f39c12; border: none; color: white; padding: 10px 20px; font-size: 24px; font-weight: bold; border-radius: 8px; box-shadow: 0px 5px 0px #c87f0a; cursor: pointer; }
    .speed-btn:active { transform: scale(0.95); box-shadow: none; }
    .slider { width: 50%; height: 15px; border-radius: 5px; background: #ddd; outline: none; }
    
    .empty { visibility: hidden; }
  </style>
</head>
<body oncontextmenu="return false;">
  <h2>Theo Jansen Control</h2>
  
  <div class="grid-container">
    <div class="empty"></div> <div class="empty"></div> 
    <button class="btn btn-const" onpointerdown="cmd('forward')">Auto<br>Fwd</button> 
    <div class="empty"></div> <div class="empty"></div>
    
    <div class="empty"></div> <div class="empty"></div> 
    <button class="btn btn-hold" onpointerdown="cmd('forward')" onpointerup="cmd('stop')" onpointerleave="cmd('stop')">Hold<br>Fwd</button> 
    <div class="empty"></div> <div class="empty"></div>
    
    <button class="btn btn-const" onpointerdown="cmd('left')">Auto<br>Left</button>
    <button class="btn btn-hold" onpointerdown="cmd('left')" onpointerup="cmd('stop')" onpointerleave="cmd('stop')">Hold<br>Left</button>
    
    <button class="btn btn-stop" onpointerdown="cmd('stop')">STOP</button>
    
    <button class="btn btn-hold" onpointerdown="cmd('right')" onpointerup="cmd('stop')" onpointerleave="cmd('stop')">Hold<br>Right</button>
    <button class="btn btn-const" onpointerdown="cmd('right')">Auto<br>Right</button>
    
    <div class="empty"></div> <div class="empty"></div> 
    <button class="btn btn-hold" onpointerdown="cmd('backward')" onpointerup="cmd('stop')" onpointerleave="cmd('stop')">Hold<br>Rev</button> 
    <div class="empty"></div> <div class="empty"></div>
    
    <div class="empty"></div> <div class="empty"></div> 
    <button class="btn btn-const" onpointerdown="cmd('backward')">Auto<br>Rev</button> 
    <div class="empty"></div> <div class="empty"></div>
  </div>

  <div class="speed-wrapper">
    <button class="speed-btn" onpointerdown="adjSpeed(-10)">-</button>
    <input type="range" min="100" max="255" value="200" class="slider" id="speedSlider" onchange="updateSpeed(this.value)" oninput="document.getElementById('spdVal').innerText = this.value">
    <button class="speed-btn" onpointerdown="adjSpeed(10)">+</button>
  </div>
  <p>Speed: <span id="spdVal">200</span></p>

  <script>
    function cmd(action) { fetch('/' + action); }
    
    function updateSpeed(val) { fetch('/speed?val=' + val); }
    
    function adjSpeed(change) {
      let sl = document.getElementById('speedSlider');
      let v = parseInt(sl.value) + change;
      if(v < 100) v = 100;
      if(v > 255) v = 255;
      sl.value = v;
      document.getElementById('spdVal').innerText = v;
      updateSpeed(v);
    }
  </script>
</body>
</html>
)rawliteral";

// ==========================================
// Motor Control Functions
// ==========================================
void moveForward() {
  digitalWrite(leftDir1, HIGH); digitalWrite(leftDir2, LOW);
  digitalWrite(rightDir1, HIGH); digitalWrite(rightDir2, LOW);
  ledcWrite(leftPWM, currentSpeed); ledcWrite(rightPWM, currentSpeed);
}

void moveBackward() {
  digitalWrite(leftDir1, LOW); digitalWrite(leftDir2, HIGH);
  digitalWrite(rightDir1, LOW); digitalWrite(rightDir2, HIGH);
  ledcWrite(leftPWM, currentSpeed); ledcWrite(rightPWM, currentSpeed);
}

void turnRight() { 
  digitalWrite(leftDir1, HIGH); digitalWrite(leftDir2, LOW);
  digitalWrite(rightDir1, LOW); digitalWrite(rightDir2, HIGH);
  ledcWrite(leftPWM, currentSpeed); ledcWrite(rightPWM, currentSpeed);
}

void turnLeft() { 
  digitalWrite(leftDir1, LOW); digitalWrite(leftDir2, HIGH);
  digitalWrite(rightDir1, HIGH); digitalWrite(rightDir2, LOW);
  ledcWrite(leftPWM, currentSpeed); ledcWrite(rightPWM, currentSpeed);
}

void stopMotors() {
  digitalWrite(leftDir1, LOW); digitalWrite(leftDir2, LOW);
  digitalWrite(rightDir1, LOW); digitalWrite(rightDir2, LOW);
  ledcWrite(leftPWM, 0); ledcWrite(rightPWM, 0);
}

// ==========================================
// Setup & Loop
// ==========================================
void setup() {
  Serial.begin(115200);

  // Configure Motor Direction Pins
  pinMode(leftDir1, OUTPUT); pinMode(leftDir2, OUTPUT);
  pinMode(rightDir1, OUTPUT); pinMode(rightDir2, OUTPUT);
  
  // ESP32 v3.x PWM Setup
  ledcAttach(leftPWM, freq, resolution);
  ledcAttach(rightPWM, freq, resolution);
  
  stopMotors();

  // Start Access Point
  Serial.println("Starting Wi-Fi Hotspot...");
  WiFi.softAP(ssid, password);
  
  IPAddress IP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(IP);

  // Web Server Routes
  server.on("/", []() { server.send(200, "text/html", index_html); });
  server.on("/forward", []() { moveForward(); server.send(200, "text/plain", "OK"); });
  server.on("/backward", []() { moveBackward(); server.send(200, "text/plain", "OK"); });
  server.on("/left", []() { turnLeft(); server.send(200, "text/plain", "OK"); });
  server.on("/right", []() { turnRight(); server.send(200, "text/plain", "OK"); });
  server.on("/stop", []() { stopMotors(); server.send(200, "text/plain", "OK"); });
  
  server.on("/speed", []() {
    if (server.hasArg("val")) {
      currentSpeed = server.arg("val").toInt();
      Serial.print("Speed set to: "); Serial.println(currentSpeed);
    }
    server.send(200, "text/plain", "OK");
  });

  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();
}
