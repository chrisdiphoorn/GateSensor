#include <Arduino.h>
#include "Base64.h"

// 120x60 24-bit BMP is exactly 21654 bytes
const int BMP_SIZE = 21654;
uint8_t graphBuffer[BMP_SIZE];

void generateGraphToBuffer(int* data, int minVal, int maxVal) {
    const int width = 120;
    const int height = 60;
    
    // 1. BMP Header (14 bytes)
    uint8_t fileHeader[14] = {'B','M', 0,0,0,0, 0,0, 0,0, 54,0,0,0};
    uint32_t fileSize = BMP_SIZE;
    memcpy(&fileHeader[2], &fileSize, 4);
    memcpy(graphBuffer, fileHeader, 14);

    // 2. Info Header (40 bytes)
    uint8_t infoHeader[40] = {40,0,0,0, 0,0,0,0, 0,0,0,0, 1,0, 24,0, 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0};
    int32_t w = width, h = height;
    memcpy(&infoHeader[4], &w, 4);
    memcpy(&infoHeader[8], &h, 4);
    memcpy(graphBuffer + 14, infoHeader, 40);

    // 3. Pixel Data (BGR, Bottom-Up)
    int pos = 54;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int scaledY = map(data[x], minVal, maxVal, 0, height - 1);
            if (y == scaledY) {
                graphBuffer[pos++] = 0x00; // Blue
                graphBuffer[pos++] = 0x00; // Green
                graphBuffer[pos++] = 0xFF; // Red (Data point)
            } else {
                graphBuffer[pos++] = 0xFF; // White background
                graphBuffer[pos++] = 0xFF;
                graphBuffer[pos++] = 0xFF;
            }
        }
    }
}

String getBase64Image(uint8_t* buffer, size_t bufferSize) {
    // 1. Convert binary buffer to Base64 string
    
    //const int el = Base64.encodedLength(buffer);
    //String base64Data = Base64.encode(buffer, bufferSize, el);
    String base64Data =  "";
    // 2. Prepend the Data URI prefix for a BMP image
    return "data:image/bmp;base64," + base64Data;
}
/*
void handleRoot(AsyncWebServerRequest *request) {
    // Generate your BMP buffer first (from previous step)
    generateGraphToBuffer(sensorData, 0, 100);
    
    // Convert to Base64
    String imgUri = getBase64Image(graphBuffer, BMP_SIZE);
    
    // Create simple HTML page
    String html = "<html><body>";
    html += "<h1>ESP32 Live Graph</h1>";
    html += "<img src=\"" + imgUri + "\" alt=\"Sensor Graph\">";
    html += "</body></html>";
    
    request->send(200, "text/html", html);
}
*/

/*
server.on("/graph.bmp", HTTP_GET, [](AsyncWebServerRequest *request){
    // Generate the latest data into the buffer
    int sensorData[120]; 
    // ... fill your data ...
    generateGraphToBuffer(sensorData, 0, 100);

    // Send buffer as a binary image
    AsyncWebServerResponse *response = request->beginResponse_P(200, "image/bmp", graphBuffer, BMP_SIZE);
    request->send(response);
});
*/
