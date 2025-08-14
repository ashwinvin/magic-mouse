// #include "I2CDev.h"
#include "MPU6050_6Axis_MotionApps20.h"

MPU6050 mpu;

int const INTERRUPT_PIN = 2; // Can be 2 or 3 in Arduino Uno
bool DMPReady = false;       // Set if DMP init was successful

uint8_t MPUIntStatus; // Interrupt status byte from DMP
uint8_t devStatus;    // Last device operation status (!0 = error)
uint16_t packetSize;  // Expected packet size from DMP (default = 42)
uint8_t FIFOBuffer[64];

Quaternion quaternion_vector;
VectorFloat gravity_vector;
float principal_vector[3]; // [yaw, pitch, roll]

volatile bool MPUInterrupt = false; // Set to true when Interrupt pin is high
void DMPDataReady()
{
  MPUInterrupt = true;
}

void setup()
{
  Wire.begin();
  Wire.setClock(400000); // I2C clock speed

  Serial.begin(115200);
  while (!Serial)
    ; // Wait till Serial channel initialises

  mpu.initialize();
  pinMode(INTERRUPT_PIN, INPUT);

  while (mpu.testConnection() == false)
  {
    Serial.println(F("Error: MPU connection failed. Retrying!"));
  }

  Serial.println(F("Device: MPU connected!"));

  Serial.println(F("Device: Starting DMP initialization"));
  devStatus = mpu.dmpInitialize();

  // Set gyro offsets for minimum sensitivity
  mpu.setXGyroOffset(0);
  mpu.setYGyroOffset(0);
  mpu.setZGyroOffset(0);
  mpu.setXAccelOffset(0);
  mpu.setYAccelOffset(0);
  mpu.setZAccelOffset(0);

  if (devStatus != 0)
  {
    // 1 = Initial memory load failed
    // 2 = DMP config update failed
    Serial.print(F("Error: DMP initialisation failed! code:"));
    Serial.println(devStatus);
  }
  else
  {
    mpu.CalibrateAccel(6);
    mpu.CalibrateGyro(6);
    Serial.println(F("Device: Calibration Complete. Active offsets:"));
    mpu.PrintActiveOffsets();

    mpu.setDMPEnabled(true);

    attachInterrupt(INTERRUPT_PIN, DMPDataReady, RISING);
    MPUIntStatus = mpu.getIntStatus();

    Serial.println(F("Device: DMP enabled and initialzed!"));
    DMPReady = true;
    packetSize = mpu.dmpGetFIFOPacketSize();
  }
}

void loop()
{
  if (!DMPReady)
    return; // Wait till DMP is ready

  if (mpu.dmpGetCurrentFIFOPacket(FIFOBuffer))
  {

    mpu.dmpGetQuaternion(&quaternion_vector, FIFOBuffer);
    mpu.dmpGetGravity(&gravity_vector, &quaternion_vector);
    mpu.dmpGetYawPitchRoll(principal_vector, &quaternion_vector, &gravity_vector);
    // The angles are in radians

    // The dot on the MPU chip was facing towards the user and on his left side.
    // Any change in the configuration will result in the interchange of roll and pitch.
    // TODO: use range based approach so as to compensate for inaccuracy.
    if (principal_vector[0] == 0){
      Serial.print("[yaw]Centered ,");
    } else if (principal_vector[0] > 0) {
      Serial.print("Right, ");
    } else{
      Serial.print("Left ,");
    }

    if (principal_vector[2] == 0){
      Serial.println("[roll]Centered");
    } else if (principal_vector[2] < 0 ){
      Serial.println("Up");
    } else{
      Serial.println("Down");
    }

  }
}