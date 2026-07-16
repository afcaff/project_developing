#include <Arduino.h>
#include <SPI.h>
#include <DIYables_TFT_Round.h>
#include <math.h>

/*
Adrian Franco XD
June 27
JC birthday in 2 days! 
*/

// Colors 
#define BLACK DIYables_TFT::colorRGB(0,0,0)
#define WHITE DIYables_TFT::colorRGB(255,255,255)
#define GRAY  DIYables_TFT::colorRGB(35,35,35)
#define BLUE  DIYables_TFT::colorRGB(0,120,255)
#define PINK  DIYables_TFT::colorRGB(255,60,180)

// LCD control pins
#define PIN_RST PA9   // D8
#define PIN_DC  PC7   // D9
#define PIN_CS  PB6   // D10
#define PIN_SCK  PA5  // D13
#define PIN_MOSI PA7  // D11
#define PIN_MISO PA6  // D12, not used by LCD

DIYables_TFT_GC9A01_Round TFT_display(PIN_RST, PIN_DC, PIN_CS);

//const
const int center_x = 120;
const int center_y = 120;

const int ring_rad = 104;
const int ring_thick = 5;

//timer vars
unsigned long timerStart = 0; // stores the time where the timer started
int lastSecondshown = -1;     // last second that was drawn to screen
int lastPinkangle = -90;      // how much of the pink ring has already been drawn


void drawArc(int cx, int cy, int radius, int thickness, int start_deg, int end_deg, uint16_t color);

void drawRing_track();
void drawPinkRing(int seconds);
void drawCenterSeconds(int seconds);
void resetTimerRing();


void setup()
{
	Serial.begin(115200);
	delay(500);

	SPI.setMOSI(PIN_MOSI); //setting spi pins for nucleo
	SPI.setMISO(PIN_MISO);
	SPI.setSCLK(PIN_SCK);

	TFT_display.begin(); //starting LCD
	TFT_display.setRotation(0);
	TFT_display.fillScreen(BLACK);

	drawRing_track(); // start drawing ring track


  timerStart = millis(); // starts the timer, this comes from the internal clock of the MC

	drawCenterSeconds(0); // starts from 0 at the center
}


void loop()
{

  unsigned long elapsed = millis() - timerStart; // how much time has elapsed!
  
  int seconds = elapsed / 1000;     //convert ms to s
	
	if (seconds > 60) // sets the timer back to 0 once it reaches 60. reset.
	{
		resetTimerRing();
		seconds = 0;
	}

	if(seconds != lastSecondshown) // update display when seconds change not at every ms
	{
		lastSecondshown = seconds;

		drawPinkRing(seconds);
		drawCenterSeconds(seconds);
	}
}

void drawArc(int cx, int cy, int radius, int thickness, int start_deg, int end_deg, uint16_t color)
{
	int dotRadius = thickness / 2;
	
	for (int angle = start_deg; angle <= end_deg; angle +=2)
	{
		float angleRad = angle * PI / 180.0;

		int x = cx + radius * cos(angleRad);
		int y = cy + radius * sin(angleRad);

		TFT_display.fillCircle(x,y,dotRadius,color);
	}
}

void drawRing_track() // drawing the gray ring
{
	drawArc(center_x, center_x, ring_rad, ring_thick, -90, 270, GRAY);
}

void drawPinkRing(int seconds) // draw pink ring based on seconds
{
	if(seconds < 0) seconds = 0;
	if(seconds > 60) seconds = 60;

	int newAngle = -90 + (seconds * 360) / 60; // converts seconds to degrees -90 -> 270
	
	if (newAngle > lastPinkangle)
	{
		drawArc(center_x, center_y, ring_rad, ring_thick, lastPinkangle, newAngle, PINK);

	}

	float end_rad = newAngle * PI / 180.0;
	int end_x = center_x + ring_rad * cos(end_rad);
	int end_y = center_y + ring_rad * sin(end_rad);
	TFT_display.fillCircle(end_x,end_y,ring_thick / 2, PINK);

	lastPinkangle = newAngle;
}
void drawCenterSeconds(int seconds) // countdown in the center
{ 
  TFT_display.fillRect(70, 85, 100, 70, BLACK);

  TFT_display.setTextColor(PINK);
  TFT_display.setTextSize(4);

  if (seconds < 10) {
    TFT_display.setCursor(104, 98);
  } else {
    TFT_display.setCursor(94, 98);
  }

  TFT_display.print(seconds);

  TFT_display.setTextColor(WHITE);
  TFT_display.setTextSize(1);
  TFT_display.setCursor(96, 138);
  TFT_display.print("SECONDS");
}

void resetTimerRing() // reset the timer ring
{
  drawArc(center_x, center_y, ring_rad, ring_thick+ 4,
          -90, 270, BLACK);

  drawRing_track();

  // Reset variables
  lastPinkangle = -90;
  lastSecondshown = -1;

  // Restart timer
  timerStart = millis();
}
