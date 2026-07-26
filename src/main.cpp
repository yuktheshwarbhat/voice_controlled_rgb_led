#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>

const char* WIFI_SSID     = "username";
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
  
  /****************** OTA Routers start*************/
  //Serve HTML upload page 
  server.on("/update",HTTP_GET, []() {
    server.sendHeader("Connection", "close");
    String html = "<!DOCTYPE html><html><body style='font-family:Arial; text-align:center; padding:50px;'>";
    html += "<h2>ESP32 Firmware Update</h2>";
    html += "<form method='POST' action='/update' enctype='multipart/form-data'>";
    html += "<input type='file' name='update' accept='.bin'><br><br>";
    html += "<input type='submit' value='Upload & Install' style='padding:10px 20px;'>";
    html += "</form></body></html>";
    server.send(200, "text/html", html);
  });

  //Handle firmware upload and flashing.
  server.on("/update", HTTP_POST, []() {
    server.sendHeader("Connection", "close");
    server.send(200, "text/plain", (Update.hasError()) ? "FAIL" : "OK. Rebooting...");
    delay(1000);
    ESP.restart();
  }, []() {
    HTTPUpload& upload = server.upload();
    if (upload.status == UPLOAD_FILE_START) {
      Serial.printf("Update: %s\n", upload.filename.c_str());
      if (!Update.begin(UPDATE_SIZE_UNKNOWN)) { // Start with max available size
        Update.printError(Serial);
      }
    } else if (upload.status == UPLOAD_FILE_WRITE) {
      // Flashes the data to the ESP32 flash memory
      if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
        Update.printError(Serial);
      }
    } else if (upload.status == UPLOAD_FILE_END) {
      if (Update.end(true)) { // True to set the size to the current progress
        Serial.printf("Update Success: %u\nRebooting...\n", upload.totalSize);
      } else {
        Update.printError(Serial);
      }
    }
  });
  /****************** OTA Routers end*************/

  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();
}