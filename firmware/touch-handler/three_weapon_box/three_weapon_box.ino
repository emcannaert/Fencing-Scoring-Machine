//============
// #defines
//============

#include <SoftwareSerial.h>

#define DEBUG 0
#define BUZZERTIME  1000  // length of time the buzzer is kept on after a hit (ms)
#define LIGHTTIME   3000  // length of time the lights are kept on after a hit (ms)
#define BAUDRATE   9600  // baudrate of the serial debug interface

// RGB LED STRIP or PANEL
#include <FastLED.h>
#define COLOR_ORDER GRB

//============
// Pin Setup
//============
//const uint8_t shortLEDA  =  8;    // Short Circuit A Light // what do these do?
//const uint8_t shortLEDB  = 13;    // Short Circuit A Light



// RED = LEFT = FENCER A, GREEN = RIGHT = FENCER B
//const uint8_t groundPinA = A0;    // Ground A pin - Analog
const uint8_t weaponPinA = A1;    // Weapon A pin - Analog
const uint8_t lamePinA   = A2;    // Lame   A pin - Analog (Epee return path)
const uint8_t lamePinB   = A3;    // Lame   B pin - Analog (Epee return path)
const uint8_t weaponPinB = A4;    // Weapon B pin - Analog
//const uint8_t groundPinB = A5;    // Ground B pin - Analog

const uint8_t modePin    =  2;        // Mode change button interrupt pin 0 (digital pin 2)
const uint8_t buzzerPin  =  3;        // buzzer pin
const uint8_t modeLeds[] = {4, 5, 6}; // LED pins to indicate weapon mode selected {f e s}


const uint8_t leftLightSerialTx  = 8; //  PREVIOUSLY: HITLEFT_SB = left touch flag for scoreboard module
const uint8_t leftLightSerialRx  = 7; // PREVIOUSLY: HITRIGHT_SB = right touch flag for scoreboard module

const uint8_t rightLightSerialTx   = A0; 
const uint8_t rightLightSerialRx   = A5; 
 
//const uint8_t megaSerialTxPin   = 8; // PREVIOUSLY: OTLEFT_SB = left off target flag for scoreboard module
//const uint8_t megaSerialRxPin   = 7; // PREVIOUSLY: OTRIGHT_SB = right off target flag for scoreboard module


//=========================
// values of analog reads
//=========================
int weaponA = 0;
int weaponB = 0;
int lameA   = 0;
int lameB   = 0;
int groundA = 0;
int groundB = 0;

//=======================
// depress and timeouts
//=======================
long depressAtime = 0;
long depressBtime = 0;
bool lockedOut    = false;

//==========================
// Lockout & Depress Times
//==========================
// the lockout time between hits for foil is 300ms +/-25ms
// the minimum amount of time the tip needs to be depressed for foil 14ms +/-1ms
// the lockout time between hits for epee is 45ms +/-5ms (40ms -> 50ms)
// the minimum amount of time the tip needs to be depressed for epee 2ms
// the lockout time between hits for sabre is 170ms +/-10ms
// the minimum amount of time the tip needs to be depressed (in contact) for sabre 0.1ms -> 1ms
// These values are stored as micro seconds for more accuracy
//                         foil   epee   sabre
const long lockout [] = {300000,  40000, 170000};  // the lockout time between hits
const long depress [] = { 14000,   2000,   1000};  // the minimum amount of time the tip needs to be depressed

//=================
// mode constants
//=================
const uint8_t FOIL_MODE  = 0;
const uint8_t EPEE_MODE  = 1;
const uint8_t SABRE_MODE = 2;

uint8_t currentMode = EPEE_MODE;  // otherwise the buzzer is irritating until two weapons are connected.

volatile bool modeJustChangedFlag = false;
volatile unsigned long lastInterruptTime = 0;

//=========
// states
//=========
boolean depressedA  = false;
boolean depressedB  = false;
boolean hitOnTargA  = false;
boolean hitOffTargA = false;
boolean hitOnTargB  = false;
boolean hitOffTargB = false;

/*
// old pin setup
const uint8_t shortLEDA  =  8;    // Short Circuit A Light
const uint8_t onTargetA  =  9;    // On Target A Light
const uint8_t offTargetA = 10;    // Off Target A Light
const uint8_t offTargetB = 11;    // Off Target B Light
const uint8_t onTargetB  = 12;    // On Target B Light
const uint8_t shortLEDB  = 13;    // Short Circuit A Light
*/

SoftwareSerial leftLightSerial(leftLightSerialRx, leftLightSerialTx); // need to create serial connections (read and write) to Mega and both colorduinos (send)
SoftwareSerial rightLightSerial(rightLightSerialRx, rightLightSerialTx); 

#ifdef TEST_ADC_SPEED
long now;
long loopCount = 0;
bool done = false;
#endif

//================
// Configuration
//================
void setup() 
{

  Serial.begin(BAUDRATE);
  rightLightSerial.begin(BAUDRATE); //115200
  leftLightSerial.begin(BAUDRATE); //115200
  // set the internal pullup resistor on modePin
  pinMode(modePin, INPUT_PULLUP);

  // add the interrupt to the mode pin (interrupt is pin 0)
  attachInterrupt(modePin - 2, changeMode, FALLING);
  pinMode(modeLeds[0], OUTPUT);
  pinMode(modeLeds[1], OUTPUT);
  pinMode(modeLeds[2], OUTPUT);

  // set the light pins to outputs
  //pinMode(shortLEDA,  OUTPUT);
  //pinMode(shortLEDB,  OUTPUT);
  pinMode(buzzerPin,  OUTPUT);

  //pinMode(A0, INPUT);
  pinMode(A1, INPUT);
  pinMode(A2, INPUT);

  // Fencer B
  pinMode(A3, INPUT);
  pinMode(A4, INPUT);
  //pinMode(A5, INPUT);

  //pinMode(megaSerialTxPin, OUTPUT);

  //leftLightSerial.begin(9600);   _____        

  //rightLightSerial.begin(9600);   

  //SoftwareSerial megaSerial(10, 2); 
  //megaSerial.begin(9600);  

  // RGB LED STRIP
  Serial.println("TESTING: Lights ");
  
  
  //testLights();

  digitalWrite(modeLeds[currentMode], HIGH);
  
  Serial.println("TESTING: Values reset");
  resetValues();

  // alisdair - choose mode before starting

  unsigned long now;
  unsigned long startloop;
  uint8_t startMode = currentMode;
  digitalWrite(modeLeds[0],  LOW);
  digitalWrite(modeLeds[1],  LOW);
  digitalWrite(modeLeds[2],  LOW);
  // turn on current mode light
  digitalWrite(modeLeds[currentMode],  HIGH);

  Serial.print("TESTING: Lighting current mode ");
  Serial.print(currentMode);
  
  startloop = millis();
  while ( millis() - startloop <= 5000) 
  {

    // search for changes in the blade mode
    if (modeJustChangedFlag) 
    {
      if (currentMode == 2) currentMode = 0;
      else currentMode++;

      setModeLeds();
      startloop = millis();

      Serial.print("# Mode changed to: ");
      switch (currentMode) 
      {
        case 0:
          Serial.println("Mode is Foil");
          break;
        case 1:
          Serial.println("Mode is Epee");
          break;
        case 2:
          Serial.println("Mode is Sabre");
          break;
      }
      //     Serial.println(currentMode);
      modeJustChangedFlag = false;
      unsigned long currentMillis = millis();
      while ((millis() - currentMillis) < 1000) { }  // 1s pause
    }

    if (currentMode != startMode) 
    {

      // turn off mode lights
      digitalWrite(modeLeds[0],  LOW);
      digitalWrite(modeLeds[1],  LOW);
      digitalWrite(modeLeds[2],  LOW);

      // turn on current mode light
      digitalWrite(modeLeds[currentMode],  HIGH);
      buzz();
      //    digitalWrite(buzzerPin,  HIGH);
      //    delay(100);
      //    digitalWrite(buzzerPin,  LOW);
    }
    startMode = currentMode;
    //   delay(250);
  }
}


//============
// Main Loop
//============
void loop() 
{
  beep();


  digitalWrite(modeLeds[currentMode], HIGH);

  Serial.println("# Starting.........");


  // use a while as a main loop as the loop() has too much overhead for fast analogReads
  // we get a 3-4% speed up on the loop this way
  while (1) 
  {

    //Serial.print("TESTING: loop ");

    checkIfModeChanged();
    // read analog pins
    weaponA = analogRead(weaponPinA);
    weaponB = analogRead(weaponPinB);

    lameA   = analogRead(lamePinA);
    lameB   = analogRead(lamePinB);

    Serial.print("Weapon A ADC: ");
    Serial.print(weaponA);
    Serial.print(", weapon B ADC: ");
    Serial.print(weaponB);
    Serial.print(", lame A / lame B ADC: ");
    Serial.print(lameA);
    Serial.print(" / ");
    Serial.println(lameB); 


    signalHits(); // if there has been a hit, send information to the touch light and do a short pause
    
    if(!lockedOut)
    {
      if      (currentMode == FOIL_MODE)  foil();
      else if (currentMode == EPEE_MODE)  epee();
      else if (currentMode == SABRE_MODE) sabre();
    }

#ifdef TEST_ADC_SPEED
    if (loopCount == 0) 
    {
      now = micros();
    }
    loopCount++;
    if ((micros() - now >= 1000000) && done == false) 
    {
      Serial.print("# ");
      Serial.print(loopCount);
      Serial.println(" readings in 1 sec");
      done = true;
    }
#endif
  }
}


//=====================
// Mode pin interrupt, enhanced to eliminate ISR signal "bouncing"
//=====================
void changeMode() 
{
  // set a flag to keep the time in the ISR to a 
  unsigned long interruptTime = millis();
  //modeJustChangedFlag = true;
  if (interruptTime - lastInterruptTime > 250) 
  {
    modeJustChangedFlag = true;
    lastInterruptTime = interruptTime;
  }
}


//============================
// Sets the correct mode led
//============================
void setModeLeds() 
{
  digitalWrite(modeLeds[0],  LOW);
  digitalWrite(modeLeds[1],  LOW);
  digitalWrite(modeLeds[2],  LOW);

  // turn on current mode light
  digitalWrite(modeLeds[currentMode],  HIGH);

  buzz();

}


//========================
// Run when mode changed
//========================
void checkIfModeChanged() 
{
  if (modeJustChangedFlag) 
  {
    //    if (digitalRead(modePin)) {
    if (currentMode == 2)
      currentMode = 0;
    else
      currentMode++;
    //    }
    setModeLeds();


#ifdef DEBUG
    Serial.print("# Mode changed to: ");
    switch (currentMode) 
    {
      case 0:
        Serial.println("Foil");
        break;
      case 1:
        Serial.println("Epee");
        break;
      case 2:
        Serial.println("Sabre");
        break;
    }

    //  Serial.println(currentMode);
#endif
    modeJustChangedFlag = false;
    unsigned long currentMillis = millis();
    while ((millis() - currentMillis) < 500) { }  // short pause
  }
}


//===================
// Main foil method
//===================
void foil() 
{

  long now = micros();
  if (((hitOnTargA || hitOffTargA) && (depressAtime + lockout[0] < now)) ||
      ((hitOnTargB || hitOffTargB) && (depressBtime + lockout[0] < now))) 
  {
    lockedOut = true;
  }

  // weapon A
  if (hitOnTargA == false && hitOffTargA == false) 
  { // ignore if A has already hit
    // off target
    if (900 < weaponA && lameB < 100) 
    {
      if (!depressedA) 
      {
        depressAtime = micros();
        depressedA   = true;
      } 
      else 
      {
        if (depressAtime + depress[0] <= micros()) 
        {
          hitOffTargA = true;
        }
      }
    } 
    else 
    {
      // on target
      if (400 < weaponA && weaponA < 600 && 400 < lameB && lameB < 600) 
      {
        if (!depressedA) 
        {
          depressAtime = micros();
          depressedA   = true;
        } 
        else 
        {
          if (depressAtime + depress[0] <= micros()) 
          {
            hitOnTargA = true;
          }
        }
      } 
      else 
      {
        // reset these values if the depress time is short.
        depressAtime = 0;
        depressedA   = 0;
      }
    }
  }

  // weapon B
  if (hitOnTargB == false && hitOffTargB == false) 
  { // ignore if B has already hit
    // off target
    if (900 < weaponB && lameA < 100) 
    {
      if (!depressedB) 
      {
        depressBtime = micros();
        depressedB   = true;
      } 
      else 
      {
        if (depressBtime + depress[0] <= micros()) 
        {
          hitOffTargB = true;
        }
      }
    } 
    else 
    {
      // on target
      if (400 < weaponB && weaponB < 600 && 400 < lameA && lameA < 600) 
      {
        if (!depressedB) 
        {
          depressBtime = micros();
          depressedB   = true;
        } 
        else 
        {
          if (depressBtime + depress[0] <= micros()) 
          {
            hitOnTargB = true;
          }
        }
      } 
      else 
      {
        // reset these values if the depress time is short.
        depressBtime = 0;
        depressedB   = 0;
      }
    }
  }
}


//===================
// Main epee method
//===================
void epee() 
{
  long now = micros();
  if ((hitOnTargA && (depressAtime + lockout[1] < now)) || (hitOnTargB && (depressBtime + lockout[1] < now))) 
  {
    lockedOut = true;
    Serial.println("Locked out!!");
  }
  else // this shouldn't be done if already locked out
  {
      // weapon A
    //  no hit for A yet    && weapon depress    && opponent lame touched
    if (hitOnTargA == false) 
    {
      if (400 < weaponA && weaponA < 600 && 400 < lameA && lameA < 600) // are these ADCs?
      {
        if (!depressedA) 
        {
          depressAtime = micros();
          depressedA   = true;
          Serial.println("Depressed blade for fencer A");
        } 
        else 
        {
          if (depressAtime + depress[1] <= micros()) 
          {
            hitOnTargA = true;
            Serial.println("Hit on target registered for fencer A");
          }
        }
      }
      else 
      {
        // reset these values if the depress time is short.
        if (depressedA == true) 
        {
          depressAtime = 0;
          depressedA   = 0;
          Serial.println("Depress time is too short for fencer A, resetting ...");
        }
      }
    }

    // weapon B
    //  no hit for B yet    && weapon depress    && opponent lame touched
    if (hitOnTargB == false) 
    {
      if (400 < weaponB && weaponB < 600 && 400 < lameB && lameB < 600) 
      {
        if (!depressedB) 
        {
          depressBtime = micros();
          depressedB   = true;
          Serial.println("Depressed blade for fencer B");
        } 
        else 
        {
          if (depressBtime + depress[1] <= micros()) 
          {
            hitOnTargB = true;
            Serial.println("Hit on target registered for fencer B");
          }
        }
      } 
      else 
      {
        // reset these values if the depress time is short.
        if (depressedB == true) 
        {
          depressBtime = 0;
          depressedB   = 0;
          Serial.println("Depress time is too short for fencer B, resetting ...");
        }
      }
    }
  }
  
}


//===================
// Main sabre method
//===================
void sabre() 
{

  long now = micros();
  if (((hitOnTargA || hitOffTargA) && (depressAtime + lockout[2] < now)) ||
      ((hitOnTargB || hitOffTargB) && (depressBtime + lockout[2] < now))) 
  {
    lockedOut = true;
  }

  // weapon A
  if (hitOnTargA == false && hitOffTargA == false) 
  { // ignore if A has already hit
    // on target
    if (315 < weaponA && weaponA < 600 && 300 < lameB && lameB < 600) 
    {
      if (!depressedA) 
      {
        depressAtime = micros();
        depressedA   = true;
      } 
      else 
      {
        if (depressAtime + depress[2] <= micros()) 
        {
          hitOnTargA = true;
        }
      }
    } 
    else 
    {
      // reset these values if the depress time is short.
      depressAtime = 0;
      depressedA   = 0;
    }
  }

  // weapon B
  if (hitOnTargB == false && hitOffTargB == false) 
  { // ignore if B has already hit
    // on target
    if (315 < weaponB && weaponB < 600 && 300 < lameA && lameA < 600) 
    {
      if (!depressedB) 
      {
        depressBtime = micros();
        depressedB   = true;
      } 
      else 
      {
        if (depressBtime + depress[2] <= micros()) 
        {
          hitOnTargB = true;
        }
      }
    } 
    else 
    {
      // reset these values if the depress time is short.
      depressBtime = 0;
      depressedB   = 0;
    }
  }
}


//==============
// Signal Hits
//==============
void signalHits() 
{
  // non time critical, this is run after a hit has been detected

  if (lockedOut) 
  {
    // fencer A = left fencer, fencer B = right fencer 

   
  
    if(hitOnTargA)
    {

      //leftLightSerial.listen();
      leftLightSerial.write('R');
      Serial.println("There was a hit on target for fencer A");
      ring();


      /*
      delay(10); // wait for byte to transmit back
      if (leftLightSerial.available() > 0) 
      {
        Serial.print("Left Display Response: ");
        Serial.println((char)leftLightSerial.read());
      }*/

    }
    else if((hitOffTargA) && (currentMode == FOIL_MODE))
    {


      //leftLightSerial.listen();
      leftLightSerial.write('W');
      Serial.println("There was a hit off target for fencer A");
      ring();
      /*
      delay(10); // wait for byte to transmit back
      if (leftLightSerial.available() > 0) 
      {
        Serial.print("Left Display Response: ");
        Serial.println((char)leftLightSerial.read());
      }*/
    }

    if(hitOnTargB)
    {

      //rightLightSerial.listen();
      rightLightSerial.write('G');
      Serial.println("There was a hit on target for fencer B");
      ring();
      /*
      delay(10);

      if (rightLightSerial.available() > 0) 
      {
        Serial.print("Right Display Response: ");
        Serial.println((char)rightLightSerial.read());
      }*/

    }
    else if((hitOffTargB) && (currentMode == FOIL_MODE))
    {

      //rightLightSerial.listen();

      rightLightSerial.write('W');
      Serial.println("There was a hit off target for fencer B");
      ring();


      /*
      delay(10);

      if (rightLightSerial.available() > 0) 
      {
        Serial.print("Right Display Response: ");
        Serial.println((char)rightLightSerial.read());
      }/*
    }
    
    
    /*
    String l_sym = "";
    String r_sym = "";
    
    if (hitOnTargA) l_sym = "R";
    else if(hitOffTargA)  l_sym = "W";
    else{ l_sym = "O"; }

    if (hitOnTargB) r_sym = "R";
    else if(hitOffTargB)  r_sym = "W";
    else{ r_sym = "O"; }

    megaSerial.write((l_sym + r_sym).c_str());

    // wait to get response from mega
    if (megaSerial.available() > 0) 
    {
      char cmd = ""; 
      while(cmd != 'RESET')
      {
        char cmd = megaSerial.read();
      }
    }

    // turn off the lights after short delay
    leftLightSerial.write('O');
    rightLightSerial.write('O');
  
    resetValues();

    */




    delay(4000);

    leftLightSerial.write('O');
    rightLightSerial.write('O');
    resetValues();


  }
}


//======================
// Reset all variables
//======================
void resetValues() 
{
  delay(BUZZERTIME);             // wait before turning off the buzzer
  digitalWrite(buzzerPin,  LOW);
  delay(LIGHTTIME - BUZZERTIME); // wait before turning off the lights

  lockedOut    = false;
  depressAtime = 0;
  depressedA   = false;
  depressBtime = 0;
  depressedB   = false;

  hitOnTargA  = false;
  hitOffTargA = false;
  hitOnTargB  = false;
  hitOffTargB = false;

  delay(100);
}


void buzz() 
{
  tone(buzzerPin, 500, 100);
}
void ring() 
{
  tone(buzzerPin, 500, 1000);
}
void beep() 
{
  tone(buzzerPin, 1000, 500);
}



void status() 
{


  Serial.println("======================================");

  Serial.print(" hitOnTargA :");
  Serial.println(hitOnTargA);

  Serial.print("hitOffTargA :");
  Serial.println(hitOffTargA);

  Serial.print(" hitOnTargB :");
  Serial.println(hitOnTargB);

  Serial.print("hitOffTargB :");
  Serial.println(hitOffTargB);

  Serial.print("    weaponA :");
  Serial.println(weaponA);

  Serial.print("      lameB :");
  Serial.println(lameB);

  Serial.print("    weaponB :");
  Serial.println(weaponB);

  Serial.print("      lameA :");
  Serial.println(lameA);


  Serial.println("======================================");

  delay(1000);
}



