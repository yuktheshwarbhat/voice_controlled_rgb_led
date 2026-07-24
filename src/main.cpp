#include <WiFi.h>
#include <WebServer.h>

const char* WIFI_SSID     = "uname";
const char* WIFI_PASSWORD = "password";

// ---- Pin config (Common Cathode RGB) ----
const int RED_PIN   = 25;
const int GREEN_PIN = 26;
const int BLUE_PIN  = 27;

// ---- PWM Channel config (ESP32 has 16 channels: 0-15) ----
const int RED_CHANNEL   = 0;
const int GREEN_CHANNEL = 1;
const int BLUE_CHANNEL  = 2;

const int PWM_FREQ = 5000;
const int PWM_RES  = 8; // 8-bit (0-255)

WebServer server(80);

// Helper to set RGB color (Note: we write to the CHANNEL, not the PIN)
void setRGB(int r, int g, int b) {
  ledcWrite(RED_CHANNEL, r);
  ledcWrite(GREEN_CHANNEL, g);
  ledcWrite(BLUE_CHANNEL, b);
}

// Endpoint for voice commands from the browser
void handleVoiceCommand() {
  if (server.hasArg("color")) {
    String color = server.arg("color");
    color.toLowerCase();
    Serial.println("Received color command: " + color);
    
    if (color == "red")       { setRGB(0, 255, 0); }//{ setRGB(255, 0, 0); }
    else if (color == "green"){ setRGB(255, 0, 0); }//{ setRGB(0, 255, 0); }
    else if (color == "blue") { setRGB(0, 0, 255); }
    else if (color == "white"){ setRGB(255, 255, 255); }
    else if (color == "off")  { setRGB(0, 0, 0); }
    
    server.send(200, "text/plain", "Color set to: " + color);
  } else {
    server.send(400, "text/plain", "Missing 'color' argument");
  }
}

void setup() {
  Serial.begin(115200);
  
  // Setup PWM for RGB pins (Core 2.x syntax)
  ledcSetup(RED_CHANNEL, PWM_FREQ, PWM_RES);
  ledcAttachPin(RED_PIN, RED_CHANNEL);

  ledcSetup(GREEN_CHANNEL, PWM_FREQ, PWM_RES);
  ledcAttachPin(GREEN_PIN, GREEN_CHANNEL);

  ledcSetup(BLUE_CHANNEL, PWM_FREQ, PWM_RES);
  ledcAttachPin(BLUE_PIN, BLUE_CHANNEL);
  
  setRGB(0, 0, 0); // Start off

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected! ESP32 IP: " + WiFi.localIP().toString());

  // Route for voice commands
  server.on("/voice", HTTP_GET, handleVoiceCommand);
  
  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();
}