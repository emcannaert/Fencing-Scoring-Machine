#include "../interface/displayHelpers.h"

#define IRREMOTE_KEEP_DEFAULT_RECEIVERS 
#include <IRremote.hpp>

#define DEBUG 1 

#if DEBUG
  #define DEBUG_PRINT(...)    Serial.print(__VA_ARGS__)
  #define DEBUG_PRINTLN(...)  Serial.println(__VA_ARGS__)
#else
  #define DEBUG_PRINT(...)
  #define DEBUG_PRINTLN(...)
#endif



State STATE;  // Save initial values
const State DEFAULT_STATE{};     // not necessary, but makes resetting simple

Cards CARDS;
const Cards DEFAULT_CARDS{};

Score SCORE;
const Score DEFAULT_SCORE{};

//bool period_lights_lit[]  = {false,false,false}; // legacy way of doing periods


void init_IR_sig()
{
  IrReceiver.begin(IR_RECEIVE_PIN, ENABLE_LED_FEEDBACK); // workaround to redefinition error with IRremote
  return;
}

void translateIR() // program the behavior of the IR codes received from remote
{          
// describing Remote IR codes 
  switch(buttonCode)
  {
    case 0xFFA25D: DEBUG_PRINTLN("POWER"); break;       
    case 0xFFE21D: DEBUG_PRINTLN("FUNC/STOP");  STATE.priority = random(0, 2);  break;    
    case 0xFF629D: DEBUG_PRINTLN("VOL+"); STATE.period++;  break;
    case 0xFF22DD: DEBUG_PRINTLN("FAST BACK");    break;
    case 0xFF02FD: DEBUG_PRINTLN("PAUSE");  STATE.period--;  break;
    case 0xFFC23D: DEBUG_PRINTLN("FAST FORWARD");   break;
    case 0xF807FF00: 
      DEBUG_PRINTLN("DOWN"); 
      if(CARDS.cards_Y_left >= 1) // if a yellow card is already present, upgrade to red and give point to right
      {
        CARDS.cards_R_left++;
        SCORE.current_score_right++;
        STATE.score_right_changed = true;
      }
      CARDS.cards_Y_left++;
      STATE.playSound = true;
      break;
    case 0xFFA857: DEBUG_PRINTLN("VOL-");    break;
    case 0xF609FF00:
      DEBUG_PRINTLN("UP"); 
      if(CARDS.cards_Y_right >= 1) // if a yellow card is already present, upgrade to red and give point to right
      {
        CARDS.cards_R_right++;
        SCORE.current_score_left++;
        STATE.score_left_changed = true;
      }
      CARDS.cards_Y_right++;  
      STATE.playSound = true; 
      break;
    case 0xE619FF00: DEBUG_PRINTLN("EQ"); STATE.reset_time +=1; previousMillis_reset_time = millis();  break;
    case 0xF20DFF00: 
      DEBUG_PRINTLN("ST/REPT"); 
      SCORE.current_score_left++;
      STATE.score_left_changed = true;
      CARDS.cards_R_right++;   
      STATE.playSound=true;
      break;
    case 0xE916FF00:
      DEBUG_PRINTLN("0");
      SCORE.current_score_right++;
      STATE.score_right_changed = true;
      CARDS.cards_R_left++;
      STATE.playSound=true;
      break;
    case 0xFF30CF: DEBUG_PRINTLN("1");    break;
    case 0xE718FF00: DEBUG_PRINTLN("2"); STATE.reset_scores +=1; previousMillis_reset_score = millis(); break;
    case 0xFF7A85: DEBUG_PRINTLN("3");    break;
    case 0xF708FF00: DEBUG_PRINTLN("4"); SCORE.current_score_left++; STATE.score_left_changed = true;  STATE.playSound=true;   break;
    case 0xE31CFF00: DEBUG_PRINTLN("5"); STATE.paused = !STATE.paused;  STATE.playSound=true;   break;
    case 0xA55AFF00: DEBUG_PRINTLN("6"); SCORE.current_score_right++; STATE.score_right_changed = true; STATE.playSound=true;  break;
    case 0xBD42FF00: DEBUG_PRINTLN("7"); if(SCORE.current_score_left >0)SCORE.current_score_left--;  STATE.playSound=true; STATE.score_left_changed = true;  break;
    case 0xFF4AB5: DEBUG_PRINTLN("8");    break;
    case 0xB54AFF00: DEBUG_PRINTLN("9"); if(SCORE.current_score_right>0)SCORE.current_score_right--; STATE.score_right_changed = true; STATE.playSound=true;   break;
    case 0xFFFFFFFF: DEBUG_PRINTLN(" REPEAT");break;  

    default: 
      DEBUG_PRINT(" other button: 0x");
      DEBUG_PRINTLN(buttonCode,HEX);

    }// End Case
  if(SCORE.current_score_left > 99) SCORE.current_score_left = 0;
  else if(SCORE.current_score_left < 0) SCORE.current_score_left = 0;

  if(SCORE.current_score_right > 99) SCORE.current_score_right = 0;
  else if(SCORE.current_score_right < 0) SCORE.current_score_right = 0;
} //END translateIR


void checkScoreReset()
{


  /// SCORE RESET
  if((STATE.reset_scores == 1) && ( (currentMillis - previousMillis_reset_score) > 1500)) // if button was pressed, but it has been more than 1.5 seconds, reset this value
  {
    STATE.reset_scores = 0;
  }
  else if(STATE.reset_scores >= 2)
  {
    SCORE.current_score_left = 0;
    SCORE.current_score_right = 0;
    STATE.reset_scores = 0;
    STATE.playSound = true;
  }



  // TIME RESET
  if((STATE.reset_time > 0) && (STATE.isBreak))
  {
    // if it is a break and the reset time button is pressed, skip break and prepare next period
    STATE.timeLeft = 0;
    STATE.updateTime = true;
  }
  else if((STATE.reset_time == 1) && (  (currentMillis - previousMillis_reset_time) > 1500)) // if button was pressed, but it has been more than 1.5 seconds, reset this value
  {
    STATE.reset_time = 0;
  }
  else if(STATE.reset_time >= 2)
  {
    STATE.timeLeft = (float)MATCH_LENGTH;
    STATE.paused = true;
    STATE.playSound = true;
    STATE.reset_time = 0;
    // force a reset 
    STATE.updateTime = true;
  }
  return;
}

void doScoreUpdate()
{
  if ( (STATE.score_left_changed) || (STATE.score_right_changed) )
  {

    // update the score
    int left_tens = SCORE.current_score_left/10;
    int left_ones = SCORE.current_score_left%10;
    int right_tens = SCORE.current_score_right/10;
    int right_ones = SCORE.current_score_right%10;

    for(uint8_t row = 0; row<8; row++)
    { 
      // if changed, update the left score
      if(STATE.score_left_changed)
      {
        if ( (left_tens == 0) && (left_tens != (SCORE.previous_score_left/10) ) ) ls.clearDisplay(1);
        else if ( left_tens != (SCORE.previous_score_left/10) ) ls.setRow(1, row,  pgm_read_byte(&numbers[left_tens][row]));   // score tens left 
        if (left_ones != (SCORE.previous_score_left%10) ) ls.setRow(0, row, pgm_read_byte(& numbers[left_ones][row]));         // score ones left
      }
     if(STATE.score_right_changed)
      {
        if ( (right_tens == 0) && (right_tens != (SCORE.previous_score_right/10) ) ) rs.clearDisplay(1);
        else if ( right_tens != (SCORE.previous_score_right/10) ) rs.setRow(1, row,  pgm_read_byte(&numbers[right_tens][row]));   // score tens right 
        if (right_ones != (SCORE.previous_score_right%10) ) rs.setRow(0, row,  pgm_read_byte(&numbers[right_ones][row]));         // score ones right
      }
    }   
    SCORE.previous_score_left  = SCORE.current_score_left;
    SCORE.previous_score_right = SCORE.current_score_right;

    STATE.score_left_changed = false;
    STATE.score_right_changed = false;
  }

  return;
}

void postTouchDelay()
{
  STATE.doPostTouchPause = false;
  delay(POSTTOUCHPAUSETIME);
  return;
}

void doTimeUpdate()
{
  ///////////////////////////////
  // do final updating of time //
  ///////////////////////////////

  if(STATE.updateTime)
  {
    STATE.timeLeft_int = (int) STATE.timeLeft;
    formattedTime timeLeft_form{STATE.timeLeft_int};

    for(int row=0; row<8; row++)
    {
      if (timeLeft_form.minutes_tens != STATE.previousTimeForm.minutes_tens)
      {
        if( timeLeft_form.minutes_tens == 0)  lc.clearDisplay(3); 
        else {lc.setRow(3, row,  pgm_read_byte(&numbers[timeLeft_form.minutes_tens][row]));   } // time left minutes tens 
      }
      if(timeLeft_form.minutes_ones != STATE.previousTimeForm.minutes_ones) lc.setRow(2, row,  pgm_read_byte(&numbers[timeLeft_form.minutes_ones][row]));  // time left minutes ones
      if(timeLeft_form.seconds_tens != STATE.previousTimeForm.seconds_tens) lc.setRow(1, row,  pgm_read_byte(&numbers[timeLeft_form.seconds_tens][row]));  // time left seconds tens
      if(timeLeft_form.seconds_ones != STATE.previousTimeForm.seconds_ones) lc.setRow(0, row,  pgm_read_byte(&numbers[timeLeft_form.seconds_ones][row]));  // time left seconds ones
    }
    STATE.updateTime = false;
    STATE.previousTime = STATE.timeLeft; 
    STATE.previousTimeForm = timeLeft_form;
  }
  else if (STATE.updateTimeThreeDigits)
  {

    // get formatted 3-digit time to draw
    unsigned int intPart = (int)STATE.timeLeft;        
    unsigned int fracPart = (int)((STATE.timeLeft - intPart) * 100);

    uint8_t d1 = intPart / 10;    
    uint8_t d2 = intPart % 10;    
    uint8_t d3 = fracPart / 10;   
    uint8_t d4 = 0;  //fracPart % 10;   // force this to be 0 so it is not drawn

    unsigned int intPart_prev = (int)STATE.previousTime ;        
    unsigned int fracPart_prev = (int)((STATE.previousTime  - intPart_prev) * 100);

    uint8_t d1_prev = intPart_prev / 10;    
    uint8_t d2_prev = intPart_prev % 10;    
    uint8_t d3_prev = fracPart_prev / 10;   
    uint8_t d4_prev = 0;       // fracPart_prev % 10;   // force this to be 0 so it is not drawn

    
    // DEBUG_PRINT("d1 is ");
    // DEBUG_PRINTLN(d1);
    // DEBUG_PRINT("d2 is ");
    // DEBUG_PRINTLN(d2);
    // DEBUG_PRINT("d3 is ");
    // DEBUG_PRINTLN(d3);
    // DEBUG_PRINT("d4 is ");
    // DEBUG_PRINTLN(d4);

    // DEBUG_PRINT("d1_prev is ");
    // DEBUG_PRINTLN(d1_prev);
    // DEBUG_PRINT("d2_prev is ");
    // DEBUG_PRINTLN(d2_prev);
    // DEBUG_PRINT("d3_prev is ");
    // DEBUG_PRINTLN(d3_prev);
    // DEBUG_PRINT("d4_prev is ");
    // DEBUG_PRINTLN(d4_prev);

    for(int row=0; row<8; row++)
    { 
      if(d1 !=  d1_prev  )
      {
        if(d1 == 0) lc.clearDisplay(3); 
        else { lc.setRow(3, row,  pgm_read_byte(&numbers[d1][row]));  }    // time left minutes tens
      }

      if(d2 != d2_prev) lc.setRow(2, row,  pgm_read_byte(&numbers[d2][row]));  // time left minutes ones
      if(d3 != d3_prev) lc.setRow(1, row,  pgm_read_byte(&numbers[d3][row]));  // time left seconds tens
      
      if(d4 != d4_prev) 
      {
        if(d4 == 0) lc.clearDisplay(0);
        else { lc.setRow(0, row,  pgm_read_byte(&numbers[d4][row])); }  // time left seconds ones
      }
    } 
    STATE.updateTimeThreeDigits = false;
    STATE.previousTime = STATE.timeLeft;
  }
}
void makeLongSound()
{
  /////////////////////////////////////////////////////////////////////////
  // play long song (e.g. when a touch has been scored or a period ends) //
  /////////////////////////////////////////////////////////////////////////

  if(STATE.playSoundLong)
  {

    //currentMillis = millis();

    // if the pin is on low; set it to high, set the "previous time"
    if(!STATE.soundIsPlayingLong)
    {
      digitalWrite(6, HIGH);
      previousMillis_sound_long = currentMillis;
      STATE.soundIsPlayingLong = true;
    }

    if((currentMillis - previousMillis_sound_long) > SOUND_MILLIS_LONG   ) 
    {
      digitalWrite(6, LOW);  // set pin back to low
      STATE.soundIsPlayingLong = false; // sound turned off
      STATE.playSoundLong = false; // sound has been played, wait for next button press
    }
  } 
}

void playBuzzer()
{
  //////////////////////////////////////////////////////////
  // play short sound (e.g. for button presses of remote) //
  //////////////////////////////////////////////////////////

  if(STATE.playSound)
  {
    // if the pin is on low; set it to high, set the "previous time"
    if(!STATE.soundIsPlaying)
    {
      digitalWrite(6, HIGH);
      previousMillis_sound = currentMillis;
      STATE.soundIsPlaying = true;
    }

    if((currentMillis - previousMillis_sound) > SOUND_MILLIS   ) 
    {
      digitalWrite(6, LOW);  // set pin back to low
      STATE.soundIsPlaying = false; // sound turned off
      STATE.playSound = false; // sound has been played, wait for next button press
    }
    
  } 
}

void doPeriodLightUpdate()
{
  if(STATE.updatePeriodLight)
  { 


    /* // legacy way of doing this
    for(int iii = 0; iii<3; iii++)
    {
      if( !period_lights_lit[iii] && (STATE.period == (iii+1))  )
      {

        period_disp
        digitalWrite(PERIOD_pin + iii , HIGH); // legacy way of doing this

        period_lights_lit[iii] = true;
      }
    } */

    for(uint8_t row = 0; row<8; row++)
    { 
      period_disp.setRow(1, row,  pgm_read_byte(&numbers[STATE.period][row]));
    }
    STATE.updatePeriodLight = false; 
  }
}

void checkPriority()
{
  if (STATE.priority > -1)
  {
    if(STATE.priority == 0) digitalWrite(RIGHT_PRIORITY_PIN, HIGH);
    else if(STATE.priority == 1) digitalWrite(LEFT_PRIORITY_PIN, HIGH);
    STATE.priority = -1; // reset priority
  }
}
void checkCards()
{
  if((!STATE.right_card_LED_Y_on) && (CARDS.cards_Y_right > 0))
  {
    if( CARDS.cards_Y_right > 0 ) 
    {
      digitalWrite(RIGHT_CARD_Y_PIN, HIGH);
      STATE.right_card_LED_Y_on = true;
    }
  }
  else if(!STATE.right_card_LED_R_on && (CARDS.cards_Y_right > 1)  ) 
  {
    digitalWrite(RIGHT_CARD_R_PIN, HIGH);
    STATE.right_card_LED_R_on = true;
  }
  if((!STATE.right_card_LED_R_on) && (CARDS.cards_R_right > 0))
  {
    digitalWrite(RIGHT_CARD_R_PIN, HIGH);
    STATE.right_card_LED_R_on = true;
  }
  if((!STATE.left_card_LED_Y_on) && (CARDS.cards_Y_left > 0))
  {
    if( CARDS.cards_Y_left == 1 ) 
    {
      digitalWrite(LEFT_CARD_Y_PIN, HIGH);
      STATE.left_card_LED_Y_on = true;
    }
  }
  else if((!STATE.left_card_LED_Y_on) &&  (CARDS.cards_Y_left > 1) )
  {
    digitalWrite(LEFT_CARD_R_PIN, HIGH);
    STATE.left_card_LED_R_on = true;
  }
  if((!STATE.left_card_LED_R_on) && (CARDS.cards_R_left > 0))
  {
    digitalWrite(LEFT_CARD_R_PIN, HIGH);
    STATE.left_card_LED_R_on = true;
  }
}


void checkForClockUpdate() // determine when clock needs to be updated
{
  if ( (!STATE.paused) ) 
  {
    if(STATE.pausedBeforeBreak)
    {
      // DEBUG_PRINT("currentMillis -  previousMillis_break_pause is ");
      // DEBUG_PRINTLN(currentMillis -  previousMillis_break_pause);
      if ( currentMillis -  previousMillis_break_pause > BREAK_PAUSE) 
      {
        STATE.timeLeft = (float)REST_TIME;
        STATE.pausedBeforeBreak = false;   // pause between end of match and start of break
        previousMillis_clock = currentMillis;
      }
    }
    else if ( (STATE.timeLeft >= 11.0) && ( currentMillis - previousMillis_clock >= ONE_SECOND_MILLIS ))
    {
      previousMillis_clock = currentMillis;
      STATE.updateTime = true;
      STATE.timeLeft -= 1;
    }
    else if(  (STATE.timeLeft < 11.0) && (STATE.timeLeft >0) ) // will go as fast as this can calculate
    {
      STATE.updateTimeThreeDigits = true;
      STATE.timeLeft -=  (currentMillis - previousMillis_clock)/1000.; 
      previousMillis_clock = currentMillis;
    }
    else if((STATE.timeLeft <= 0) ) // start a break
    {
      
      STATE.timeLeft = 0;
      STATE.updateTimeThreeDigits = true;

      STATE.playSoundLong = true;

      if (!STATE.isBreak) // if t == 0 and a break hasn't started, start a break 
      {
        if(STATE.period < 3) 
        {
          previousMillis_clock = currentMillis; 
          STATE.isBreak = true;
          STATE.paused = false; 

          STATE.pausedBeforeBreak = true;
          STATE.updateTimeThreeDigits = true;
          previousMillis_break_pause = currentMillis;
        }
        else { STATE.paused= true;}  // don't start a new break if it is the last period
      }
      else if (STATE.isBreak) // if t == 0 and a break is ongoing, move to the next period
      {
        if(STATE.period < 3)
        {
          STATE.timeLeft = (float)MATCH_LENGTH;
          previousMillis_clock = currentMillis;
          STATE.isBreak = false;
          STATE.paused = true;
          STATE.updatePeriodLight = true;
          STATE.period++;

          if( STATE.timeLeft > 10) STATE.updateTime = true;
          else {STATE.updateTimeThreeDigits = true;  }
          
        }
        else {STATE.paused = true; }
      }
      else { STATE.paused = true;}
    }
    if ((STATE.timeLeft < 0)) STATE.timeLeft = 0.; // error avoidance
  }
}

void readIRRemote()
{
  if (IrReceiver.decode())
  {
    buttonCode = IrReceiver.decodedIRData.decodedRawData;

    DEBUG_PRINT("Raw: 0x");
    DEBUG_PRINTLN(IrReceiver.decodedIRData.decodedRawData, HEX);
    translateIR(); 

    if((STATE.period > 3) || (STATE.period < 1)) STATE.period = 1;
    IrReceiver.resume();
  }

}
void checkForTouches()
{
  STATE.touchLeft  = digitalRead(HITLEFT_PIN);
  STATE.touchRight = digitalRead(HITRIGHT_PIN);
  STATE.OTLeft     = digitalRead(OTLEFT_PIN);
  STATE.OTRight    = digitalRead(OTRIGHT_PIN);

  // DEBUG
  if ((STATE.touchLeft && STATE.OTLeft ) || (STATE.touchRight && STATE.OTRight))    // should never be touch & white light from one side at the same time
    DEBUG_PRINT("ERROR: off-target and touch from the same side.");

  if( STATE.touchLeft + STATE.touchRight + STATE.OTLeft + STATE.OTRight  > 0 )
  {
    // pause the time 
    STATE.playSoundLong = true;
    if(STATE.touchLeft) 
    {
      STATE.score_left_changed =true;
      if(!STATE.paused) SCORE.current_score_left++; 
      STATE.lightLeftMatrix = true;

      // light up the left touch matrix
    }
    if(STATE.touchRight) 
    {
      STATE.score_right_changed= true;
      if(!STATE.paused) SCORE.current_score_right++; 
      STATE.lightRightMatrix = true;

      // light up the right touch matrix
    }
    if(STATE.OTLeft) 
    {
      STATE.lightLeftMatrix_OT = true;
      // light up the right off-target matrix
    }
    if(STATE.OTRight) 
    {
      STATE.lightRightMatrix_OT = true;
      // light up the right off-target matrix
    }
    if(!STATE.paused) STATE.paused = true;
    STATE.doPostTouchPause = true; // pause for a couple seconds to be in sync with other controller
    STATE.touch_time_millis = currentMillis;
    STATE.touchLeft   = false;
    STATE.touchRight  = false;
    STATE.OTLeft      = false;
    STATE.OTRight     = false;
  }
}

 
void lightLeftTouchMatrix(char cmd)  // cmd should be 'R' or 'W'
{
  Serial1.write(cmd);  // example: this one lights red
  lightLeftStartTime = millis();
  STATE.lightLeftActive = true; 
  return;
}
void lightRightTouchMatrix(char cmd)  // cmd should be 'G' or 'W'
{
  Serial2.write(cmd);  // example: this one lights red
  lightRightStartTime = millis();
  STATE.lightRightActive = true; 
  return;
}
void lightTouchMatrices()
{
  // if the left light should be lit and currently isn't, send the appropriate signal to left matrix
  if (!STATE.lightLeftActive)
  {
    if(STATE.lightLeftMatrix) 
    {
      lightLeftTouchMatrix('R');
      STATE.lightLeftMatrix = false;
    }
    else if(STATE.lightLeftMatrix_OT) 
    {
      lightLeftTouchMatrix('W');
      STATE.lightLeftMatrix_OT = false;
    }
  }
  else if(STATE.lightLeftActive) // if it IS activated, deactivate it after a set time
  {
    unsigned long now = millis();
    if (now - lightLeftStartTime >= LIGHT_LENGTH) 
    {
      lightLeftTouchMatrix('O');
      STATE.lightLeftActive = false;
    }
  }
  // if the right light should be lit and currently isn't, send signal to left matrix
  if(!STATE.lightRightActive)
  {
    if (STATE.lightRightMatrix) 
    {
      lightRightTouchMatrix('G');
      STATE.lightRightMatrix = false;
    }
    else if (STATE.lightRightMatrix_OT) 
    {
      lightRightTouchMatrix('W');
      STATE.lightRightMatrix_OT = false;
    }
  }
  else if(STATE.lightRightActive)
  {
    unsigned long now = millis();
    if (now - lightRightStartTime >= LIGHT_LENGTH) 
    {
      lightRightTouchMatrix('O');
      STATE.lightRightActive = false;
    }
  }
  return;
}