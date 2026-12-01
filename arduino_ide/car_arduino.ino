// @author Dženardas Jevič
// Themed Task: wifi remote controlled car (parking sensor and buzzer controlled by Arduino UNO)




#include <SoftwareSerial.h>




// sensor and buzzer pins
int trigPIN = 10;
int echoPIN = 11;
int buzzerPIN = 8;

// link to esp32
SoftwareSerial car(2, 3);

char state = '0'; // 0-off, 1-connected, 3-honk
long lastDataTime = 0;




// measure distance in cm
long readDistanceCM()
{
  digitalWrite(trigPIN, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPIN, LOW);

  long duration = pulseIn(echoPIN, HIGH, 25000);
  if(duration == 0){
    return 400;
  }
  return duration * 0.0343 / 2;
}




void setup()
{
  pinMode(trigPIN, OUTPUT);
  pinMode(echoPIN, INPUT);
  pinMode(buzzerPIN, OUTPUT);
  Serial.begin(9600); // computer
  car.begin(9600); // esp32
}




void loop()
{
  // read state esp32
  while(car.available()){
    char c = car.read();
    if(c >= '0' && c <= '3'){
      if(c != state){
        Serial.print("> Gavau is ESP32: ");
        Serial.println(c);
      }
      state = c;
      lastDataTime = millis();
    }
  }
  // no data for 1 s - connection lost
  if((millis() - lastDataTime) > 1000){
    state = '0';
  }

  // no buzzer if not connected
  if(state == '0') { 
    noTone(buzzerPIN); return; 
  }

  // honk
  if(state == '3'){
    tone(buzzerPIN, 2000);
    return;
  }

  // parking sensor
  long distance = readDistanceCM();
  Serial.print("Atstumas: ");
  Serial.print(distance);
  Serial.println(" cm");

  if(distance > 100){
    noTone(buzzerPIN);
    delay(200);
  } else if(distance > 50){
    tone(buzzerPIN, 1000);
    delay(100);
    noTone(buzzerPIN);
    delay(500);
  } else if(distance > 25){
    tone(buzzerPIN, 1500);
    delay(100);
    noTone(buzzerPIN);
    delay(300);
  } else{
    tone(buzzerPIN, 2000);
    delay(100);
    noTone(buzzerPIN);
    delay(100);
  }
}
