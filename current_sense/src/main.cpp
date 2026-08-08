/*
**** Adrian Franco July 2026
**** Current sensing simpleFOC shield v.2.0.4
**** after this moving into torque control
*/

#include <Arduino.h>
#include <SimpleFOC.h>


MagneticSensorI2C sensor = MagneticSensorI2C(AS5600_I2C); 
BLDCMotor motor = BLDCMotor(7);                           
BLDCDriver3PWM driver = BLDCDriver3PWM(5, 9, 6, 8);       

// InlineCurrentSensor constructor
//  - shunt_resistor  - shunt resistor value
//  - gain  - current-sense op-amp gain
//  - phA   - A phase adc pin
//  - phB   - B phase adc pin
//  - phC   - C phase adc pin (optional)
// Shield V2.0.4 inline sensing: 10 mΩ shunt, 50 V/V gain, phases A & B on A0/A2
InlineCurrentSense currentSense = InlineCurrentSense(0.01f, 50.0f, A0, A2);

Commander command = Commander(Serial);
void doMotor(char*c) { command.motor(&motor, c);}
void setup()
{
  Serial.begin(115200);
  delay(1500);

  sensor.init();
  motor.linkSensor(&sensor);

  driver.voltage_power_supply = 12;
  driver.voltage_limit = 3;
  driver.pwm_frequency = 40000;
  driver.init();
  motor.linkDriver(&driver);

  currentSense.linkDriver(&driver);
  if (currentSense.init()) Serial.println(F("current sense: yes"));
  else { Serial.println(F("current sense fail")); while(1) delay(100); }

  motor.voltage_limit = 3;
  motor.velocity_limit = 15;
  motor.controller = MotionControlType::angle;

  motor.PID_velocity.P = 0.1;
  motor.PID_velocity.I = 2.0;
  motor.LPF_velocity.Tf = 0.05;
  motor.P_angle.P       = 8;

  motor.linkCurrentSense(&currentSense);

  motor.init();
  if(!motor.initFOC()){
    driver.disable();
    Serial.println(F("init fail"));
    while (1) delay(100);
  }

  command.add('M', doMotor, "motor");
  motor.target = 0;
  Serial.println(F("ready -- :M(x) = move.   print: angle Ia Ib Id Iq"));


}

void loop()
{
  motor.loopFOC();
  motor.move();
  command.run();

  static uint32_t t = 0;
  if (millis() - t > 100) {               // 10 Hz
    t = millis();

    float ia = 0, ib = 0;
    const int N = 20;                     // average out PWM ripple / ADC noise
    for (int i = 0; i < N; i++) {
      PhaseCurrent_s c = currentSense.getPhaseCurrents();
      ia += c.a; ib += c.b;
    }
    ia /= N; ib /= N;

    // DQ magnitude — the number that maps to torque (τ ≈ Kt · Iq)
    DQCurrent_s dq = currentSense.getFOCCurrents(motor.electrical_angle);

    Serial.print(motor.shaft_angle, 3); Serial.print('\t');
    Serial.print(ia, 4);                Serial.print('\t');
    Serial.print(ib, 4);                Serial.print('\t');
    Serial.print(dq.d, 4);              Serial.print('\t');
    Serial.println(dq.q, 4);
  }

}