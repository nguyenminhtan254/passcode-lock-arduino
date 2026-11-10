#include <LiquidCrystal.h>
#include <Servo.h>

LiquidCrystal lcd(2, 3, 4, 5, 6, 7);
Servo servoMotor;

const int debounceTime = 15;

const int buttonPin1 = 8;
const int buttonPin2 = 9;
const int buttonPin3 = 10;
const int buttonPin4 = 11;
const int buzzerPin = 12;
const int servoPin = 13;

int column = 0;         // Track the column 0-3

// Declare variables for timer / timeout
unsigned long lastTimerUpdate = 0; // time reminder
unsigned long lastInputTime = 0;   // reminder of when the botton activate
int remainingSeconds = 60;         // how much it left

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

// Declare variables for servoHandler()
int servoMode = 0;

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

    // LCD set up
    lcd.begin(16, 2);       // Sets 16 columns and 2 rows
    lcd.print("Enter password:");

    // Servo setup
    servoMode = 0;
    servoHandler(servoMode);        // Lock

    // Print the 0 digit at inital state
    lcd.setCursor(0, 1);
    lcd.print("0000");
	
  	//print the intital timer value
   	lcd.setCursor(14, 1);
	lcd.print("60");
	lcd.setCursor(column, 1);
    lcd.blink();
}

void loop() {
    increaseButtonHandler();
    backwardButtonHandler();
    enterButtonHandler();
  	updateTimer();
}
bool timeOut = false;
  
void resetTimer() {
    remainingSeconds = 60;
    lastTimerUpdate = millis(); // reset the time reminder
    
  	//reset the time display
    lcd.setCursor(14, 1);
    lcd.print("60");
    lcd.setCursor(column, 1);
}

void resetToIdle() {
  	column = 0;// bring back the cursor to intial position
  	buttonCount = 0;// reset all the digit
	for (int i = 0; i < 4; i++) {
      inputs[i] = 0;
	}
  
  	// reset the menue
	lcd.setCursor(0, 0);
  	lcd.print("Enter password:");
	lcd.setCursor(0, 1);
	lcd.print("0000"); //reset to 0000
  
	
}

void updateTimer(){
  	if(millis()-lastTimerUpdate>=1000){
  	lastTimerUpdate=millis();
     
     if(remainingSeconds>0){
       remainingSeconds--;
     	}
     else{//time out
       timeOut = true;;
       //update the display
		lcd.setCursor(14, 1);
		lcd.print("00");
		lcd.setCursor(column, 1);
       	resetToIdle();
		return;
        }
       
     //update the print
     lcd.setCursor(14, 1);
     if(remainingSeconds<10){
       lcd.print("0");
     }
     lcd.print(remainingSeconds);
       
     //bring back the cursol
	lcd.setCursor(column, 1);
    }
}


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
			//update the timer only when the enter botton 	
              if(timeOut){
  				timeOut=false;
    			resetTimer();
    			return;
  				}
                if (column == 3) {              // If column == 3, we have got all the password and use checkPasword() to verify it

                    // Verify password
                    if (checkPassword()) {
                        lcd.setCursor(0, 0);
                        lcd.print("Correct Password");

                        servoMode = 1;
                        servoHandler(servoMode);
                    } else {
                        lcd.setCursor(0, 0);
                        incorrectCount++;       // Update incorrectCount
                        lcd.print("Wrong Password ");
                        lcd.print(incorrectCount);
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

// Mode:
// 0 - Lock
// 1 - Open
void servoHandler(int mode) {
    if (mode == 0) {
        servoMotor.write(0);
    } else if (mode == 1) {
        servoMotor.write(180);
    }
}