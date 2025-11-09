#include <Adafruit_NeoPixel.h>
#include <SdFat.h>
#include <SPI.h>

// Configuration
#define NUM_CHANNELS 6
#define PIXELS_PER_CHANNEL 180
#define TOTAL_PIXELS (NUM_CHANNELS * PIXELS_PER_CHANNEL)  // 1080

// SD Card pin definitions - Using default SPI pins for Pico
// Default SPI0 pins: MISO=16, MOSI=19, SCLK=18
// CS can be any pin (using 17)
#define SD_CS_PIN 17     // Chip Select pin (CS) - can be any pin

// LED pin definitions - Changed to avoid conflict with SPI pins (16, 18, 19)
// Using pins: 0, 1, 2, 3, 4, 5 (no conflict with SPI)
const uint8_t PINS[NUM_CHANNELS] = {0, 1, 2, 3, 4, 5};

// Color order configuration for each channel
// Options: NEO_RGB, NEO_RBG, NEO_GRB, NEO_GBR, NEO_BRG, NEO_BGR
const uint8_t CHANNEL_COLOR_ORDER[NUM_CHANNELS] = {
  NEO_RGB,  // Channel 0: RGB
  NEO_RGB,  // Channel 1: RGB
  NEO_RGB,  // Channel 2: RGB
  NEO_RGB,  // Channel 3: RGB
  NEO_RGB,  // Channel 4: RGB
  NEO_BRG   // Channel 5: BRG
};

// NeoPixel strips
Adafruit_NeoPixel strips[NUM_CHANNELS] = {
  Adafruit_NeoPixel(PIXELS_PER_CHANNEL, PINS[0], CHANNEL_COLOR_ORDER[0] + NEO_KHZ800),
  Adafruit_NeoPixel(PIXELS_PER_CHANNEL, PINS[1], CHANNEL_COLOR_ORDER[1] + NEO_KHZ800),
  Adafruit_NeoPixel(PIXELS_PER_CHANNEL, PINS[2], CHANNEL_COLOR_ORDER[2] + NEO_KHZ800),
  Adafruit_NeoPixel(PIXELS_PER_CHANNEL, PINS[3], CHANNEL_COLOR_ORDER[3] + NEO_KHZ800),
  Adafruit_NeoPixel(PIXELS_PER_CHANNEL, PINS[4], CHANNEL_COLOR_ORDER[4] + NEO_KHZ800),
  Adafruit_NeoPixel(PIXELS_PER_CHANNEL, PINS[5], CHANNEL_COLOR_ORDER[5] + NEO_KHZ800)
};

// SD Card object
SdFat sd;
SdFile currentFile;

// Frame data structure - Using streaming mode to save memory
struct FrameData {
  uint8_t fps;
  uint32_t frameCount;
  size_t dataStartPos;  // Position where frame data starts (after header)
  bool fileOpen;  // Track if file is open
};

FrameData frameData;

// List of .ledframes files
String ledFrameFiles[20];  // Max 20 files
uint8_t fileCount = 0;
uint8_t currentFileIndex = 0;

void freeFrameData() {
  // Close file if open
  if (frameData.fileOpen && currentFile.isOpen()) {
    currentFile.close();
    delay(50);  // Give time for file system to release
  }
  frameData.frameCount = 0;
  frameData.dataStartPos = 0;
  frameData.fileOpen = false;
}

// Test SD card connection by trying to access root directory
bool testSDCardConnection() {
  SdFile testFile;
  if (testFile.open("/", O_RDONLY)) {
    testFile.close();
    return true;
  }
  return false;
}

// Reset SPI completely and reinitialize
void resetSPI() {
  Serial.println("Resetting SPI...");
  SPI.end();
  delay(200);  // Longer delay for complete reset
  SPI.begin();
  delay(200);  // Wait for SPI to stabilize
  Serial.println("SPI reset complete");
}

// Check SD card and reinitialize if needed (retry indefinitely)
bool ensureSDCardAvailable() {
  // First, test if SD card is still accessible
  if (testSDCardConnection()) {
    return true;  // SD card is available
  }
  
  // SD card is not available, try to reinitialize
  Serial.println("\n=== SD CARD DISCONNECTED ===");
  Serial.println("Attempting to reconnect...");
  
  // Close current file if open
  if (currentFile.isOpen()) {
    currentFile.close();
  }
  frameData.fileOpen = false;
  
  // Retry indefinitely until SD card is found
  uint16_t attempt = 0;
  while (true) {
    attempt++;
    Serial.print("\nReconnection attempt #");
    Serial.println(attempt);
    
    // Complete SPI reset
    resetSPI();
    
    // Try to initialize SD card
    Serial.println("Testing SD card initialization...");
    if (sd.begin(SD_CS_PIN, SD_SCK_MHZ(25))) {
      Serial.println("SD card initialized!");
      
      // Verify SD card is accessible by testing connection
      Serial.println("Testing SD card connection...");
      if (testSDCardConnection()) {
        Serial.println("=== SD CARD RECONNECTED SUCCESSFULLY ===");
        Serial.println("SD card is accessible and ready to use.\n");
        return true;
      } else {
        Serial.println("WARNING: SD initialized but not accessible!");
      }
    } else {
      Serial.println("SD card initialization failed!");
    }
    
    Serial.println("SD card not found or not responding.");
    Serial.println("Please check:");
    Serial.println("  - SD card is properly inserted");
    Serial.println("  - Pin connections are correct");
    Serial.println("  - SD card is formatted (FAT32)");
    Serial.println("Retrying in 1 second...\n");
    delay(1000);
  }
}

void listLEDFrameFiles() {
  Serial.println("\n=== Scanning SD Card for .ledframes files ===");
  fileCount = 0;
  
  SdFile root;
  if (!root.open("/")) {
    Serial.println("ERROR: Failed to open root directory!");
    return;
  }
  
  if (!root.isDir()) {
    Serial.println("ERROR: Root is not a directory!");
    root.close();
    return;
  }
  
  Serial.println("Reading directory contents...");
  SdFile file;
  
  while (file.openNext(&root, O_RDONLY) && fileCount < 20) {
    if (!file.isDir()) {
      char fileName[64];
      file.getName(fileName, sizeof(fileName));
      Serial.print("Found file: ");
      Serial.print(fileName);
      Serial.print(" (Size: ");
      Serial.print(file.fileSize());
      Serial.println(" bytes)");
      
      String fileNameStr = String(fileName);
      if (fileNameStr.endsWith(".ledframes")) {
        ledFrameFiles[fileCount] = fileNameStr;
        fileCount++;
        Serial.print("  -> Added to playlist [");
        Serial.print(fileCount);
        Serial.println("]");
      }
    }
    file.close();
  }
  
  root.close();
  Serial.print("\nTotal .ledframes files found: ");
  Serial.println(fileCount);
  
  if (fileCount == 0) {
    Serial.println("WARNING: No .ledframes files found on SD card!");
  } else {
    Serial.println("\nPlaylist:");
    for (uint8_t i = 0; i < fileCount; i++) {
      Serial.print("  [");
      Serial.print(i + 1);
      Serial.print("] ");
      Serial.println(ledFrameFiles[i]);
    }
  }
  Serial.println("==========================================\n");
}

// Read a single frame from file (streaming mode)
bool readFrameFromFile(uint32_t frameIndex, uint8_t* pixelBuffer) {
  // Check if SD card is still available
  if (!ensureSDCardAvailable()) {
    return false;  // This should never return false as ensureSDCardAvailable retries indefinitely
  }
  
  // If file is not open, try to reopen it
  if (!frameData.fileOpen || !currentFile.isOpen()) {
    Serial.println("File closed, attempting to reopen...");
    if (!loadLEDFrames(ledFrameFiles[currentFileIndex].c_str())) {
      Serial.println("ERROR: Failed to reopen file!");
      return false;
    }
  }
  
  // Calculate position: header (5 bytes) + frameIndex * (1080 pixels * 3 bytes)
  uint32_t framePos = frameData.dataStartPos + (frameIndex * TOTAL_PIXELS * 3);
  
  // Seek to frame position
  if (!currentFile.seekSet(framePos)) {
    Serial.print("ERROR: Failed to seek to frame ");
    Serial.print(frameIndex);
    Serial.print(" at position ");
    Serial.println(framePos);
    
    // Try to reopen file
    if (!loadLEDFrames(ledFrameFiles[currentFileIndex].c_str())) {
      return false;
    }
    
    // Try seek again
    if (!currentFile.seekSet(framePos)) {
      return false;
    }
  }
  
  // Read all pixels for this frame (1080 * 3 = 3240 bytes)
  size_t bytesToRead = TOTAL_PIXELS * 3;
  int16_t bytesRead = currentFile.read(pixelBuffer, bytesToRead);
  
  if (bytesRead != (int16_t)bytesToRead) {
    Serial.print("ERROR: Failed to read frame ");
    Serial.print(frameIndex);
    Serial.print(" (read ");
    Serial.print(bytesRead);
    Serial.print(" of ");
    Serial.print(bytesToRead);
    Serial.println(" bytes)");
    return false;
  }
  
  return true;
}

bool loadLEDFrames(const char* filename) {
  Serial.println("\n=== Loading LED Frames (Streaming Mode) ===");
  Serial.print("File: ");
  Serial.println(filename);
  
  // Close previous file if open
  freeFrameData();
  
  // Open file
  if (!currentFile.open(filename, O_RDONLY)) {
    Serial.print("ERROR: Failed to open file: ");
    Serial.println(filename);
    Serial.println("Resetting SPI and SD card...");
    
    // Reset SPI and reinitialize SD card
    resetSPI();
    delay(100);
    
    // Try to reinitialize SD card
    if (sd.begin(SD_CS_PIN, SD_SCK_MHZ(25))) {
      Serial.println("SD card reinitialized, retrying file open...");
      
      // Try to open file again after SPI reset
      if (!currentFile.open(filename, O_RDONLY)) {
        Serial.print("ERROR: Failed to open file after SPI reset: ");
        Serial.println(filename);
        return false;
      }
      // File opened successfully after reset, continue below
    } else {
      Serial.println("ERROR: Failed to reinitialize SD card after SPI reset!");
      return false;
    }
  }
  
  // Calculate file size
  uint32_t fileSize = currentFile.fileSize();
  Serial.print("File size: ");
  Serial.print(fileSize);
  Serial.print(" bytes (");
  Serial.print(fileSize / 1024.0);
  Serial.print(" KB / ");
  Serial.print(fileSize / 1024.0 / 1024.0);
  Serial.println(" MB)");
  
  if (fileSize < 5) {
    Serial.println("ERROR: File too small (minimum 5 bytes for header)!");
    currentFile.close();
    return false;
  }
  
  Serial.println("Reading binary file header...");
  
  // Seek to beginning
  if (!currentFile.seekSet(0)) {
    Serial.println("ERROR: Failed to seek to file start!");
    currentFile.close();
    return false;
  }
  
  // Read header: 1 byte (fps) + 4 bytes (frame count)
  uint8_t fps_byte;
  uint32_t frame_count;
  
  if (currentFile.read(&fps_byte, 1) != 1) {
    Serial.println("ERROR: Failed to read FPS byte!");
    currentFile.close();
    return false;
  }
  
  uint8_t frame_count_bytes[4];
  if (currentFile.read(frame_count_bytes, 4) != 4) {
    Serial.println("ERROR: Failed to read frame count!");
    currentFile.close();
    return false;
  }
  
  // Convert little-endian bytes to uint32_t
  frame_count = (uint32_t)frame_count_bytes[0] |
                ((uint32_t)frame_count_bytes[1] << 8) |
                ((uint32_t)frame_count_bytes[2] << 16) |
                ((uint32_t)frame_count_bytes[3] << 24);
  
  frameData.fps = fps_byte;
  frameData.frameCount = frame_count;
  frameData.dataStartPos = 5;  // Header is 5 bytes
  frameData.fileOpen = true;  // Mark file as open
  
  Serial.print("FPS: ");
  Serial.println(frameData.fps);
  Serial.print("Frame count: ");
  Serial.println(frameData.frameCount);
  
  // Verify file size matches expected size
  uint32_t expectedSize = 5 + (frame_count * TOTAL_PIXELS * 3);
  if (fileSize != expectedSize) {
    Serial.print("WARNING: File size mismatch! Expected: ");
    Serial.print(expectedSize);
    Serial.print(", Got: ");
    Serial.println(fileSize);
  }
  
  if (frameData.frameCount == 0) {
    Serial.println("ERROR: No frames in file!");
    currentFile.close();
    frameData.fileOpen = false;
    return false;
  }
  
  Serial.println("File opened in streaming mode - frames will be read on-demand");
  Serial.println("Memory usage: Minimal (only current frame buffer)");
  Serial.println("================================\n");
  return true;
}

void setup() {
  Serial.begin(115200);
  Serial.println("Serial Connected ✅");
  
  Serial.println("\n========================================");
  Serial.println("   LED Stage Controller - Starting");
  Serial.println("========================================");
  
  Serial.println("\nInitializing SPI for SD Card...");
  Serial.println("Using default SPI0 pins for Pico:");
  Serial.println("  MISO: GPIO 16 (default)");
  Serial.println("  MOSI: GPIO 19 (default)");
  Serial.println("  SCLK: GPIO 18 (default)");
  Serial.print("  CS Pin: GPIO ");
  Serial.println(SD_CS_PIN);
  
  // Initialize SPI with default pins
  Serial.println("Starting SPI...");
  
  // Reset SPI first to ensure clean state
  SPI.end();
  delay(100);
  
  SPI.begin();
  delay(100);
  Serial.println("SPI initialized successfully");
  
  Serial.println("Initializing SD Card with SdFat...");
  Serial.println("Will retry indefinitely until SD card is found...");
  
  // Try indefinitely until SD card is found
  int attempt = 0;
  while (true) {
    attempt++;
    if (sd.begin(SD_CS_PIN, SD_SCK_MHZ(25))) {
      Serial.print("SD Card initialized successfully after ");
      Serial.print(attempt);
      Serial.println(" attempt(s)!");
      break;
    }
    Serial.print("SD init attempt ");
    Serial.print(attempt);
    Serial.println(" failed, retrying in 1 second...");
    Serial.println("Please check:");
    Serial.println("  - SD card is inserted");
    Serial.println("  - Pin connections are correct");
    Serial.println("  - SD card is formatted (FAT32)");
    delay(1000);
  }
  
  // List all .ledframes files
  listLEDFrameFiles();
  
  if (fileCount == 0) {
    Serial.println("ERROR: No .ledframes files found!");
    Serial.println("Please add .ledframes files to the SD card root directory.");
    while(1) {
      delay(1000);
    }
  }
  
  Serial.println("\nInitializing NeoPixel strips...");
  Serial.print("  Channels: ");
  Serial.println(NUM_CHANNELS);
  Serial.print("  Pixels per channel: ");
  Serial.println(PIXELS_PER_CHANNEL);
  Serial.print("  Total pixels: ");
  Serial.println(TOTAL_PIXELS);
  
  // Initialize NeoPixel strips
  for (uint8_t ch = 0; ch < NUM_CHANNELS; ch++) {
    strips[ch].begin();
    strips[ch].clear();
    strips[ch].show();
    Serial.print("  Channel ");
    Serial.print(ch);
    Serial.print(" initialized on pin ");
    Serial.println(PINS[ch]);
  }
  Serial.println("NeoPixel strips initialized!");
  
  // Load first file
  currentFileIndex = 0;
  Serial.println("\n=== Loading first file ===");
  if (!loadLEDFrames(ledFrameFiles[currentFileIndex].c_str())) {
    Serial.println("ERROR: Failed to load LED frames!");
    while(1) {
      delay(1000);
    }
  }
  
  Serial.println("========================================");
  Serial.println("   Starting LED Show");
  Serial.println("========================================\n");
}

void loop() {
  // Check if SD card is still available
  ensureSDCardAvailable();
  
  if (!frameData.fileOpen || !currentFile.isOpen() || frameData.frameCount == 0) {
    Serial.println("WARNING: No frame data available!");
    Serial.println("Attempting to reload file...");
    
    // Try to reload current file
    if (fileCount > 0) {
      freeFrameData();  // Make sure previous file is closed
      delay(500);
      
      if (loadLEDFrames(ledFrameFiles[currentFileIndex].c_str())) {
        Serial.println("File reloaded successfully!");
        return;  // Continue with playback
      }
    }
    
    delay(2000);
    return;
  }
  
  Serial.print("Playing: ");
  Serial.print(ledFrameFiles[currentFileIndex]);
  Serial.print(" (");
  Serial.print(currentFileIndex + 1);
  Serial.print("/");
  Serial.print(fileCount);
  Serial.println(")");
  
  // Buffer for one frame (1080 pixels * 3 bytes = 3240 bytes)
  // Using static to avoid stack overflow
  static uint8_t frameBuffer[TOTAL_PIXELS * 3];
  
  // Play all frames - read from SD card on-demand
  for (uint32_t frameIndex = 0; frameIndex < frameData.frameCount; frameIndex++) {
    // Reopen file every 500 frames to maintain stability
    // This prevents file context corruption from long seek/read operations
    if (frameIndex > 0 && frameIndex % 500 == 0) {
      Serial.print("Reopening file at frame ");
      Serial.println(frameIndex);
      
      // Close current file
      if (currentFile.isOpen()) {
        currentFile.close();
      }
      delay(100);
      
      // Ensure SD card is available before reopening
      ensureSDCardAvailable();
      
      // Reopen file
      if (!currentFile.open(ledFrameFiles[currentFileIndex].c_str(), O_RDONLY)) {
        Serial.println("ERROR: Failed to reopen file!");
        Serial.println("Resetting SPI and SD card...");
        
        // Reset SPI and reinitialize SD card
        resetSPI();
        delay(100);
        
        // Ensure SD card is available (will retry indefinitely)
        ensureSDCardAvailable();
        
        // Try to open file again after SPI reset
        if (!currentFile.open(ledFrameFiles[currentFileIndex].c_str(), O_RDONLY)) {
          Serial.println("ERROR: Failed to reopen file after SPI reset!");
          break;
        }
      }
      
      frameData.fileOpen = true;
      
      // Seek to correct position
      uint32_t framePos = frameData.dataStartPos + (frameIndex * TOTAL_PIXELS * 3);
      if (!currentFile.seekSet(framePos)) {
        Serial.print("ERROR: Failed to seek to position ");
        Serial.println(framePos);
        break;
      }
      delay(50);
    }
    
    // Read frame from SD card
    if (!readFrameFromFile(frameIndex, frameBuffer)) {
      Serial.print("ERROR: Failed to read frame ");
      Serial.println(frameIndex);
      
      // Ensure SD card is available (will retry indefinitely)
      ensureSDCardAvailable();
      
      // Reload file
      freeFrameData();
      delay(500);
      
      if (fileCount > 0 && loadLEDFrames(ledFrameFiles[currentFileIndex].c_str())) {
        Serial.println("File reloaded, restarting playback...");
        return;  // Restart loop to play from beginning
      } else {
        Serial.println("Failed to reload file, will retry in next loop iteration");
        delay(1000);
        return;  // Exit and try again in next loop iteration
      }
    }
    
    // Update all channels
    for (uint8_t ch = 0; ch < NUM_CHANNELS; ch++) {
      uint16_t offset = ch * PIXELS_PER_CHANNEL;
      
      for (uint16_t i = 0; i < PIXELS_PER_CHANNEL; i++) {
        uint16_t pixelIndex = offset + i;
        if (pixelIndex < TOTAL_PIXELS) {
          // Get RGB from buffer (each pixel is 3 consecutive bytes)
          uint8_t r = frameBuffer[pixelIndex * 3 + 0];
          uint8_t g = frameBuffer[pixelIndex * 3 + 1];
          uint8_t b = frameBuffer[pixelIndex * 3 + 2];
          strips[ch].setPixelColor(i, strips[ch].Color(r, g, b));
        }
      }
    }
    
    // Show all strips
    for (uint8_t ch = 0; ch < NUM_CHANNELS; ch++) {
      strips[ch].show();
    }
    
    // Delay based on FPS
    delay(1000 / frameData.fps);
  }
  
  Serial.println("File playback completed!");
  
  // Move to next file
  currentFileIndex++;
  if (currentFileIndex >= fileCount) {
    currentFileIndex = 0;
    Serial.println("\n=== Looping back to first file ===\n");
  }
  
  // Load next file
  Serial.println("\n=== Loading next file ===");
  if (!loadLEDFrames(ledFrameFiles[currentFileIndex].c_str())) {
    Serial.println("ERROR: Failed to load next file! Retrying in 2 seconds...");
    delay(2000);
    // Try to reload current file
    currentFileIndex--;
    if (currentFileIndex < 0) currentFileIndex = fileCount - 1;
  }
}

