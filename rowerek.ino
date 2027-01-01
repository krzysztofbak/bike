
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>

// Konfiguracja
#define BUTTON_PIN 4
#define DEBOUNCE_MS 40

// BLE HID
NimBLEHIDDevice* hid;
NimBLECharacteristic* keyboardInput;

const uint8_t reportMap[] = {
  0x05, 0x01,       // Generic Desktop
  0x09, 0x06,       // Keyboard
  0xA1, 0x01,       // Application
  0x85, 0x01,       // Report ID 1

  0x05, 0x07,       // Keyboard
  0x19, 0xE0,
  0x29, 0xE7,
  0x15, 0x00,
  0x25, 0x01,
  0x75, 0x01,
  0x95, 0x08,
  0x81, 0x02,       // Modifiers

  0x95, 0x01,
  0x75, 0x08,
  0x81, 0x01,       // Reserved

  0x95, 0x05,
  0x75, 0x01,
  0x05, 0x08,
  0x19, 0x01,
  0x29, 0x05,
  0x91, 0x02,       // LED output

  0x95, 0x01,
  0x75, 0x03,
  0x91, 0x01,

  0x95, 0x06,
  0x75, 0x08,
  0x15, 0x00,
  0x25, 0x65,
  0x05, 0x07,
  0x19, 0x00,
  0x29, 0x65,
  0x81, 0x00,       // Key array

  0xC0
};

int lastReading;
int stableState;
unsigned long lastDebounceTime = 0;

// Wysłanie naciśnięcia i zwolnienia spacji
void pressSpace() {
  if (NimBLEDevice::getServer()->getConnectedCount() == 0) {
    Serial.println("Brak polaczenia BLE");
    return;
  }

  uint8_t pressed[8] = {
    0, 0, 0x2C, 0, 0, 0, 0, 0
  };

  uint8_t released[8] = {0};

  keyboardInput->setValue(pressed, sizeof(pressed));
  keyboardInput->notify();

  delay(30);

  keyboardInput->setValue(released, sizeof(released));
  keyboardInput->notify();

  Serial.println("SPACE");
}

void setup() {
  Serial.begin(115200);

  pinMode(BUTTON_PIN, INPUT_PULLUP);
                          
  lastReading = digitalRead(BUTTON_PIN);
  stableState = lastReading;

  // Inicjalizacja BLE
  NimBLEDevice::init("BumblebeeBike");

  NimBLEServer* server = NimBLEDevice::createServer();
                                      
  hid = new NimBLEHIDDevice(server);

  hid->setManufacturer("ESP32");
  hid->setPnp(0x02, 0x303A, 0x1001, 0x0100);
  hid->setHidInfo(0x00, 0x01);
  hid->setReportMap(
    (uint8_t*)reportMap,
    sizeof(reportMap)
  );

  keyboardInput = hid->getInputReport(1);

  hid->startServices();
  auto* advertising = NimBLEDevice::getAdvertising();

  advertising->setAppearance(HID_KEYBOARD);
  advertising->addServiceUUID(
      hid->getHidService()->getUUID()
  );

  NimBLEDevice::startAdvertising();

  Serial.println("BLE Keyboard uruchomiona");
  Serial.println("Sparuj: ESP32 Bike Keyboard");
}

void loop() {
  int reading = digitalRead(BUTTON_PIN);

  if (reading != lastReading) {
    lastDebounceTime = millis();
    lastReading = reading;
  }

  if ((millis() - lastDebounceTime) > DEBOUNCE_MS) {
    if (reading != stableState) {
      if(reading == 0 && stableState == 1) {
        pressSpace();
      }
      stableState = reading;
    }
  }
  delay(1);
}
