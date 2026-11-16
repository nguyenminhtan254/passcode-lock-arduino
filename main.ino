#include <LiquidCrystal.h>
#include <Servo.h>

LiquidCrystal lcd(3, 4, 5, 6, 7, 8);
Servo servoMotor;

const int debounceTime = 15;

const int buttonPin1 = 9;
const int buttonPin2 = 10;
const int buttonPin3 = 11;
const int buttonPin4 = 2;
const int buzzerPin = 12;
const int servoPin = 13;

int column = 0;         // Track the column 0-3

// Declare variables for Timer2
volatile unsigned long msTicks = 0; // 1 ms per tick
unsigned long lastTimerUpdate = 0;  // Time reminder
int remainingSeconds = 60;          // How much it left
bool timeOut = false;
const int ONE_SECOND = 1000;
String timeOutMsg="TIME OUT...";

// Declare variables for increaseButtonHandler()
unsigned long lastChangeTime = 0;
int lastReading = LOW;
int stableState = LOW;
int buttonCount = 0;

// Declare variables for backwardButtonHandler()
unsigned long lastChangeTime1 = 0;
int lastReading1 = LOW;
int stableState1 = LOW;

// Declare variables for enterButtonHandler()
unsigned long lastChangeTime2 = 0;
int lastReading2 = LOW;
int stableState2 = LOW;
int incorrectCount = 0;
const int incorrectLimit = 3;
bool isCorrect = false;
String incorrectMsg = "Wrong Password ";
String warningMsg = "Calling Police..";

// Declare variables for servoHandler()
int servoMode = 0;

// Declare variables for resetButtonISR()
volatile bool reset = false;

// Array to save inputs and password
int inputs[] = {0, 0, 0, 0};
int password[] = {1, 2, 4, 3};

void setup() {
    // Pin set up
    pinMode(buttonPin1, INPUT);
    pinMode(buttonPin2, INPUT);
    pinMode(buttonPin3, INPUT);
    pinMode(buttonPin4, INPUT);
    pinMode(buzzerPin, OUTPUT);
    servoMotor.attach(servoPin);
    attachInterrupt(digitalPinToInterrupt(buttonPin4), resetButtonISR, RISING);

    // LCD set up
    lcd.begin(16, 2);       // Sets 16 columns and 2 rows
    lcd.print("Enter password:");

    // Servo set up
    servoMode = 0;
    servoHandler(servoMode);        // Lock

    // Timer2 setup
    setupTimer2();

    // Print the 0 digit at inital state
    lcd.setCursor(0, 1);
    lcd.print("0000");
	
  	// Print the intital timer value
   	lcd.setCursor(14, 1);
	lcd.print("60");
    
    // Blink cursor set up
	lcd.setCursor(column, 1);
    lcd.blink();
}

void loop() {
    if (reset) {
        systemReset();
    }

    if (isCorrect) {
        return;
    }

    if (incorrectCount == incorrectLimit) {
        constantAlarm();
        return;
    }

    updateTimer();
    if (!timeOut) {
        increaseButtonHandler();
        backwardButtonHandler();
    }
    enterButtonHandler();
}

/*================Timer Functions================*/
void setupTimer2() {
    noInterrupts();
    TCCR2A = 0;         // Clear the old Timer2 settings
    TCCR2B = 0;
    TCNT2 = 0;          // Start counting at 0
    OCR2A = 249;        // Compare value for 1ms
    TCCR2A |= (1 << WGM21);      // CTC mode
    TCCR2B |= (1 << CS22);       // Prescaler 64
    TIMSK2 |= (1 << OCIE2A);     // Turn on the compare A interrupt
    interrupts();
}

// ISR: Run every 1 ms.
ISR(TIMER2_COMPA_vect) {
    msTicks++;
}

// Read msTicks
unsigned long getTicks() {
    noInterrupts();
    unsigned long t = msTicks;
    interrupts();
    return t;
}

void resetTimer() {
    remainingSeconds = 60;
    lastTimerUpdate = getTicks();   // Reset the time reminder
    
  	// Reset the time display
    lcd.setCursor(14, 1);
    lcd.print("60");
}

void resetToIdle() {
  	column = 0;                     // Bring back the cursor to intial position
  	buttonCount = 0;                // Reset all the digit
	for (int i = 0; i < 4; i++) {
      inputs[i] = 0;
	}

    // Time out message
    lcd.clear();
    lcd.setCursor(0, 0); 
    lcd.print(timeOutMsg);

}

void updateTimer(){
  	if (getTicks() - lastTimerUpdate >= ONE_SECOND) {
  	    lastTimerUpdate = getTicks();

        if (remainingSeconds > 0) {
            remainingSeconds--;
     	} else {
            timeOut = true;
            // Update the display
		    lcd.setCursor(14, 1);
            lcd.print("00");
            resetToIdle();
            return;
        }
    
        // Update the print
        lcd.setCursor(14, 1);
        if (remainingSeconds < 10) {
            lcd.print("0");
        }
        lcd.print(remainingSeconds);
        
        // Bring back the cursor
        lcd.setCursor(column, 1);
    }
}

/*================Button Functions================*/
void increaseButtonHandler() {
    int currentReading = digitalRead(buttonPin1);

    if (lastReading != currentReading) {
        lastChangeTime = millis();
        lastReading = currentReading;
    }

    if (millis() - lastChangeTime > debounceTime) {

        if (currentReading != stableState) {

            stableState = currentReading;       // Update stableState

            inputs[column] = buttonCount;       // Save the current digit in inputs array

            if (stableState == HIGH) {          // Only increase digit if press the button (HIGH)
                if (++buttonCount > 9) {        // Back to 0 if buttonCount > 9
                    buttonCount = 0;
                }
                // Update increased digit
                lcd.setCursor(column, 1);
                lcd.print(buttonCount);
                lcd.setCursor(column, 1);       // Keep cursor in the current position
            }
            
        }

    }
}

void backwardButtonHandler() {
    int currentReading = digitalRead(buttonPin2);

    if (currentReading != lastReading1) {
        lastChangeTime1 = millis();
        lastReading1 = currentReading;
    }

    if (millis() - lastChangeTime1 > debounceTime) {

        if (currentReading != stableState1) {

            stableState1 = currentReading;      // Update stableState1

            if (stableState1 == HIGH && column != 0) {         // Only run if press the button (HIGH) and column != 0 (can't have negative column)
                buttonCount = inputs[--column]; // Go to the previous column and load the input of that position
                // Update blink cursor
                lcd.setCursor(column, 1);
                lcd.blink();
            }

        }

    }
}

void enterButtonHandler() {
    int currentReading = digitalRead(buttonPin3);

    if (lastReading2 != currentReading) {
        lastChangeTime2 = millis();
        lastReading2 = currentReading;
    }

    if (millis() - lastChangeTime2 > debounceTime) {

        if (currentReading != stableState2) {

            stableState2 = currentReading;      // Update stableState2

            if (stableState2 == HIGH) {         // Only run if press the button (HIGH)

			    // After time out, hit enter button to be back
                if (timeOut) {
  				    timeOut = false;

                    // Reset the number display
                    lcd.setCursor(0, 1);
                    lcd.print("0000");          // Reset to 0000
                    lcd.noBlink();
                    
                    // Blink cursor set up
                    lcd.setCursor(0, 1);
                    lcd.blink();

                    // Print the input prompt or wrong message
                    lcd.setCursor(0, 0);
                    if (incorrectCount == 0) {
                        lcd.print("Enter password:");
                    } else {
                        lcd.print(incorrectMsg);
                        lcd.print(incorrectCount);
                    }

    			    resetTimer();
    			    return;
  				}

                if (column == 3) {              // If column == 3, we have got all the password and use checkPasword() to verify it

                        // Verify password
                        if (checkPassword()) {
                            // Open the door (servo mode 1)
                            servoMode = 1;
                            servoHandler(servoMode);

                            // Clear the LCD and print message
                            lcd.clear();
                            lcd.noBlink();
                            lcd.setCursor(0, 0);
                            lcd.print("Correct Password");

                            isCorrect = true;
                            return;
                        } else {
                            lcd.setCursor(0, 0);
                            incorrectCount++;       // Update incorrectCount
                            lcd.print(incorrectMsg);
                            lcd.print(incorrectCount);

                            normalAlarm();          // Call normal alarm

                            // Clear the LCD and print message
                            if (incorrectCount == incorrectLimit) {
                                lcd.clear();
                                lcd.noBlink();
                                lcd.setCursor(0, 0);
                                lcd.print(warningMsg);
                                return;
                            }
                        }

                        // Reset column and buttonCount
                        column = 0;
                        buttonCount = 0;
                        // Clear inputs array
                        for (int i = 0; i < 4; i++) {
                            inputs[i] = 0;
                        }
                        
                        // Clear input digits on LCD
                        lcd.setCursor(0, 1);
                        lcd.print("0000");

                } else {                        // If column < 3, just increase column and reset buttonCount
                    column++;
                    buttonCount = inputs[column];   // Load the buttonCount from inputs because we can go backward and forward, and it might be not zero
                }

                // Print the digit at inital state
                lcd.setCursor(column, 1);
                lcd.print(buttonCount);

                // Update blink cursor
                lcd.setCursor(column, 1);
                lcd.blink();

            }

        }

    }
}

bool checkPassword() {
    bool isCorrect = true;
    // Use the loop to check every input digit with the password
    for (int i = 0; i < 4; i++) {
        if (inputs[i] != password[i]) {
            isCorrect = false;
            break;
        }
    }

    return isCorrect;
}

void resetButtonISR() {
    reset = true;
}

/*================Servo and Buzzer Functions================*/
// Mode:
// 0 - Lock
// 1 - Open
void servoHandler(int mode) {
    switch (mode) {
        case 0:
            servoMotor.write(0);
            break;
        case 1:
            servoMotor.write(180);
    }
    
}

void normalAlarm() {
    for (int i = 1; i <= 4; i++) {
        digitalWrite(buzzerPin, HIGH);
        delay(200);
        digitalWrite(buzzerPin, LOW);
        delay(200);
    }
}

void constantAlarm() {
    digitalWrite(buzzerPin, HIGH);
    delay(200);
    digitalWrite(buzzerPin, LOW);
    delay(200);
}

/*================System Reset================*/
void systemReset() {
    reset = false;

    // State Variables
    column = 0;
    buttonCount = 0;
    incorrectCount = 0;
    remainingSeconds = 60;
    timeOut = false;
    isCorrect = false;
    servoMode = 0;
    for (int i = 0; i < 4; i++) {
        inputs[i] = 0;
    }

    // Hardware
    servoHandler(0);        // Lock
    digitalWrite(buzzerPin, LOW);

    // LCD
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Enter password:");
    lcd.setCursor(0, 1);
    lcd.print("0000");
    lcd.setCursor(14, 1);
    lcd.print("60");
    lcd.setCursor(column, 1);
    lcd.blink();

    // Timer
    lastTimerUpdate = getTicks();
}