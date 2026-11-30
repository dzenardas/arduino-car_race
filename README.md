# Race car (Wi-Fi Remote Controlled Car)
This project is a car controlled with a phone over Wi-fi using ESP, Arduino UNO R3 and other components (see documentation.pdf for the brief note). The ESP32 creates its own Wi-Fi network and drives four DC motors through an L298N driver. The Arduino Uno controls the parking sensor and the buzzer and it gets the car state from the ESP32. The motor speed is saved in EEPROM, so it is still there after power off.

The circuit was made in Cirkit Designer instead of Tinkercad, because this car needs website with parts similar to the real ones (ESP32, L298N), which Tinkercad does not have.

## Features
- Phone control over Wi-Fi with the RemoteXY app (joystick, speed, slider and honk button)
- Car drives forward and backward, turn in an arc and can turn in place
- Car stops immediately when phone is disconnected
- Speed is saved in EEPROM when slider does not move for 1 second
- Parking sensor beeps faster when obstacle is closer
- Blue LED on ESP32 blinks slowly while waiting for the phone and fast when connected

## How to use
1. Wire the circuit like in documentation.pdf (or open the project in Cirkit Designer [CODE PROVIDED IN CIRKIT DESIGNER IS MEANT ONLY FOR TESTING AND WONT WORK AS WANTED]);
2. Install the ESP32 board package and RemoteXY library in Arduino IDE;
3. Upload car_esp32.no to the ESP32 and car_arduino.ino to the Arduino Uno;
4. Power the car and connect the phone to the Wi-Fi network `arduino-car_race` (password `12345678`);
5. Open RemoteXY app and connect to the car (port `6377`);
6. Drive the joystick, change speed with the slider and press honk button to honk;
7. Restart the car and last saved speed is used;

## Files
- car_esp32.ino - ESP32 code (Wi-Fi, RemoteXY, motors, EEPROM)
- car_arduino.ino - Arduino Uno code (parking sensor, buzzer)
- documentation.pdf - brief note (design, timer config, ISR roles, EEPROM layout, pin connections, tests, known issues)
