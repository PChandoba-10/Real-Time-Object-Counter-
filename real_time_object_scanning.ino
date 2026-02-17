// Pin Definitions for 7-segment displays
int segR[] = {12, 13, A0, A1, A2, A3, A4}; // Right digit segments
int segL[] = {5, 6, 7, 8, 9, 10, 11};      // Left digit segments

// IR Sensor Pins (A, B, C in sequence)
const int irA = 2;    
const int irB = 3;    
const int irC = 4;    

// Segment patterns for digits 0-9 (Common Anode)
const byte digitPatterns[10] = {
  0b0000001,  // 0
  0b1001111,  // 1
  0b0010010,  // 2
  0b0000110,  // 3
  0b1001100,  // 4
  0b0100100,  // 5
  0b0100000,  // 6
  0b0001111,  // 7
  0b0000000,  // 8
  0b0000100   // 9
};

// Counter variables
int count = 0;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

// Sensor tracking variables
bool aActivated = false;
bool bActivated = false;
bool cActivated = false;

void setup() {
  // Initialize 7-segment display pins
  for (int i = 0; i < 7; i++) {
    pinMode(segR[i], OUTPUT);
    pinMode(segL[i], OUTPUT);
  }

  // Initialize IR sensors with pull-up resistors
  pinMode(irA, INPUT_PULLUP);
  pinMode(irB, INPUT_PULLUP);
  pinMode(irC, INPUT_PULLUP);
  
  Serial.begin(9600);
}

void displayDigit(int digit, int segPins[]) {
  if (digit < 0 || digit > 9) return;
  byte pattern = digitPatterns[digit];
  for (int i = 0; i < 7; i++) {
    digitalWrite(segPins[i], bitRead(pattern, i));
  }
}

void displayNumber(int num) {
  if (num < 0 || num > 99) return;
  displayDigit(num / 10, segL);  // Left digit
  displayDigit(num % 10, segR);  // Right digit
}

void handleCounter() {
  int aRead = digitalRead(irA);
  int bRead = digitalRead(irB);
  int cRead = digitalRead(irC);

  // Check if A is triggered first
  if (aRead == LOW && !bActivated && !cActivated && millis() - lastDebounceTime > debounceDelay) {
    aActivated = true;
    lastDebounceTime = millis();
    Serial.println("A activated (Forward sequence started)");
  }

  // If A was triggered, check for B next
  if (aActivated && bRead == LOW && !cActivated && millis() - lastDebounceTime > debounceDelay) {
    bActivated = true;
    lastDebounceTime = millis();
    Serial.println("B activated (Forward sequence in progress)");
  }

  // If A & B were triggered, check for C to complete forward sequence
  if (aActivated && bActivated && cRead == LOW && millis() - lastDebounceTime > debounceDelay) {
    count = min(count + 1, 99);  // Increment count (max 99)
    Serial.println("C activated (Forward sequence complete! +1)");
    resetSequence();
  }

  // Check if C is triggered first (reverse sequence)
  if (cRead == LOW && !bActivated && !aActivated && millis() - lastDebounceTime > debounceDelay) {
    cActivated = true;
    lastDebounceTime = millis();
    Serial.println("C activated (Reverse sequence started)");
  }

  // If C was triggered, check for B next
  if (cActivated && bRead == LOW && !aActivated && millis() - lastDebounceTime > debounceDelay) {
    bActivated = true;
    lastDebounceTime = millis();
    Serial.println("B activated (Reverse sequence in progress)");
  }

  // If C & B were triggered, check for A to complete reverse sequence
  if (cActivated && bActivated && aRead == LOW && millis() - lastDebounceTime > debounceDelay) {
    count = max(count - 1, 0);  // Decrement count (min 0)
    Serial.println("A activated (Reverse sequence complete! -1)");
    resetSequence();
  }
}

// Reset sensor tracking variables
void resetSequence() {
  aActivated = false;
  bActivated = false;
  cActivated = false;
  Serial.println("Sequence reset. Ready for next detection.");
}

void loop() {
  handleCounter();
  displayNumber(count);
  
  // Serial monitoring
  Serial.print("Current Count: ");
  Serial.println(count);
  
  delay(10);
}