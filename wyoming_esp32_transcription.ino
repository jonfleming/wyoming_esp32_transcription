#include <WiFi.h>
#include "driver_sdmmc.h"
#include <SPI.h>

// WiFi credentials
const char* ssid = "FLEMING_2";
const char* password = "90130762";

// Wyoming server configuration
const char* wyomingHost = "192.168.0.13";
const uint16_t wyomingPort = 10300;

// ---- SD config (SPI mode example) ----
#define SD_MMC_CMD 38  
#define SD_MMC_CLK 39  
#define SD_MMC_D0 40   

// Audio configuration
const uint16_t SAMPLE_RATE = 16000;
const uint8_t AUDIO_WIDTH = 2;  // 16-bit
const uint8_t CHANNELS = 1;     // Mono
const size_t CHUNK_SIZE = 4096;

WiFiClient client;

// Wyoming Protocol Message Types
const String MSG_TRANSCRIBE = "transcribe";
const String MSG_AUDIO_START = "audio-start";
const String MSG_AUDIO_CHUNK = "audio-chunk";
const String MSG_AUDIO_STOP = "audio-stop";
const String MSG_TRANSCRIPT = "transcript";

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n=== Wyoming ESP32 Transcription Client ===");
  
  // Connect to WiFi
  if (!connectWiFi()) {
    Serial.println("WiFi connection failed!");
    while(1) delay(1000);
  }
  
  // Initialize the SDMMC interface with the specified pins
  sdmmc_init(SD_MMC_CLK, SD_MMC_CMD, SD_MMC_D0);

  // Send audio file for transcription
  sendAudioForTranscription("/samples_jfk.wav");
}

void loop() {
  // Nothing to do in loop - add your logic here if needed
  delay(10000);
}

bool connectWiFi() {
  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\nFailed to connect to WiFi");
    return false;
  }
  
  Serial.println("\nWiFi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  
  return true;
}

void sendAudioForTranscription(const char* audioPath) {
  Serial.printf("\n=== Starting transcription for: %s ===\n", audioPath);
  
  // Check if file exists
  if (!SD_MMC.exists(audioPath)) {
    Serial.println("Audio file not found!");
    return;
  }
  
  // Connect to Wyoming server
  Serial.printf("Connecting to %s:%d...\n", wyomingHost, wyomingPort);
  if (!client.connect(wyomingHost, wyomingPort)) {
    Serial.println("Connection to Wyoming server failed!");
    return;
  }
  Serial.println("Connected to Wyoming server!");
  
  // Step 1: Send Transcribe message
  sendTranscribeMessage();
  
  // Step 2: Send AudioStart message
  sendAudioStartMessage();
  
  // Step 3: Stream audio chunks from SD card
  streamAudioFile(audioPath);
  
  // Step 4: Send AudioStop message
  sendAudioStopMessage();
  
  // Step 5: Wait for and process response
  waitForTranscript();
  
  client.stop();
  Serial.println("Connection closed");
}

void sendTranscribeMessage() {
  Serial.println("Sending Transcribe message...");
  
  String payload = "{\"type\":\"transcribe\",\"data\":{\"language\":\"en\"}}";
  sendWyomingMessage(payload);
}

void sendAudioStartMessage() {
  Serial.println("Sending AudioStart message...");
  
  String payload = "{\"type\":\"audio-start\",\"data\":{";
  payload += "\"rate\":" + String(SAMPLE_RATE) + ",";
  payload += "\"width\":" + String(AUDIO_WIDTH) + ",";
  payload += "\"channels\":" + String(CHANNELS);
  payload += "}}";
  
  sendWyomingMessage(payload);
}

void streamAudioFile(const char* audioPath) {
  Serial.println("Streaming audio file...");
  
  File audioFile = SD_MMC.open(audioPath, FILE_READ);
  if (!audioFile) {
    Serial.println("Failed to open audio file!");
    return;
  }
  
  // Skip WAV header (44 bytes) - adjust if your file format differs
  audioFile.seek(44);
  
  uint8_t buffer[CHUNK_SIZE];
  size_t totalBytes = 0;
  size_t chunkCount = 0;
  
  while (audioFile.available()) {
    size_t bytesRead = audioFile.read(buffer, CHUNK_SIZE);
    if (bytesRead > 0) {
      sendAudioChunk(buffer, bytesRead);
      totalBytes += bytesRead;
      chunkCount++;
      
      if (chunkCount % 10 == 0) {
        Serial.printf("Sent %zu chunks (%zu bytes)\n", chunkCount, totalBytes);
      }
    }
  }
  
  audioFile.close();
  Serial.printf("Audio streaming complete: %zu chunks (%zu bytes total)\n", chunkCount, totalBytes);
}

void sendAudioChunk(uint8_t* audioData, size_t length) {
  // Wyoming audio-chunk format with base64-encoded audio data
  String payload = "{\"type\":\"audio-chunk\",\"data\":{";
  payload += "\"rate\":" + String(SAMPLE_RATE) + ",";
  payload += "\"width\":" + String(AUDIO_WIDTH) + ",";
  payload += "\"channels\":" + String(CHANNELS) + ",";
  payload += "\"audio\":\"";
  
  // Base64 encode the audio data
  String base64Audio = base64Encode(audioData, length);
  payload += base64Audio;
  payload += "\"}}";
  
  sendWyomingMessage(payload);
}

void sendAudioStopMessage() {
  Serial.println("Sending AudioStop message...");
  
  String payload = "{\"type\":\"audio-stop\",\"data\":{}}";
  sendWyomingMessage(payload);
}

void sendWyomingMessage(const String& payload) {
  // Wyoming protocol: length prefix (4 bytes, little-endian) + JSON payload + newline
  uint32_t length = payload.length() + 1; // +1 for newline

  // Prepare buffer for all bytes to send
  uint8_t* buf = new uint8_t[4 + length];
  buf[0] = (uint8_t)(length & 0xFF);
  buf[1] = (uint8_t)((length >> 8) & 0xFF);
  buf[2] = (uint8_t)((length >> 16) & 0xFF);
  buf[3] = (uint8_t)((length >> 24) & 0xFF);
  // Copy payload
  for (uint32_t i = 0; i < payload.length(); i++) {
    buf[4 + i] = payload[i];
  }
  buf[4 + payload.length()] = '\n';

  // Debug print: show all bytes as hex
  Serial.println("\n--- Arduino TX raw bytes ---");
  for (uint32_t i = 0; i < 4 + length; i++) {
    if (i > 0 && i % 16 == 0) Serial.println();
    if (buf[i] < 16) Serial.print("0");
    Serial.print(buf[i], HEX);
    Serial.print(" ");
  }
  Serial.println();
  Serial.print("JSON: ");
  Serial.println(payload);

  // Send all bytes
  client.write(buf, 4 + length);

  delete[] buf;
}

void waitForTranscript() {
  Serial.println("Waiting for transcription response...");
  
  unsigned long startTime = millis();
  const unsigned long timeout = 30000; // 30 second timeout
  
  while (millis() - startTime < timeout) {
    if (client.available()) {
      String response = readWyomingMessage();
      
      if (response.length() > 0) {
        Serial.println("Received response:");
        Serial.println(response);
        
        // Parse transcript if present
        if (response.indexOf("\"type\":\"transcript\"") >= 0) {
          int textStart = response.indexOf("\"text\":\"");
          if (textStart >= 0) {
            textStart += 8; // Length of "text":"
            int textEnd = response.indexOf("\"", textStart);
            if (textEnd >= 0) {
              String transcriptText = response.substring(textStart, textEnd);
              Serial.println("\n=== TRANSCRIPTION ===");
              Serial.println(transcriptText);
              Serial.println("=====================\n");
              return;
            }
          }
        }
      }
    }
    delay(100);
  }
  
  Serial.println("Timeout waiting for transcription");
}

String readWyomingMessage() {
  // Read length prefix (4 bytes, little-endian)
  if (client.available() < 4) {
    return "";
  }
  
  uint8_t lengthBytes[4];
  client.readBytes(lengthBytes, 4);
  
  uint32_t length = lengthBytes[0] | 
                   (lengthBytes[1] << 8) | 
                   (lengthBytes[2] << 16) | 
                   (lengthBytes[3] << 24);
  
  // Read payload
  if (length > 0 && length < 65536) { // Sanity check
    String payload = "";
    payload.reserve(length);
    
    unsigned long startTime = millis();
    while (payload.length() < length && (millis() - startTime) < 5000) {
      if (client.available()) {
        char c = client.read();
        payload += c;
      }
    }
    
    return payload;
  }
  
  return "";
}

// Base64 encoding function
String base64Encode(const uint8_t* data, size_t length) {
  const char* base64_chars = 
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  
  String encoded = "";
  encoded.reserve((length * 4 / 3) + 4);
  
  int i = 0;
  uint8_t char_array_3[3];
  uint8_t char_array_4[4];
  
  while (length--) {
    char_array_3[i++] = *(data++);
    if (i == 3) {
      char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
      char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
      char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
      char_array_4[3] = char_array_3[2] & 0x3f;
      
      for(i = 0; i < 4; i++)
        encoded += base64_chars[char_array_4[i]];
      i = 0;
    }
  }
  
  if (i) {
    for(int j = i; j < 3; j++)
      char_array_3[j] = '\0';
    
    char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
    char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
    char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
    
    for (int j = 0; j < i + 1; j++)
      encoded += base64_chars[char_array_4[j]];
    
    while(i++ < 3)
      encoded += '=';
  }
  
  return encoded;
}
