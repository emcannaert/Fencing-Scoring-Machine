#include "interface/displayHelpers.h"
///////////////////////////////////////
//////// Display_handler.ino //////////
///////////////////////////////////////
/// Written by Ethan Cannaert, 2025 ///
///////////////////////////////////////

// Implements a fencing scoring display with the following features:
//   - time w/ decimal precision for t < 10s
//   - scores
//   - cards
//   - priority
//   - period tracking
//   - physical button & remote support
//   - sound feedback w/ mute option


// how does this handle double touches within the timing window
// this pauses the score board after a touch is registered, but should really be allowing for other touches within the timing window
// maybe wait 500 ms to start the delay?



///////////
// debug //
//////////
bool debug = true;
/////////////


// Consts and LED pin mappings
unsigned long buttonCode = 0;

// DIN, CLK, CS, number of devices
LedControl lc = LedControl(12, 11, 10, 4); // 4 modules
LedControl ls = LedControl(40, 42, 44, 2); // 2 modules
LedControl rs = LedControl(46, 48, 50, 2); // 2 modules

LedControl period_disp = LedControl(7, 8, 9, 1); // 2 modules




unsigned long previousMillis_clock       = 0;
unsigned long previousMillis_sound       = 0;
unsigned long previousMillis_sound_long  = 0;
unsigned long previousMillis_break_pause = 0;
unsigned long previousMillis_reset_score = 0;
unsigned long previousMillis_reset_time  = 0;
unsigned long lightLeftStartTime         = 0;
unsigned long lightRightStartTime        = 0;
unsigned long currentMillis              = 0;



// these are the patterns for each number (0-9) used to light up the dot matrices 
const byte numbers[10][8] PROGMEM = 
{
  {B00111100,B01000010,B01000010,B01000010,B01000010,B01000010,B01000010,B00111100}, // 0
  {B00010000,B00110000,B00010000,B00010000,B00010000,B00010000,B00010000,B00111000}, // 1
  {B00111100,B00000010,B00000010,B00011100,B00100000,B01000000,B01000000,B01111110}, // 2
  {B00111100,B00000010,B00000010,B00011100,B00000010,B00000010,B00000010,B00111100}, // 3
  {B00000100,B00001100,B00010100,B00100100,B01111110,B00000100,B00000100,B00000100}, // 4
  {B01111110,B01000000,B01000000,B01111100,B00000010,B00000010,B01000010,B00111100}, // 5
  {B00111100,B01000010,B01000000,B01111100,B01000010,B01000010,B01000010,B00111100}, // 6
  {B01111110,B00000010,B00000100,B00001000,B00010000,B00100000,B00100000,B00100000}, // 7
  {B00111100,B01000010,B01000010,B00111100,B01000010,B01000010,B01000010,B00111100}, // 8
  {B00111100,B01000010,B01000010,B00111110,B00000010,B00000010,B01000010,B00111100}  // 9
};



void setup() // commands to run once arduino is turned on
{

  // set random seed for priority
  randomSeed(analogRead(A7)); 

  Serial.begin(9600);
  Serial1.begin(9600);
  Serial2.begin(9600);


  // start reading IR
  init_IR_sig();


  // set all output pins
  pinMode(BUTTON_SOUND_PIN, OUTPUT);
  pinMode(LEFT_CARD_R_PIN, OUTPUT);
  pinMode(RIGHT_CARD_R_PIN, OUTPUT);
  pinMode(LEFT_CARD_Y_PIN, OUTPUT);
  pinMode(RIGHT_CARD_Y_PIN, OUTPUT);

  
  //pinMode(PERIOD_pin, OUTPUT); // pin 8
  //pinMode(PERIOD_pin+1, OUTPUT); // pin 9
  //pinMode(PERIOD_pin+2, OUTPUT); // pin 10

 
  pinMode(HITLEFT_PIN,  INPUT); // pin 39
  pinMode(HITRIGHT_PIN, INPUT); // pin 41
  pinMode(OTLEFT_PIN,   INPUT); // pin 43
  pinMode(OTRIGHT_PIN,  INPUT); // pin 45

  // Turn both on momentarily 
  Serial1.write('G');
  Serial2.write('R');

  // reset the dot matrices
  for (int iii = 0; iii < 4; iii++) 
  {
    lc.shutdown(iii, false);   // Wake up
    lc.setIntensity(iii, 8);   // Brightness (0–15)
    lc.clearDisplay(iii);      // Clear
  }
  for (int iii = 0; iii < 2; iii++) 
  {
    ls.shutdown(iii, false);   // Wake up
    ls.setIntensity(iii, 8);   // Brightness (0–15)
    ls.clearDisplay(iii);      // Clear

    rs.shutdown(iii, false);   // Wake up
    rs.setIntensity(iii, 8);   // Brightness (0–15)
    rs.clearDisplay(iii);      // Clear
  }

  // set up period matrix
  period_disp.shutdown(0, false);   // Wake up
  period_disp.setIntensity(0, 8);   // Brightness (0–15)
  period_disp.clearDisplay(0);      // Clear


  // initialize the time and write it to the time display
  STATE.timeLeft_int = (int) STATE.timeLeft;
  formattedTime timeLeft_form{STATE.timeLeft_int};
  for(int row=0; row<8; row++)
  {
    if(timeLeft_form.minutes_tens == 0) lc.clearDisplay(3); 
    else
    {
      lc.setRow(3, row,  pgm_read_byte(&numbers[timeLeft_form.minutes_tens][row]));  // time left minutes tens
    }

    lc.setRow(2, row,  pgm_read_byte(&numbers[timeLeft_form.minutes_ones][row]));  // time left minutes ones
    lc.setRow(1, row,  pgm_read_byte(&numbers[timeLeft_form.seconds_tens][row]));  // time left seconds tens
    lc.setRow(0, row,  pgm_read_byte(&numbers[timeLeft_form.seconds_ones][row]));  // time left seconds ones
  }
  // initialize the score display to 0-0
  STATE.score_left_changed = true;
  STATE.score_right_changed = true;
  doScoreUpdate();

  // turn off lights
  Serial1.write('O');
  Serial2.write('O');

}



void loop() 
{


  // get current time 
  currentMillis = millis();

  /////////////////////////////////////////////////////
  // Read in touch information from other controller //
  /////////////////////////////////////////////////////

  checkForTouches();

  ////////////////////////////////
  // light matrices for touches //
  ////////////////////////////////

  lightTouchMatrices();

  ////////////////////////////////////////
  // read in any IR signals from remote //
  ////////////////////////////////////////

  readIRRemote();

  ////////////////////////////////////////
  // check if clock needs to be updated //
  ////////////////////////////////////////

  checkForClockUpdate();

  // DEBUG_PRINT("timeLeft is ");
  // DEBUG_PRINTLN(STATE.timeLeft);

  // DEBUG_PRINT("period is ");
  // DEBUG_PRINTLN(STATE.period);

  // DEBUG_PRINT("isBreak is ");
  // DEBUG_PRINTLN(STATE.isBreak);

  // DEBUG_PRINT("paused is ");
  // DEBUG_PRINTLN(STATE.paused);

  // DEBUG_PRINT("playSoundLong is ");
  // DEBUG_PRINTLN(STATE.playSoundLong);

  // DEBUG_PRINT("soundIsPlayingLong is ");
  // DEBUG_PRINTLN(STATE.soundIsPlayingLong);

  // DEBUG_PRINT("pausedBeforeBreak is ");
  // DEBUG_PRINTLN(STATE.pausedBeforeBreak);

  // DEBUG_PRINT("STATE.updateTimeThreeDigits is");
  // DEBUG_PRINTLN(STATE.updateTimeThreeDigits);

  // DEBUG_PRINT("STATE.updateTime  is");
  // DEBUG_PRINTLN(STATE.updateTime);

  ////////////////////////////////////////////////////////////////////////////////////////////////
  // reset the score if the user pressed the reset score remote buttom twice within 1.5 seconds //
  ////////////////////////////////////////////////////////////////////////////////////////////////

  checkScoreReset();

  // DEBUG_PRINT("playSound is ");
  // DEBUG_PRINTLN(playSound);

  // DEBUG_PRINT("soundIsPlaying is ");
  // DEBUG_PRINTLN(soundIsPlaying);

  // DEBUG_PRINT("reset_scores is ");
  // DEBUG_PRINTLN(reset_scores);

  // DEBUG_PRINT("reset_time is ");
  // DEBUG_PRINTLN(reset_time);

  // DEBUG_PRINT("cards_Y_right is ");
  // DEBUG_PRINTLN(cards_Y_right);

  // DEBUG_PRINT("cards_Y_left is ");
  // DEBUG_PRINTLN(cards_Y_left);

  // DEBUG_PRINT("cards_R_right is ");
  // DEBUG_PRINTLN(cards_R_right);

  // DEBUG_PRINT("cards_R_left is ");
  // DEBUG_PRINTLN(cards_R_left);




  ///////////////////////////
  // deal with card lights //
  ///////////////////////////


  checkCards();


  // DEBUG_PRINT("right_card_LED_Y_on is ");
  // DEBUG_PRINTLN(right_card_LED_Y_on);

  // DEBUG_PRINT("right_card_LED_R_on is ");
  // DEBUG_PRINTLN(right_card_LED_R_on);
  
  // DEBUG_PRINT("left_card_LED_R_on is ");
  // DEBUG_PRINTLN(left_card_LED_R_on);

  // DEBUG_PRINT("left_card_LED_R_on is ");
  // DEBUG_PRINTLN(left_card_LED_R_on);




  ////////////////////
  // check priority //
  ////////////////////

  checkPriority();


  ////////////////////////////////////
  // Light up the period indicators //
  ////////////////////////////////////

  doPeriodLightUpdate();

  /////////////////
  // play buzzer //
  /////////////////

  playBuzzer();

  /////////////////////////////////////////////////////////////////////////
  // play long song (e.g. when a touch has been scored or a period ends) //
  /////////////////////////////////////////////////////////////////////////

  makeLongSound();

  //////////////////////////
  // Do Final Time Update //
  //////////////////////////

  doTimeUpdate();


  /////////////// DEBUG ///////////////// (temporary fix)
  
    int left_tens   = SCORE.current_score_left/10;
    int left_ones   = SCORE.current_score_left%10;
    int right_tens  = SCORE.current_score_right/10;
    int right_ones  = SCORE.current_score_right%10;
    for(uint8_t row = 0; row<8; row++)
    { 
      ls.setRow(1, row,  pgm_read_byte(&numbers[left_tens][row]));   // score tens left 
      ls.setRow(0, row, pgm_read_byte(& numbers[left_ones][row])); 

      rs.setRow(1, row,  pgm_read_byte(&numbers[right_tens][row]));
      rs.setRow(0, row,  pgm_read_byte(&numbers[right_ones][row])); 
    }
  ///////////////////// end debug ////////////////////////


  //////////////////
  // Update Score //
  //////////////////

  doScoreUpdate();

  /////////////////////////
  // Do Post-touch Delay //
  /////////////////////////

  if (STATE.doPostTouchPause) postTouchDelay();


}