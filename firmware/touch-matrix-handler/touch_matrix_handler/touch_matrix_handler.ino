//#include <Adafruit_NeoPixel.h>
#include <Colorduino.h>

#define PIN 6        // data pin connected to LED matrix
#define NUMPIXELS 64 // total number of LEDs in the matrix

//Adafruit_NeoPixel pixels(NUMPIXELS, PIN, NEO_GRB + NEO_KHZ800);

void setup() 
{
  Colorduino.Init(); // Initializes the DM163 driver
  Serial.begin(9600); 
}

void loop() 
{
  if (Serial.available() > 0) 
  {
    char cmd = Serial.read();

    // Choose colors based on the command
    if      (cmd == 'R') 
    {
      fillMatrix(255, 0, 0);      // Red
      Serial.print("R");
    }
    else if (cmd == 'G')
    {
      fillMatrix(0, 255, 0);      // Green
      Serial.print("G");
    } 
    else if (cmd == 'W')
    {
      fillMatrix(255, 255, 255);  // White
      Serial.print("W");
    }
    else if (cmd == 'O')
    {
      fillMatrix(0, 0, 0);        // Off
      Serial.print("O");
    } 
  }

}

// Helper function t o update the Colorduino's 8x8 grid
void fillMatrix(unsigned char r, unsigned char g, unsigned char b) 
{
  for (unsigned char x = 0; x < 8; x++) 
  {
    for (unsigned char y = 0; y < 8; y++) 
    {
      Colorduino.SetPixel(x, y, r, g, b);
    }
  }
  Colorduino.FlipPage(); // push to the LEDs
}
