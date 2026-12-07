/*
- Digital Dial Lock with a 60-second Time Limit
- Authors: Minh Tan Nguyen, Saharu Takizawa
- Purpose: This program simulates an digital dial lock with 4-digit
-          password using Arduino Uno circuit.
- Buttons: D9 = Up, D10 = Back, D11 = Enter, D2 = reset (interrupt)
- Outputs: D3-D8 = LCD, D12 = Buzzer, D13 = Servo Motor
- Timer2 interrupts every 1 ms for 60-second as the time base. 
 */

#include <LiquidCrystal.h>
#include <Servo.h>

/*================ Hardware Constants ================*/
LiquidCrystal lcd(3, 4, 5, 6, 7, 8);
Servo servoMotor;

const byte buttonPin1 = 9;              // Up
const byte buttonPin2 = 10;             // Back
const byte buttonPin3 = 11;             // Enter
const byte buttonPin4 = 2;              // Reset
const byte buzzerPin = 12;
const byte servoPin = 13;

/*================ Settings Constants ================*/
const byte debounceTime = 15;           // ms
const int ONE_SECOND = 1000;            // ms
const byte incorrectLimit = 3;          // Wrong attemps before the constant alarm
const byte countdownTime = 60;          // seconds
const byte password[] = {6, 7, 7, 6};
const String idleMsg1 = "Press Enter";
const String idleMsg2 = "to Start";
const String passwordPrompt = "Enter password: ";
const String timeOutMsg = "TIME OUT...";
const String correctMsg = "Correct Password";
const String incorrectMsg = "Wrong Password ";
const String warningMsg = "Calling Police..";
const String startDigits = "0000";
const String startTimer = "00";

/*================ Lock State Variables ================*/
bool idle = true;                       // True before user presses Enter to start
byte inputs[] = {0, 0, 0, 0};           // Input digits so far
byte column = 0;                        // Cursor position (0-3)
byte buttonCount = 0;                   // The current digit value being edited
byte incorrectCount = 0;                // The current wrong attemps
bool isCorrect = false;                 // Correct password flag
bool timeOut = false;                   // Time out flag
byte servoMode = 0;                      // Servo mode: 0 = locked, 1 = unlocked

/*================ Countdown Variables ================*/
unsigned long lastTimerUpdate = 0;      // Tick of the last 1-second update
byte remainingSeconds = countdownTime;  // Set remainingSeconds to countdownTime

/*================ Debounce Variables ================*/
// Up Button
unsigned long lastChangeTime = 0;
byte lastReading = LOW;
byte stableState = LOW;

// Back Button
unsigned long lastChangeTime1 = 0;
byte lastReading1 = LOW;
byte stableState1 = LOW;

// Enter Button
unsigned long lastChangeTime2 = 0;
byte lastReading2 = LOW;
byte stableState2 = LOW;

/*================ Interrupts Variables ================*/
volatile unsigned long msTicks = 0;     // 1 ms per tick
volatile bool reset = false;            // Set by Reset button

/*================ Setup and Main Loop ================*/
/**
- setup() runs once at the power-up: Sets the pin, LCD, servo, reset interrupt and Timer2.
 */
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
    lcd.begin(16, 2);                   // Sets 16 columns and 2 rows
    lcd.print(idleMsg1);
    lcd.setCursor(0, 1);
    lcd.print(idleMsg2);

    // Servo set up
    servoMode = 0;
    servoHandler(servoMode);            // Lock

    // Timer2 setup
    setupTimer2();
}

/**
- loop() runs repeatedly. It handles reset, the countdown and the buttons.
 */
void loop() {
    if (reset) {
        reset = false;
        // Reset is enabled if it's in Correct Password and Constant Alarm states
        if (isCorrect || incorrectCount == incorrectLimit) {
            systemReset();
        }
    }

    if (isCorrect) {
        return;
    }

    if (incorrectCount == incorrectLimit) {
        constantAlarm();
        return;
    }

    if (idle) {
        enterButtonHandler();
        return;
    }

    updateTimer();
    if (!timeOut) {
        increaseButtonHandler();
        backwardButtonHandler();
    }
    enterButtonHandler();
}

/*================ Interrupts and Timer Setup ================*/
/**
- setupTimer2() configures Timer2 to interrupt every 1 ms using CTC mode.
- With prescaler 64, 16 MHz/64 = 250,000 counts per second, so 250 counts (0-249) = 1 ms.
- Timer2 is used because Servo library already uses Timer1.
 */
void setupTimer2() {
    noInterrupts();
    TCCR2A = 0;                         // Clear the old Timer2 settings
    TCCR2B = 0;
    TCNT2 = 0;                          // Start counting at 0
    OCR2A = 249;                        // Compare value for 1ms
    TCCR2A |= (1 << WGM21);             // CTC mode
    TCCR2B |= (1 << CS22);              // Prescaler 64
    TIMSK2 |= (1 << OCIE2A);            // Turn on the compare A interrupt
    interrupts();
}

/**
- Timer2 interrupt, runs every 1 ms. It increments msTicks.
 */
ISR(TIMER2_COMPA_vect) {
    msTicks++;
}

/**
- Reset button external interrupt. It sets reset flag.
 */
void resetButtonISR() {
    reset = true;
}

/*================ Countdown Functions ================*/
/**
- getTicks() returns the msTicks value with disabling interrupt.
 */
unsigned long getTicks() {
    noInterrupts();
    unsigned long t = msTicks;
    interrupts();
    return t;
}

/**
- updateTimer() counts down one per second and updates the display.
- When the time is 0, it sets the timeOut flag and reset to idle state.
 */
void updateTimer(){
  	if (getTicks() - lastTimerUpdate >= ONE_SECOND) {
  	    lastTimerUpdate = getTicks();

        if (remainingSeconds > 0) {
            remainingSeconds--;
     	} else {
            timeOut = true;
            // Update the display after time out
		    lcd.setCursor(14, 1);
            lcd.print("00");
            resetToIdle();
            return;
        }
    
        // Update the time countdown on LCD
        lcd.setCursor(14, 1);
        if (remainingSeconds < 10) {
            lcd.print("0");
        }
        lcd.print(remainingSeconds);
        
        // Bring back the cursor to current digit position
        lcd.setCursor(column, 1);
    }
}

/**
- resetTimer() puts the countdown back to countdownTime and displays it.
 */
void resetTimer() {
    remainingSeconds = countdownTime;   // Reset remainingSeconds
    lastTimerUpdate = getTicks();       // Reset the lastTimerUpdate
    
  	// Reset the time display
    lcd.setCursor(14, 1);
    lcd.print(countdownTime);
    lcd.setCursor(column, 1);
}

/**
- After a time out, resetToIdle() clears the typed digits and displays the time out message.
 */
void resetToIdle() {
  	column = 0;                         // Bring back the cursor to intial position
    // Reset all the digits
  	buttonCount = 0;
	for (int i = 0; i < 4; i++) {
      inputs[i] = 0;
	}

    // Print time out message
    lcd.clear();
    lcd.setCursor(0, 0); 
    lcd.print(timeOutMsg);
}

/*================ Button Functions ================*/
/**
- increaseButtonHandler() adds 1 to the current digit (9 goes back to 0).
- It also handles debounce. A reading counts only after it is steady for debounceTime ms.
 */
void increaseButtonHandler() {
    int currentReading = digitalRead(buttonPin1);

    if (lastReading != currentReading) {
        lastChangeTime = millis();
        lastReading = currentReading;
    }

    if (millis() - lastChangeTime > debounceTime) {

        if (currentReading != stableState) {

            stableState = currentReading;           // Update stableState

            inputs[column] = buttonCount;           // Save the current digit in inputs array

            if (stableState == HIGH) {              // Only increase digit if press the button (HIGH)
                if (++buttonCount > 9) {            // Back to 0 if buttonCount > 9
                    buttonCount = 0;
                }
                // Update increased digit
                lcd.setCursor(column, 1);
                lcd.print(buttonCount);
                lcd.setCursor(column, 1);           // Keep cursor in the current position
            }
            
        }

    }
}

/**
- backwardButtonHandler() moves the cursor to the previous digit.
- It also handles debounce. A reading counts only after it is steady for debounceTime ms.
 */
void backwardButtonHandler() {
    int currentReading = digitalRead(buttonPin2);

    if (currentReading != lastReading1) {
        lastChangeTime1 = millis();
        lastReading1 = currentReading;
    }

    if (millis() - lastChangeTime1 > debounceTime) {

        if (currentReading != stableState1) {

            stableState1 = currentReading;          // Update stableState1

            if (stableState1 == HIGH && column != 0) {         // Only run if press the button (HIGH) and column != 0 (can't have negative column)
                buttonCount = inputs[--column];     // Go to the previous column and load the input of that position
                // Update blink cursor
                lcd.setCursor(column, 1);
                lcd.blink();
            }

        }

    }
}

/**
- enterButtonHandler() moves to the next digit, or checks the password after 4th digit.
- After a time out, it would restart the system.
- It also handles debounce. A reading counts only after it is steady for debounceTime ms.
 */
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

                // Start from initial idle screen when Enter is pressed
                if (idle) {
                    idle = false;
                    lcd.clear();
                    lcd.setCursor(0, 0);
                    lcd.print(passwordPrompt);
                    lcd.setCursor(0, 1);
                    lcd.print(startDigits);
                    lcd.setCursor(14, 1);
                    lcd.print(countdownTime);
                    lcd.setCursor(column, 1);
                    lcd.blink();
                    resetTimer();
                    return;
                }

			    // After time out, hit enter button to be back
                if (timeOut) {
  				    timeOut = false;

                    // Reset the number display
                    lcd.setCursor(0, 1);
                    lcd.print(startDigits);          // Reset to 0000
                    lcd.noBlink();
                    
                    // Blink cursor set up
                    lcd.setCursor(0, 1);
                    lcd.blink();

                    // Print the input prompt or wrong message
                    lcd.setCursor(0, 0);
                    if (incorrectCount == 0) {
                        lcd.print(passwordPrompt);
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
                            lcd.print(correctMsg);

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
                        lcd.print(startDigits);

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

/**
- checkPassword() returns true only if all 4 digits match the password.
 */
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

/*================ Servo and Buzzer Functions ================*/
/**
- servoHandler() moves the lock servo.
- Mode 0 = lock (0 degrees), 1 = unlocked (180 degrees).
 */
void servoHandler(int mode) {
    switch (mode) {
        case 0:
            servoMotor.write(0);
            break;
        case 1:
            servoMotor.write(180);
    }
    
}

/**
- normalAlarm() starts 4 beeps and returns right away using delay().
 */
void normalAlarm() {
    for (int i = 1; i <= 4; i++) {
        digitalWrite(buzzerPin, HIGH);
        delay(200);
        digitalWrite(buzzerPin, LOW);
        delay(200);
    }
}

/**
- constantAlarm() uses delay() to create an alarm that repeats until reset.
 */
void constantAlarm() {
    digitalWrite(buzzerPin, HIGH);
    delay(200);
    digitalWrite(buzzerPin, LOW);
    delay(200);
}

/*================ System Reset ================*/
/**
- systemReset() returns everything to the starting state.
 */
void systemReset() {
    reset = false;

    // State Variables
    column = 0;
    buttonCount = 0;
    incorrectCount = 0;
    remainingSeconds = countdownTime;
    timeOut = false;
    isCorrect = false;
    idle = true; 		//bring back to idle
    servoMode = 0;
    for (int i = 0; i < 4; i++) {
        inputs[i] = 0;
    }

    // Hardware
    servoHandler(0);        // Lock
    digitalWrite(buzzerPin, LOW);

    // LCD
    lcd.clear();
    lcd.noBlink();
    lcd.setCursor(0, 0);
    lcd.print(idleMsg1);
    lcd.setCursor(0, 1);
    lcd.print(idleMsg2);
}