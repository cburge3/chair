const int sensorPin = 2;
const int buzzerPin = 9;

const unsigned long SCAN_INTERVAL_MS = 5000;  // 5 seconds
const int REQUIRED_CONSECUTIVE = 3;

const unsigned long SIT_TIMER_MS = 25UL * 60UL * 1000UL; // 25 minutes

// "closed" means pad shorts to GND (because INPUT_PULLUP)
bool stableClosed = false;  // our debounced stable reading (false=open, true=closed)
int sameCount = 0;
bool lastRawClosed = false;

bool occupied = false;

// Timer state
bool sitTimerRunning = false;
unsigned long sitTimerStart = 0;
bool reminderActive = false;

// Reminder beep pattern
const unsigned long BEEP_ON_MS  = 150;
const unsigned long BEEP_OFF_MS = 850;  // ~1 beep per second
unsigned long lastBeepToggle = 0;
bool beepOn = false;

void setup() {
  pinMode(sensorPin, INPUT_PULLUP); // pad to GND when sat
  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);

  Serial.begin(9600);

  // Initialize raw state
  lastRawClosed = (digitalRead(sensorPin) == LOW);
  stableClosed = lastRawClosed;
  sameCount = 1;
  occupied = stableClosed;
}

void loop() {
  unsigned long now = millis();

  // Scan at low rate
  static unsigned long lastScanTime = 0;
  if (now - lastScanTime >= SCAN_INTERVAL_MS) {
    lastScanTime = now;

    bool rawClosed = (digitalRead(sensorPin) == LOW);

    // Count consecutive identical raw readings
    if (rawClosed == lastRawClosed) {
      if (sameCount < REQUIRED_CONSECUTIVE) sameCount++;
    } else {
      sameCount = 1;
      lastRawClosed = rawClosed;
    }

    // Commit new stable state after N consecutive same readings
    if (sameCount >= REQUIRED_CONSECUTIVE && rawClosed != stableClosed) {
      stableClosed = rawClosed;

      bool newOccupied = stableClosed; // closed => occupied
      if (newOccupied != occupied) {
        occupied = newOccupied;

        if (occupied) {
          Serial.println("Chair occupied");
          sitTimerRunning = true;
          sitTimerStart = now;
          reminderActive = false; // clear any prior reminder
        } else {
          Serial.println("Chair unoccupied");
          sitTimerRunning = false;
          reminderActive = false;
          stopBuzzer();
        }
      }
    }

    // Optional debug
    Serial.print("rawClosed=");
    Serial.print(rawClosed);
    Serial.print(" sameCount=");
    Serial.print(sameCount);
    Serial.print(" stableClosed=");
    Serial.print(stableClosed);
    Serial.print(" occupied=");
    Serial.println(occupied ? "true" : "false");
  }

  // Check for timer expiry
  if (sitTimerRunning && occupied && !reminderActive) {
    if (now - sitTimerStart >= SIT_TIMER_MS) {
      reminderActive = true;
      Serial.println("Time to stand up!");
      // start beeping (handled below)
      lastBeepToggle = now;
      beepOn = false;
      stopBuzzer();
    }
  }

  // If reminder is active and you're still sitting, beep periodically
  if (reminderActive && occupied) {
    runBeepPattern(now);
  }
}

// ---- buzzer helpers ----

void runBeepPattern(unsigned long now) {
  if (!beepOn) {
    // currently OFF -> turn ON after OFF duration
    if (now - lastBeepToggle >= BEEP_OFF_MS) {
      beepOn = true;
      lastBeepToggle = now;
      tone(buzzerPin, 2000); // 2kHz beep
    }
  } else {
    // currently ON -> turn OFF after ON duration
    if (now - lastBeepToggle >= BEEP_ON_MS) {
      beepOn = false;
      lastBeepToggle = now;
      noTone(buzzerPin);
    }
  }
}

void stopBuzzer() {
  noTone(buzzerPin);
  beepOn = false;
}
