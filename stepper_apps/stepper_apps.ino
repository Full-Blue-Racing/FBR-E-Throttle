
#include <ArxTypeTraits.h>

#include <Bitfield.h>
#include <TMC5160.h>
#include <TMC5160_registers.h>

#include <Arduino.h>


const uint8_t SPI_CS = 5; // CS pin in SPI mode
//const uint8_t SPI_DRV_ENN = 8;  // DRV_ENN pin in SPI mode

const int PEDAL_PIN = 34; //APPS sensor pin
const int PEDAL_2_PIN = 33; //APPS2 sensor pin
const int THROTTLE_PIN = 32; //TPPS sensor pin - note 35 is not allowed????
const float Kp = 2.0;

TMC5160_SPI motor = TMC5160_SPI(SPI_CS); //Use default SPI peripheral and SPI settings.


void setup()
{
  // USB/debug serial coms
  Serial.begin(115200);

  //pinMode(SPI_DRV_ENN, OUTPUT); 
  //digitalWrite(SPI_DRV_ENN, LOW); // Active low

  // This sets the motor & driver parameters /!\ run the configWizard for your driver and motor for fine tuning !
  TMC5160::PowerStageParameters powerStageParams; // defaults.
  TMC5160::MotorParameters motorParams;
  motorParams.globalScaler = 98; // Adapt to your driver and motor (check TMC5160 datasheet - "Selecting sense resistors")
  motorParams.irun = 31;
  motorParams.ihold = 16;
  motor.writeRegister(TMC5160_Reg::GCONF, 0x00000004);
  motor.writeRegister(TMC5160_Reg::GLOBAL_SCALER, 200);
  motor.writeRegister(TMC5160_Reg::IHOLD_IRUN, 0x00011F14);
  motor.writeRegister(TMC5160_Reg::RAMPMODE, 1);
  

  SPI.begin();
  motor.begin(powerStageParams, motorParams, TMC5160::NORMAL_MOTOR_DIRECTION);

  // ramp definition
  motor.setRampMode(TMC5160::VELOCITY_MODE);
  motor.setMaxSpeed(200);
  motor.setAcceleration(300);

  Serial.println("starting up");

  delay(1000); // Standstill for automatic tuning
}

void loop()
{
  uint32_t now = millis();
  bool dir = true;

  int raw = analogRead(PEDAL_PIN);

  float target = map(raw, 0, 2500, 0, 200); //2500 is max sensor reading after going through potential divider, 200 steps per revolution (1.8 deg per step)
  int raw_throttle = analogRead(THROTTLE_PIN);
  float error = 0;
  float scaled_throttle = 0;
  scaled_throttle = map(raw_throttle, 0, 4095, 0, 200);
  error = target - scaled_throttle;


  float velocity = Kp * error;

  int vel_int = constrain(abs(velocity), 0, 500);

  if (velocity > 0) {
      motor.writeRegister(TMC5160_Reg::RAMPMODE, 1);
      motor.writeRegister(TMC5160_Reg::VMAX, vel_int);
  } else {
      motor.writeRegister(TMC5160_Reg::RAMPMODE, 2);
      motor.writeRegister(TMC5160_Reg::VMAX, vel_int);
  }

  // motor.setTargetPosition(dir ? target : 0);
  // motor.setTargetPosition(target);

  Serial.print(" | Current position: ");
  Serial.print(motor.getCurrentPosition());
  Serial.print(" | APPS Signal: ");
  Serial.print(raw);

  int raw_apps_2 = analogRead(PEDAL_2_PIN);
  Serial.print(",");
  Serial.print(raw_apps_2);
  

  //Throttle Position Sensor
  
  Serial.print(". T: ");
  Serial.println(raw_throttle);

  Serial.print("error & velocity: ");
  Serial.println(error, velocity);


  delay(100);
  
}