#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <Preferences.h>

// Wi-Fi credentials (used as fallback if nothing is in flash)
const char* DEFAULT_SSID = "user_name";
const char* DEFAULT_PASS = "password";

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

Preferences prefs;
WebServer server(80);

// Helper to set RGB color (Core 2.x syntax: channel, duty)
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
    Serial.println("DEBUG: Received web color command: " + color);
    
    // FIXED: Corrected the RGB values for Red and Green
    if (color == "red")       { setRGB(0, 255, 0); }
    else if (color == "green"){ setRGB(255, 0, 0); }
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
  delay(1000);
  
  Serial.println("\n--- ESP32 UART Wi-Fi Configurator ---");

  prefs.begin("wifi-creds", false);

  // 1. Read saved credentials from flash memory
  String savedSSID = prefs.getString("ssid", "");
  String savedPASS = prefs.getString("pass", "");

  String ssidToUse = (savedSSID != "") ? savedSSID : DEFAULT_SSID;
  String passToUse = (savedPASS != "") ? savedPASS : DEFAULT_PASS;

  Serial.print("DEBUG: Attempting to connect to Wi-Fi: ");
  Serial.println(ssidToUse);
  
  WiFi.begin(ssidToUse.c_str(), passToUse.c_str());
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ DEBUG: Connected! IP Address: " + WiFi.localIP().toString());
  } else {
    Serial.println("\n❌ DEBUG: Failed to connect. Send new credentials via UART.");
  }

  // Setup PWM for RGB pins (Core 2.x syntax)
  ledcSetup(RED_CHANNEL, PWM_FREQ, PWM_RES);
  ledcAttachPin(RED_PIN, RED_CHANNEL);
  ledcSetup(GREEN_CHANNEL, PWM_FREQ, PWM_RES);
  ledcAttachPin(GREEN_PIN, GREEN_CHANNEL);
  ledcSetup(BLUE_CHANNEL, PWM_FREQ, PWM_RES);
  ledcAttachPin(BLUE_PIN, BLUE_CHANNEL);
  
  setRGB(0, 0, 0); // Start off

  // REMOVED THE INFINITE LOOP HERE! 
  // The server will start regardless of Wi-Fi status so you can still use UART.

  /****************** OTA & Web Routers start *************/
  server.on("/voice", HTTP_GET, handleVoiceCommand);

  server.on("/update", HTTP_GET, []() {
    server.sendHeader("Connection", "close");
    String html = "<!DOCTYPE html><html><body style='font-family:Arial; text-align:center; padding:50px;'>";
    html += "<h2>ESP32 Firmware Update</h2>";
    html += "<form method='POST' action='/update' enctype='multipart/form-data'>";
    html += "<input type='file' name='update' accept='.bin'><br><br>";
    html += "<input type='submit' value='Upload & Install' style='padding:10px 20px;'>";
    html += "</form></body></html>";
    server.send(200, "text/html", html);
  });

  server.on("/update", HTTP_POST, []() {
    server.sendHeader("Connection", "close");
    server.send(200, "text/plain", (Update.hasError()) ? "FAIL" : "OK. Rebooting...");
    delay(1000);
    ESP.restart();
  }, []() {
    HTTPUpload& upload = server.upload();
    if (upload.status == UPLOAD_FILE_START) {
      Serial.printf("Update: %s\n", upload.filename.c_str());
      if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
        Update.printError(Serial);
      }
    } else if (upload.status == UPLOAD_FILE_WRITE) {
      if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
        Update.printError(Serial);
      }
    } else if (upload.status == UPLOAD_FILE_END) {
      if (Update.end(true)) {
        Serial.printf("Update Success: %u\nRebooting...\n", upload.totalSize);
      } else {
        Update.printError(Serial);
      }
    }
  });
  /****************** OTA & Web Routers end *************/

  server.begin();
  Serial.println("HTTP server started");
  
  Serial.println("\n--- CONFIG MODE ---");
  Serial.println("Waiting for UART command...");
  Serial.println("Format: SET_WIFI:YourSSID,YourPassword");
  Serial.println("Or type: CLEAR_WIFI");
}

void loop() {
  server.handleClient();

  // Listen for incoming UART data
  if (Serial.available() > 0) {
    // FIXED: Changed from 10 to 1000 so it has time to receive the full typed string
    Serial.setTimeout(1000); 
    String incomingData = Serial.readStringUntil('\n');
    
    // DEBUG: Show raw received data
    Serial.println("\n=== DEBUG: Raw UART Data ===");
    Serial.print("Received (length ");
    Serial.print(incomingData.length());
    Serial.print("): [");
    Serial.print(incomingData);
    Serial.println("]");
    
    incomingData.trim(); // Remove trailing \r and \n
    
    Serial.print("After trim (length ");
    Serial.print(incomingData.length());
    Serial.print("): [");
    Serial.print(incomingData);
    Serial.println("]");
    Serial.println("==========================\n");

    if (incomingData.length() > 0) {
      if (incomingData.startsWith("SET_WIFI:")) {
        String payload = incomingData.substring(9); 
        int commaIndex = payload.indexOf(',');
        
        if (commaIndex > 0) {
          String newSSID = payload.substring(0, commaIndex);
          String newPASS = payload.substring(commaIndex + 1);

          Serial.println("=== DEBUG: Extracted Credentials ===");
          Serial.print("Username (SSID): ["); Serial.print(newSSID); Serial.println("]");
          Serial.print("Password (PASS): ["); Serial.print(newPASS); Serial.println("]");
          Serial.println("====================================\n");

          prefs.putString("ssid", newSSID);
          prefs.putString("pass", newPASS);

          Serial.println("✅ CONFIG: Credentials saved to flash!");
          Serial.println("DEBUG: Rebooting to apply new Wi-Fi settings...");
          delay(1000);
          ESP.restart();
        } else {
          Serial.println("❌ CONFIG: Missing comma. Use format: SET_WIFI:SSID,PASS");
        }
      } 
      else if (incomingData == "CLEAR_WIFI") {
        prefs.clear();
        Serial.println("🗑️ CONFIG: Wi-Fi credentials cleared from flash.");
        Serial.println("DEBUG: Rebooting...");
        delay(1000);
        ESP.restart();
      } 
      else if (incomingData.startsWith("SET_") || incomingData.startsWith("CLEAR_")) {
        Serial.println("❌ CONFIG: Malformed command. Check syntax.");
      }
    }
  }
}