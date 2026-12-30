#ifndef DISPLAYHELPERS_H
#define DISPLAYHELPERS_H

#include <Arduino.h> 
#include <binary.h>
#include <LedControl.h>

constexpr uint16_t ONE_SECOND_MILLIS     = 1000; 
constexpr uint16_t SOUND_MILLIS          = 200; // 200 ms for beep sound to go off 
constexpr uint16_t SOUND_MILLIS_LONG     = 2000; // 200 ms for beep sound to go off 
constexpr uint16_t MATCH_LENGTH          = 20; 
constexpr uint8_t  POSTTOUCHPAUSETIME    = 3000; 
constexpr uint16_t POSTTOUCHLIGHTWINDOW  = 500; // time after first touch being registered during which a second light can be triggered

/////////////
// pin map //
/////////////

constexpr uint8_t RIGHT_PRIORITY_PIN   = 34;
constexpr uint8_t LEFT_PRIORITY_PIN    = 35;

constexpr uint8_t LEFT_CARD_R_PIN  = 2;
constexpr uint8_t RIGHT_CARD_R_PIN = 3;
constexpr uint8_t LEFT_CARD_Y_PIN  = 4;
constexpr uint8_t RIGHT_CARD_Y_PIN = 5;
constexpr uint8_t BUTTON_SOUND_PIN = 6;
//constexpr uint8_t PERIOD_pin = 7;
constexpr uint8_t IR_RECEIVE_PIN = 52;

constexpr uint8_t REST_TIME = 5;
constexpr uint16_t BREAK_PAUSE   = 4000;
constexpr uint16_t LIGHT_LENGTH  = 4000; 

constexpr uint8_t HITLEFT_PIN  = 39;
constexpr uint8_t HITRIGHT_PIN = 41;
constexpr uint8_t OTLEFT_PIN   = 43;
constexpr uint8_t OTRIGHT_PIN  = 45;

// Formatted time storage
struct formattedTime 
{
  int minutes_tens;
  int minutes_ones;
  int seconds_tens;
  int seconds_ones;

   formattedTime(int t) : minutes_tens( (t/600) ), minutes_ones( (t/60)%10 ), seconds_tens( (t%60)/10  ), seconds_ones( (t%60)%10 )  {}
};

// Container to hold all variables of "state"
struct State
{
  bool paused = true;
  bool playSound              = false;      //  should the sound be playing
  bool playSoundLong          = false;      //  should the sound be playing
  bool soundIsPlaying         = false;      // is the sound currently playing?
  bool soundIsPlayingLong     = false;      // is the sound currently playing?
  uint8_t period              = 1;          // which period?
  bool isBreak                = false;      
  bool updateTime             = false;      // true when there has been a change in the time     
  bool updateTimeThreeDigits  = false;      // true when there has been a change in the time & t < 10s (when more digits are used)
  bool pausedBeforeBreak      = false;      
  uint8_t reset_time          = 0;          // for restting the time with a double click on remote
  uint8_t reset_scores        = 0;          // for restting the score with a double click on remote
  bool left_card_LED_R_on     = false;      // flags for keeping track of card LED statuses
  bool left_card_LED_Y_on     = false; 
  bool right_card_LED_R_on    = false; 
  bool right_card_LED_Y_on    = false;
  float previousTime          = 0;          // keep track of previous time to cut back on how often displays are updated (which is slow)
  int8_t priority             = -1;        
  bool updatePeriodLight      = true;      
  bool score_left_changed     = false;      // keep track of previous scores to cut back on how often displays are updated (which is slow)
  bool score_right_changed    = false;    
  uint16_t timeLeft_int;
  formattedTime previousTimeForm{0};
  float timeLeft = (float) MATCH_LENGTH;
  bool touchLeft              = false; // touch for left fencer was registered by touch handler 
  bool touchRight             = false; // touch for right fencer was registered by touch handler
  bool OTLeft                 = false; // off-target for left fencer was registered by touch handler
  bool OTRight                = false; // off-target for right fencer was registered by touch handler
  bool doPostTouchPause       = false;
  float touch_time_millis     = 0;    // time at which touch occurred

  bool lightLeftMatrix      = false;
  bool lightRightMatrix     = false;
  bool lightLeftMatrix_OT   = false;
  bool lightRightMatrix_OT  = false;
  bool lightLeftActive        = false;
  bool lightRightActive       = false;
};

// container for the number of cards
struct Cards
{
  uint8_t cards_Y_left  = 0;   //  numbers of yellow cards for left fencer, 0 == none, 1 == yellow, 2+ == red
  uint8_t cards_R_left  = 0;   //  numbers of yellow cards for left fencer, 0 == none, 1 == yellow, 2+ == red
  uint8_t cards_Y_right = 0;   //  numbers of yellow cards for right fencer, 0 == none, 1 == yellow, 2+ == red
  uint8_t cards_R_right = 0;   //   numbers of yellow cards for right fencer, 0 == none, 1 == yellow, 2+ == red
};

// container for the current scores
struct Score
{     
  uint8_t current_score_left     = 0;    
  uint8_t current_score_right    = 0;  
  uint16_t previous_score_left   = 0;  
  uint16_t previous_score_right  = 0; 
};



extern State STATE; 
extern Score SCORE;
extern Cards CARDS;

extern unsigned long buttonCode;
extern unsigned long previousMillis_clock       ;
extern unsigned long previousMillis_sound       ;
extern unsigned long previousMillis_sound_long  ;
extern unsigned long previousMillis_break_pause ;
extern unsigned long previousMillis_reset_score ;
extern unsigned long previousMillis_reset_time  ;
extern unsigned long lightLeftStartTime         ;
extern unsigned long lightRightStartTime        ;
extern unsigned long currentMillis              ;


extern LedControl ls;
extern LedControl rs;
extern LedControl lc;
extern LedControl period_disp;
extern const byte numbers[10][8];

void init_IR_sig();
void translateIR();
void checkScoreReset();
void doScoreUpdate();
void postTouchDelay();
void doTimeUpdate();
void makeLongSound();
void playBuzzer();
void doPeriodLightUpdate();
void checkPriority();
void checkCards();
void checkForClockUpdate();
void readIRRemote();
void checkForTouches();
void lightLeftTouchMatrix(char cmd);
void lightRightTouchMatrix(char cmd);
void lightTouchMatrices();

#endif