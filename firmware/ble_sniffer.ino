// BLE "ear": prints Bluetooth advertisements from devices close to the board.
// Used once to record what the official RC Car app broadcasts.
// Serial 115200. Only strong signals (phone held near the board) are shown,
// and each packet is printed only when it changes.
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <map>

static int rssiMin = -60;
static std::map<std::string, std::string> lastPayload;
static BLEScan* scan;

class CB : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice d) override {
    if (d.getRSSI() < rssiMin) return;
    std::string addr = d.getAddress().toString();
    std::string raw((char*)d.getPayload(), d.getPayloadLength());
    auto it = lastPayload.find(addr);
    if (it != lastPayload.end() && it->second == raw) return;
    lastPayload[addr] = raw;
    Serial.printf("%8lu ms  %s  rssi %d  ", millis(), addr.c_str(), d.getRSSI());
    Serial.print("RAW ");
    for (size_t i = 0; i < d.getPayloadLength(); i++) Serial.printf("%02X ", d.getPayload()[i]);
    if (d.haveName()) Serial.printf("  NAME \"%s\"", d.getName().c_str());
    if (d.haveServiceUUID()) Serial.printf("  UUID %s", d.getServiceUUID().toString().c_str());
    Serial.println();
  }
};

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println("=== BLE sniffer ready ===");
  Serial.println("Hold the phone next to the board. Type a number (e.g. -50) + Enter to change signal filter.");
  BLEDevice::init("");
  scan = BLEDevice::getScan();
  scan->setAdvertisedDeviceCallbacks(new CB(), true);  // true = report duplicates
  scan->setActiveScan(false);
  scan->setInterval(100);
  scan->setWindow(99);
}

void loop() {
  scan->start(5, false);
  scan->clearResults();
  if (Serial.available()) {
    int v = Serial.parseInt();
    if (v < 0 && v > -110) { rssiMin = v; Serial.printf("Filter: rssi >= %d\n", rssiMin); }
    lastPayload.clear();
  }
}
