
#include <Arduino.h>
#include <Preferences.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <BLE.h>

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include "moru_animations.h"

// =====================================
// RAFFY V2.3
// Bluetooth + Physical Buttons
// =====================================

// OLED PINS

#define SDA_PIN 4
#define SCL_PIN 5

// BUTTON PINS

#define FEED_PIN 0
#define PLAY_PIN 1
#define SLEEP_PIN 3

U8G2_SSD1306_128X64_NONAME_F_HW_I2C display(
  U8G2_R0,
  U8X8_PIN_NONE,
  SCL_PIN,
  SDA_PIN
);

Preferences prefs;

bool oledReady = false;

// =====================================
// PET STATISTICS
// =====================================

int hunger = 80;
int happiness = 80;
int energy = 80;

enum PetState {
  NORMAL,
  HUNGRY,
  PLAYING,
  SLEEPING
};

PetState state = NORMAL;

// =====================================
// GAME BALANCE
// =====================================

const unsigned long STAT_INTERVAL = 60000;
const unsigned long SLEEP_INTERVAL = 60000;
const unsigned long PLAY_DURATION = 4000;

const int HUNGER_DECAY = 1;
const int HAPPINESS_DECAY = 1;
const int ENERGY_DECAY = 1;

const int SLEEP_RECOVERY = 6;

const int FEED_AMOUNT = 20;
const int PLAY_HAPPINESS = 20;
const int PLAY_ENERGY_COST = 10;
const int PLAY_HUNGER_COST = 5;

const int HUNGRY_THRESHOLD = 25;

unsigned long lastStatUpdate = 0;
unsigned long lastSleepRecovery = 0;
unsigned long actionStart = 0;

// =====================================
// BUTTON CONFIGURATION
// =====================================

const unsigned long DEBOUNCE_DELAY = 40;

struct Button {

  uint8_t pin;

  bool lastReading;

  bool stableState;

  unsigned long lastChange;
};

Button feedButton = {
  FEED_PIN, HIGH, HIGH, 0
};

Button playButton = {
  PLAY_PIN, HIGH, HIGH, 0
};

Button sleepButton = {
  SLEEP_PIN, HIGH, HIGH, 0
};

// =====================================
// BLUETOOTH CONFIGURATION
// =====================================

const char* SERVICE_UUID =
  "6E400001-B5A3-F393-E0A9-E50E24DCCA9E";

const char* RX_UUID =
  "6E400002-B5A3-F393-E0A9-E50E24DCCA9E";

const char* TX_UUID =
  "6E400003-B5A3-F393-E0A9-E50E24DCCA9E";

BLEServer raffyServer;
BLEService raffyService;

BLECharacteristic rxCharacteristic;
BLECharacteristic txCharacteristic;

QueueHandle_t commandQueue = nullptr;

bool bluetoothReady = false;

unsigned long lastBluetoothUpdate = 0;

// =====================================
// LIMIT STATISTICS
// =====================================

void limitStats() {

  hunger = constrain(hunger, 0, 100);
  happiness = constrain(happiness, 0, 100);
  energy = constrain(energy, 0, 100);
}

// =====================================
// SAVE PROGRESS
// =====================================

void saveStats() {

  prefs.putInt("hunger", hunger);
  prefs.putInt("happy", happiness);
  prefs.putInt("energy", energy);

  prefs.putBool(
    "sleeping",
    state == SLEEPING
  );
}

// =====================================
// LOAD PROGRESS
// =====================================

void loadStats() {

  hunger = prefs.getInt("hunger", 80);
  happiness = prefs.getInt("happy", 80);
  energy = prefs.getInt("energy", 80);

  bool wasSleeping =
    prefs.getBool("sleeping", false);

  if (wasSleeping) {

    state = SLEEPING;
    lastSleepRecovery = millis();

  } else {

    state = NORMAL;
  }

  limitStats();
}

// =====================================
// STATE NAME
// =====================================

const char* getStateName() {

  switch (state) {

    case HUNGRY:
      return "HUNGRY";

    case PLAYING:
      return "PLAYING";

    case SLEEPING:
      return "SLEEPING";

    default:
      return "IDLE";
  }
}

// =====================================
// UPDATE STATISTICS
// =====================================

void updateStats() {

  unsigned long now = millis();

  int oldHunger = hunger;
  int oldHappiness = happiness;
  int oldEnergy = energy;

  if (now - lastStatUpdate >= STAT_INTERVAL) {

    lastStatUpdate = now;

    hunger -= HUNGER_DECAY;

    if (state != SLEEPING) {

      happiness -= HAPPINESS_DECAY;
      energy -= ENERGY_DECAY;
    }
  }

  // Sleep recovery is independent
  // of button presses.

  if (state == SLEEPING) {

    if (now - lastSleepRecovery >= SLEEP_INTERVAL) {

      lastSleepRecovery = now;

      energy += SLEEP_RECOVERY;
    }
  }

  limitStats();

  if (hunger != oldHunger ||
      happiness != oldHappiness ||
      energy != oldEnergy) {

    saveStats();
  }
}

// =====================================
// ANIMATION ENGINE
// =====================================

void updateAnimation() {

  if (!oledReady) {
    return;
  }

  static int previousState = -1;

  static uint8_t animFrame = 0;

  static unsigned long frameStart = 0;

  unsigned long now = millis();

  const uint8_t (*frames)[1024];
  const uint16_t* durations;
  uint8_t frameCount;

  switch (state) {

    case HUNGRY:

      frames = moru_hungry;
      durations = moru_hungry_ms;
      frameCount = moru_hungry_count;

      break;

    case PLAYING:

      frames = moru_happy;
      durations = moru_happy_ms;
      frameCount = moru_happy_count;

      break;

    case SLEEPING:

      frames = moru_sleeping;
      durations = moru_sleeping_ms;
      frameCount = moru_sleeping_count;

      break;

    default:

      frames = moru_idle;
      durations = moru_idle_ms;
      frameCount = moru_idle_count;

      break;
  }

  if (previousState != (int)state) {

    previousState = (int)state;

    animFrame = 0;
    frameStart = now;

  } else if (
    now - frameStart >= durations[animFrame]
  ) {

    animFrame =
      (animFrame + 1) % frameCount;

    frameStart = now;

  } else {

    return;
  }

  display.clearBuffer();

  display.drawXBMP(
    0,
    0,
    128,
    64,
    frames[animFrame]
  );

  display.sendBuffer();
}

// =====================================
// FEED RAFFY
// =====================================

void feedRaffy() {

  if (state == SLEEPING) {

    Serial.println(
      "Raffy is asleep. Wake him first."
    );

    return;
  }

  hunger += FEED_AMOUNT;
  happiness += 3;

  limitStats();

  state = NORMAL;

  saveStats();

  Serial.println("Raffy was fed!");
}

// =====================================
// PLAY WITH RAFFY
// =====================================

void playRaffy() {

  if (state == SLEEPING) {

    Serial.println("Raffy is asleep.");

    return;
  }

  if (state == PLAYING) {

    Serial.println("Already playing!");

    return;
  }

  if (energy < PLAY_ENERGY_COST) {

    Serial.println("Raffy is too tired!");

    return;
  }

  happiness += PLAY_HAPPINESS;
  hunger -= PLAY_HUNGER_COST;
  energy -= PLAY_ENERGY_COST;

  limitStats();

  state = PLAYING;

  actionStart = millis();

  saveStats();

  Serial.println("Raffy is playing!");
}

// =====================================
// SLEEP RAFFY
// =====================================

void sleepRaffy() {

  if (state == SLEEPING) {

    Serial.println("Already sleeping.");

    return;
  }

  state = SLEEPING;

  lastSleepRecovery = millis();

  saveStats();

  Serial.println(
    "Raffy has fallen asleep..."
  );
}

// =====================================
// WAKE RAFFY
// =====================================

void wakeRaffy() {

  if (state != SLEEPING) {

    Serial.println("Already awake.");

    return;
  }

  state = NORMAL;

  lastSleepRecovery = 0;

  saveStats();

  Serial.println("Raffy woke up!");
}

// =====================================
// RESET RAFFY
// =====================================

void resetRaffy() {

  hunger = 80;
  happiness = 80;
  energy = 80;

  state = NORMAL;

  lastSleepRecovery = 0;
  lastStatUpdate = millis();

  saveStats();

  Serial.println("Raffy stats reset!");
}

// =====================================
// AUTOMATIC STATE MANAGEMENT
// =====================================

void updateState() {

  unsigned long now = millis();

  // Sleeping has absolute priority.

  if (state == SLEEPING) {

    return;
  }

  if (state == PLAYING) {

    if (now - actionStart < PLAY_DURATION) {

      return;
    }

    state = NORMAL;
  }

  if (hunger < HUNGRY_THRESHOLD) {

    state = HUNGRY;

  } else {

    state = NORMAL;
  }
}

// =====================================
// SEND STATISTICS
// =====================================

void sendStats() {

  char data[32];

  snprintf(
    data,
    sizeof(data),
    "%d,%d,%d,%s",
    hunger,
    happiness,
    energy,
    getStateName()
  );

  Serial.println(data);

  if (bluetoothReady && txCharacteristic) {

    txCharacteristic.setValue(
      String(data)
    );

    if (
      txCharacteristic.getSubscribedCount() > 0
    ) {

      txCharacteristic.notify();
    }
  }
}

// =====================================
// UNIVERSAL COMMAND HANDLER
// =====================================

void handleCommand(char command) {

  if (command == '\n' ||
      command == '\r') {

    return;
  }

  // Protect sleeping state.

  if (state == SLEEPING) {

    switch (command) {

      case 'w':

        wakeRaffy();
        break;

      case 's':

        Serial.println("Already sleeping.");
        break;

      case 'i':

        break;

      default:

        Serial.println(
          "Raffy is asleep. Wake him first."
        );

        break;
    }

    updateState();
    sendStats();

    return;
  }

  switch (command) {

    case 'f':
      feedRaffy();
      break;

    case 'p':
      playRaffy();
      break;

    case 's':
      sleepRaffy();
      break;

    case 'w':
      wakeRaffy();
      break;

    case 'r':
      resetRaffy();
      break;

    case 'i':
      break;

    default:
      return;
  }

  updateState();

  sendStats();
}

// =====================================
// INITIALIZE BUTTONS
// =====================================

void initializeButton(Button &button) {

  pinMode(button.pin, INPUT_PULLUP);

  button.lastReading =
    digitalRead(button.pin);

  button.stableState =
    button.lastReading;

  button.lastChange = millis();
}

void setupButtons() {

  initializeButton(feedButton);
  initializeButton(playButton);
  initializeButton(sleepButton);

  Serial.println("Physical buttons ready!");

  Serial.println("Feed: GPIO0");
  Serial.println("Play: GPIO1");
  Serial.println("Sleep/Wake: GPIO3");
}

// =====================================
// BUTTON DEBOUNCING
// =====================================

bool buttonPressed(Button &button) {

  bool reading = digitalRead(button.pin);

  unsigned long now = millis();

  // Restart debounce timer whenever
  // the raw electrical reading changes.

  if (reading != button.lastReading) {

    button.lastReading = reading;

    button.lastChange = now;
  }

  // Accept the new state only after
  // it remains stable for 40 ms.

  if (
    now - button.lastChange >= DEBOUNCE_DELAY
  ) {

    if (reading != button.stableState) {

      button.stableState = reading;

      // Trigger only when pressed.
      // Do not trigger on release.

      if (button.stableState == LOW) {

        return true;
      }
    }
  }

  return false;
}

// =====================================
// HANDLE PHYSICAL BUTTONS
// =====================================

void handleButtons() {

  bool feedPressed =
    buttonPressed(feedButton);

  bool playPressed =
    buttonPressed(playButton);

  bool sleepPressed =
    buttonPressed(sleepButton);

  // Sleep/Wake has highest priority.

  if (sleepPressed) {

    Serial.println("[BUTTON] Sleep/Wake");

    if (state == SLEEPING) {

      handleCommand('w');

    } else {

      handleCommand('s');
    }

    return;
  }

  if (feedPressed) {

    Serial.println("[BUTTON] Feed");

    handleCommand('f');

  } else if (playPressed) {

    Serial.println("[BUTTON] Play");

    handleCommand('p');
  }
}

// =====================================
// SERIAL CONTROLS
// =====================================

void handleSerial() {

  // Limit processing per loop.

  for (
    int i = 0;
    i < 8 && Serial.available();
    i++
  ) {

    handleCommand(
      (char)Serial.read()
    );
  }
}

// =====================================
// BLUETOOTH SETUP
// NATIVE ESPRESSIF API
// =====================================

void setupBluetooth() {

  Serial.println("Starting Bluetooth...");

  commandQueue =
    xQueueCreate(16, sizeof(char));

  if (commandQueue == nullptr) {

    Serial.println("Queue creation failed!");

    return;
  }

  if (BLE.begin("Raffy") != BTStatus::OK) {

    Serial.println("BLE initialization failed!");

    return;
  }

  Serial.print("BLE stack: ");
  Serial.println(BLE.getStackName());

  raffyServer = BLE.createServer();

  if (!raffyServer) {

    Serial.println("Server creation failed!");

    return;
  }

  raffyServer.onConnect(

    [](BLEServer &server,
       const BLEConnInfo &conn) {

      Serial.println("Phone connected!");
    }
  );

  raffyServer.onDisconnect(

    [](BLEServer &server,
       const BLEConnInfo &conn,
       uint8_t reason) {

      Serial.println("Phone disconnected!");
    }
  );

  raffyServer.advertiseOnDisconnect(true);

  raffyService = raffyServer.createService(
    BLEUUID(SERVICE_UUID)
  );

  if (!raffyService) {

    Serial.println("Service creation failed!");

    return;
  }

  // TX: Statistics

  txCharacteristic =
    raffyService.createCharacteristic(

      BLEUUID(TX_UUID),

      BLEProperty::Read |
      BLEProperty::Notify,

      BLEPermission::ReadOpen
    );

  // RX: Commands

  rxCharacteristic =
    raffyService.createCharacteristic(

      BLEUUID(RX_UUID),

      BLEProperty::Write |
      BLEProperty::WriteNR,

      BLEPermission::WriteOpen
    );

  if (!txCharacteristic ||
      !rxCharacteristic) {

    Serial.println(
      "Characteristic creation failed!"
    );

    return;
  }

  rxCharacteristic.onWrite(

    [](BLECharacteristic &chr,
       const BLEConnInfo &conn) {

      String value =
        chr.getStringValue();

      if (value.length() > 0 &&
          commandQueue != nullptr) {

        char command = value[0];

        xQueueSend(
          commandQueue,
          &command,
          0
        );
      }
    }
  );

  if (raffyServer.start() != BTStatus::OK) {

    Serial.println("Server start failed!");

    return;
  }

  BLEAdvertising advertising =
    BLE.getAdvertising();

  if (!advertising) {

    Serial.println("Advertising unavailable!");

    return;
  }

  advertising.setName("Raffy");

  advertising.addServiceUUID(
    BLEUUID(SERVICE_UUID)
  );

  advertising.setScanResponse(true);

  if (advertising.start() != BTStatus::OK) {

    Serial.println("Advertising failed!");

    return;
  }

  bluetoothReady = true;

  Serial.println("Raffy Bluetooth ready!");

  sendStats();
}

// =====================================
// BLUETOOTH PROCESSING
// =====================================

void handleBluetooth() {

  char command;

  if (commandQueue != nullptr) {

    for (int i = 0; i < 8; i++) {

      if (
        xQueueReceive(
          commandQueue,
          &command,
          0
        ) != pdTRUE
      ) {

        break;
      }

      handleCommand(command);
    }
  }

  if (!bluetoothReady) {

    return;
  }

  if (
    millis() - lastBluetoothUpdate >= 5000
  ) {

    lastBluetoothUpdate = millis();

    if (raffyServer.getConnectedCount() > 0) {

      sendStats();

    } else if (txCharacteristic) {

      char data[32];

      snprintf(
        data,
        sizeof(data),
        "%d,%d,%d,%s",
        hunger,
        happiness,
        energy,
        getStateName()
      );

      txCharacteristic.setValue(
        String(data)
      );
    }
  }
}

// =====================================
// OLED DETECTION
// =====================================

void setupOLED() {

  Wire.begin(SDA_PIN, SCL_PIN);

  Wire.setClock(100000);

  uint8_t oledAddress = 0;

  // Check common SSD1306 addresses.

  Wire.beginTransmission(0x3C);

  if (Wire.endTransmission() == 0) {

    oledAddress = 0x3C;

  } else {

    Wire.beginTransmission(0x3D);

    if (Wire.endTransmission() == 0) {

      oledAddress = 0x3D;
    }
  }

  if (oledAddress == 0) {

    oledReady = false;

    Serial.println(
      "OLED not detected. Running without display."
    );

    return;
  }

  display.setI2CAddress(oledAddress << 1);

  display.begin();

  display.setBusClock(400000);

  oledReady = true;

  Serial.println("OLED detected!");
}

// =====================================
// INITIAL SETUP
// =====================================

void setup() {

  Serial.begin(115200);

  delay(1000);

  Serial.println("====================");
  Serial.println("      RAFFY V2.3");
  Serial.println("====================");

  prefs.begin("moru", false);

  loadStats();

  // Initialize tactile buttons.

  setupButtons();

  // Initialize OLED if connected.

  setupOLED();

  updateState();

  updateAnimation();

  // Start Bluetooth.

  setupBluetooth();

  lastStatUpdate = millis();

  if (state == SLEEPING) {

    lastSleepRecovery = millis();
  }

  Serial.println("RAFFY ONLINE!");

  Serial.println("f = Feed");
  Serial.println("p = Play");
  Serial.println("s = Sleep");
  Serial.println("w = Wake");
  Serial.println("r = Reset");
  Serial.println("i = Statistics");

  sendStats();
}

// =====================================
// MAIN LOOP
// =====================================

void loop() {

  updateStats();

  handleButtons();

  handleSerial();

  handleBluetooth();

  updateState();

  updateAnimation();

  delay(1);
}
