/*
Adrian June 2026
FOC motor controller project 
-- just learning the code
-- taking notes from the simpleFOC docs.
-- simpleFOC miniv1.0
-- stm32 nucleo f466re
-- 2804 hollow shaft gimbal motor
*/


#include <Arduino.h>
#include <SimpleFOC.h>

MagneticSensorI2C sensor = MagneticSensorI2C(AS5600_I2C); // encoder i have
BLDCMotor motor = BLDCMotor(7); // 7 pole pairs
BLDCDriver3PWM driver = BLDCDriver3PWM(13, 12, 11, 10); // pin assignments

void serialReceiveUserCommand();


void setup() 
{
  Serial.begin(115200);
  SimpleFOCDebug::enable(&Serial);

  sensor.init();
  motor.linkSensor(&sensor);

  driver.voltage_power_supply = 12.0; // what i have my power supply set to.
  driver.init();
  driver.enable();
  motor.linkDriver(&driver);

  motor.controller = MotionControlType::angle; // set the control loop to be used.

  //velocity PI parameters
  motor.PID_velocity.P = 0.12;
  motor.PID_velocity.I = 2.0; // was 5
  motor.velocity_limit = 8;  // was 11

  motor.voltage_limit = 6; // default voltage power

  motor.LPF_velocity.Tf = 0.05; // velocity low pass filter

  motor.P_angle.P = 10; // angle P controller (was 20)

 // motor.sensor_direction = Direction::CCW; // setting ccw direction to follow unit circle direction from 0 to 2pi
  motor.init();         // intialize motor
  motor.initFOC();      // align encoder and start FOC

  if(motor.motor_status == FOCMotorStatus::motor_ready) // check if the FOC is working!
  {
    Serial.println(F("initFOC success i ready"));
  } else {
    Serial.println(F("initFOC failed"));
  }

  motor.target = 0;
  Serial.println(F("send integer 'x' --> motor turns x(pi) radians"));

}

void loop() 
{
  motor.loopFOC(); // iterative FOC function
  motor.move();    // function calculating the outerposition loop and setting target position
  serialReceiveUserCommand(); // reads what user inputs in to serial monitor
}

void serialReceiveUserCommand()
{
  static String received_char;    // remembers the command, important so that it can remember positioning

while (Serial.available())
{
  char in_char = (char)Serial.read();
  received_char += in_char;

  if (in_char == '\n')
  {
    int slash = received_char.indexOf('/'); // fraction
    
    if (slash >= 0)
    {
      float num = received_char.substring(0,slash).toFloat();
      float den = received_char.substring(slash + 1).toFloat();
      if(den != 0) motor.target = (num/den) * _PI; // no divide by zero!
      Serial.print(F("x = "));
      Serial.print(received_char);
      Serial.print(F("  target = "));
      Serial.println(motor.target);
    }
    else{
      float n = received_char.toFloat(); 
      motor.target = n * _PI;
      Serial.print(F("x = "));
      Serial.print(received_char);
      Serial.print(F("  target = "));
      Serial.println(motor.target);
    }
    received_char = "";
  }
  }
}
