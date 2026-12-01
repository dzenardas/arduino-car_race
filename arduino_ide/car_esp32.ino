// @author Dženardas Jevič
// Themed Task: wifi remote controlled car (whole car controlled by ESP32)




// remotexy settings
#define REMOTEXY_MODE__WIFI_POINT
#include <WiFi.h>
#include <EEPROM.h>

#define REMOTEXY_WIFI_SSID "arduino-car_race"
#define REMOTEXY_WIFI_PASSWORD "12345678"
#define REMOTEXY_SERVER_PORT 6377

#include <RemoteXY.h>

// RemoteXY GUI configuration  
#pragma pack(push, 1)  
uint8_t const PROGMEM RemoteXY_CONF_PROGMEM[] =   // 115 bytes V19 
  { 255,4,0,2,0,108,0,19,0,0,0,97,114,100,117,105,110,111,45,99,
  97,114,95,114,97,99,101,0,31,2,106,200,200,84,1,1,5,0,1,14,
  52,57,57,109,44,30,30,0,118,31,72,79,78,75,0,4,91,57,7,86,
  160,30,16,49,0,2,26,5,213,29,143,143,23,12,60,60,32,2,26,31,
  129,55,9,71,29,145,4,45,8,64,17,77,111,116,111,114,32,115,112,101,
  101,100,0,67,79,40,21,24,147,15,40,10,86,2,26 };
  
// this structure defines all the variables and events of your control interface 
struct {

    // input variables
  uint8_t honk; // =1 if button pressed, else =0, from 0 to 1
  int8_t speedSlider; // from 0 to 100
  int8_t joystick_x; // from -100 to 100
  int8_t joystick_y; // from -100 to 100

    // output variables
  int16_t speedValue; // -32768 .. +32767

    // other variable
  uint8_t connect_flag;  // =1 if wire connected, else =0

} RemoteXY;   
#pragma pack(pop)




// motor pins
int leftEnable = 22;
int leftIn1 = 26;
int leftIn2 = 18;
int rightEnable = 21;
int rightIn1 = 19;
int rightIn2 = 23;

// link to arduino uno
int unoTX = 25; // IO25 -> uno D2

// status led (blue led)
int statusLED = 2;
bool ledOn = false;
long lastBlinkTime = 0;

// driving settings
int motorSpeed = 140; // 0-255
int savedSpeed = 140; // saved in EEPROM
int minSpeed = 100;
int maxSpeed = 150;
int turnPercent = 40; // less=sharper turn
int rampStep = 10;
int rampInterval = 15;

int curL = 0, curR = 0; // current speed
long lastRampTime = 0;

bool wasConnected = false;

int VERSION = 1; // signature in EEPROM (address 0)

// auto save of the speed
int lastSlider = -1;
long sliderChangeTime = 0;
int saveDelay = 1000;

// changed in interrupts
volatile bool sampleFlag = false;
volatile long ticks = 0;
int sampleTime = 10; // 10 ticks = 100 ms

hw_timer_t *timer = NULL;




// timer interrupt, every 10 ms
void IRAM_ATTR timerISR()
{
  ticks++;
  if(ticks % sampleTime == 0){
    sampleFlag = true;
  }
}




// one motor side, 0-255
void setMotor(int in1, int in2, int en, int speed)
{
  // direction
  digitalWrite(in1, speed > 0);
  digitalWrite(in2, speed < 0);
  // speed
  analogWrite(en, abs(speed));
}




// smooth drive
void driveSmooth(int targetL, int targetR)
{
  if((millis() - lastRampTime) < rampInterval) return;
  lastRampTime = millis();

  if(curL < targetL) curL = min(curL + rampStep, targetL);
  if(curL > targetL) curL = max(curL - rampStep, targetL);
  if(curR < targetR) curR = min(curR + rampStep, targetR);
  if(curR > targetR) curR = max(curR - rampStep, targetR);

  setMotor(leftIn1, leftIn2, leftEnable, curL);
  setMotor(rightIn1, rightIn2, rightEnable, curR);
}




// stop at once (when connection is lost)
void stopNow()
{
  curL = 0;
  curR = 0;
  setMotor(leftIn1, leftIn2, leftEnable, 0);
  setMotor(rightIn1, rightIn2, rightEnable, 0);
}




// slow blink - waiting, fast blink - connected
void blinkStatus()
{
  long blinkDelay = 1000;
  if(RemoteXY.connect_flag){
    blinkDelay = 150;
  }

  if((millis() - lastBlinkTime) >= blinkDelay){
    lastBlinkTime = millis();
    ledOn = !ledOn;
    digitalWrite(statusLED, ledOn);
  }
}




void setup()
{
  pinMode(leftEnable, OUTPUT);
  pinMode(leftIn1, OUTPUT);
  pinMode(leftIn2, OUTPUT);
  pinMode(rightEnable, OUTPUT);
  pinMode(rightIn1, OUTPUT);
  pinMode(rightIn2, OUTPUT);
  pinMode(statusLED, OUTPUT);
  stopNow();

  Serial.begin(115200); // computer
  
  // check EEPROM
  EEPROM.begin(8);
  if(EEPROM.read(0) == VERSION){
    savedSpeed = EEPROM.read(1);
    if(savedSpeed < minSpeed || savedSpeed > maxSpeed){
      savedSpeed = 140;
    }
  } else{
    EEPROM.write(0, VERSION);
    EEPROM.write(1, savedSpeed);
    EEPROM.commit();
  }
  motorSpeed = savedSpeed;
  Serial.print("saved speed: ");
  Serial.println(savedSpeed);

  timer = timerBegin(1000000);
  timerAttachInterrupt(timer, &timerISR);
  timerAlarm(timer, 10000, true, 0);

  Serial1.begin(9600, SERIAL_8N1, -1, unoTX); // uno
  RemoteXY_Init(); // start wifi
  Serial.println("car ready");
}




void loop()
{
  RemoteXYEngine.handler(); // read phone
  blinkStatus();

  // connection changed
  bool connected = RemoteXY.connect_flag;
  if(connected != wasConnected){
    wasConnected = connected;
    if(connected){
      Serial.println("phone connected");
    } else{
      Serial.println("phone disconnected");
    }
  }

  // speed from phone slider, 0-use saved speed
  if(RemoteXY.speedSlider > 0){
    motorSpeed = map(RemoteXY.speedSlider, 1, 100, minSpeed, maxSpeed);
  } else{
    motorSpeed = savedSpeed;
  }

  // slider changed, remember when
  if(RemoteXY.speedSlider != lastSlider){
    lastSlider = RemoteXY.speedSlider;
    sliderChangeTime = millis();
  }

  // slider same for 1s and speed new: save to eeprom
  if(connected && RemoteXY.speedSlider > 0
     && motorSpeed != savedSpeed
     && (millis() - sliderChangeTime) > saveDelay){
    savedSpeed = motorSpeed;
    EEPROM.write(1, savedSpeed);
    EEPROM.commit();
    Serial.print("new saved speed: ");
    Serial.println(savedSpeed);
  }

  // every 100 ms
  if(sampleFlag == true){
    sampleFlag = false;

    // show speed on phone
    RemoteXY.speedValue = motorSpeed;

    // send state to uno
    char state = '0'; // '0'-no phone
    if(connected){
      state = '1'; // '1'-phone connected
      if(RemoteXY.honk){
        state = '3'; // '3'-honk
      }
    }
    Serial1.write(state);
  }

  // drive by joystick
  if(!connected){
    stopNow();
  } else {
    int targetL = 0, targetR = 0;

    int throttle = 0; // 1-forward, -1-backward, 0-stop
    int turn = 0; // 1-right, -1-left, 0-straight
    if(RemoteXY.joystick_y > 30) throttle = 1;
    if(RemoteXY.joystick_y < -30) throttle = -1;
    if(RemoteXY.joystick_x > 30) turn = 1;
    if(RemoteXY.joystick_x < -30) turn = -1;

    if(throttle != 0){
      // drives in an arc
      targetL = throttle * motorSpeed;
      targetR = throttle * motorSpeed;
      if(turn > 0) targetR = targetR * turnPercent / 100;   // right turn
      if(turn < 0) targetL = targetL * turnPercent / 100;   // left turn
    } else if(turn != 0){
      // turns in place
      targetL = turn * motorSpeed;
      targetR = -turn * motorSpeed;
    }

    driveSmooth(targetL, targetR);
  }
}
