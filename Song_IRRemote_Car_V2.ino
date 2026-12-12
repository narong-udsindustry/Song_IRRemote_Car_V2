#include <ACB_SmartCar_V2.h>
#include <IRremote.hpp>
#include <ESP32Servo.h> 

ACB_SmartCar_V2 MyCar; //Create a ACB_SmartCar_V2 object to control the car
Servo myServo; //Create servo object to control a servo
ESP32PWM buzzerPWM; //Create a ESP32PWM object to control the buzzer

int Speed = 255; //Set the car wheel rotating speed
int IRpin = 4; //Declare the IR Detector pin
int servoPin = 25; //Declare the pin of the motor
unsigned long lastCommandTime = 0; //Record the time of the last received command
const unsigned long commandTimeout = 100; //Set the timeout period (milliseconds)
uint32_t last_decode = 0; // Variable to store the previously decoded raw data
uint32_t current_decode = 0;// Variable to store the currently decoded raw data

/////////////////////////////////////////////////
//  Buzzer Setup
/////////////////////////////////////////////////
#define C4 262 //Define the frequency of each note
#define D4 294
#define E4 330
#define F4 349
#define G4 392
#define A4 440
#define B4 494
#define Buzzer 33

int bpm=100;// Beats per minute
int tune[]= { 
// The frequencies are listed according to the short notation
  C4,C4,G4,G4,A4,A4,G4,
  F4,F4,E4,E4,D4,D4,C4,
  G4,G4,F4,F4,E4,E4,D4,
  G4,G4,F4,F4,E4,E4,D4,
};
float durt[]= {    //List the beats according to the musical notation
  1,1,1,1,1,1,2,
  1,1,1,1,1,1,2,
  1,1,1,1,1,1,2,
  1,1,1,1,1,1,2,
}; 



/////////////////////////////////////////////////
//  LED Setup
/////////////////////////////////////////////////
#define leftLed 12  //Declare the left LED pin
#define rightLed 2  //Declare the right LED pin
const int fadeDelay = 10; // Latency per brightness change (ms)

/////////////////////////////////////////////////
//  Light Tracking Setup  
/////////////////////////////////////////////////
#define Left_sensor 35 //Declare the pin of left tracking sensor
#define Middle_sensor 36 //Declare the pin of middle tracking sensor
#define Right_sensor 39 //Declare the pin of right tracking sensor
int Left_memory, Middle_memory, Right_memory;




/////////////////////////////////////////////////
//  void setup  
/////////////////////////////////////////////////
void setup() {
  pinMode(leftLed, OUTPUT); //Set the Left LED
  pinMode(rightLed, OUTPUT); //Set the Right LED
  Serial.begin(115200); // Set the serial baud rate to 115200
  IrReceiver.begin(IRpin, ENABLE_LED_FEEDBACK); // Start IR decoding 
  MyCar.Init();//Initialize all motors
  myServo.attach(servoPin); //Set the Servo motor
  //Set the servo motor to move to the initial position
  RunServo();
  delay(10);
  myServo.write(90);
  
  pinMode(Left_sensor, INPUT); //Set the Left Tracker
  pinMode(Middle_sensor, INPUT); //Set the Middle Tracker
  pinMode(Right_sensor, INPUT); //Set the Right Tracker
}

/////////////////////////////////////////////////
//  void loop  
/////////////////////////////////////////////////
void loop() {
  // Check for IR signal
  if (IrReceiver.decode()) { 
    lastCommandTime = millis(); 
   
  // IR Repeat Detection
    if (IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT) { 
      current_decode = last_decode; 
    } else {
      current_decode = IrReceiver.decodedIRData.decodedRawData;
    }
    
    if (current_decode != 0) { 
      Serial.print("IR Code: 0x");                  //Serial monitor
      Serial.println(current_decode, HEX);          //Serial monitor
      
      switch (current_decode) {                     //Decode button pressed
        case 0xB946FF00: CarForward(Speed); break;  //Arrow UP
        case 0xEA15FF00: CarBackward(Speed); break; //Arrow DOWN 
        case 0xBB44FF00: CarLeft(Speed); break;     //Arrow LEFT
        case 0xBC43FF00: CarRight(Speed); break;    //Arrow RIGHT
        case 0xE916FF00: CarNW(Speed); break;       //No.1
        case 0xF20DFF00: CarNE(Speed); break;       //No.3 
        case 0xF708FF00: CarSW(Speed); break;       //No.7
        case 0xA55AFF00: CarSE(Speed); break;       //No.9  
        case 0xF30CFF00: CarCounterClockwise(Speed); break; //No.4
        case 0xA15EFF00: CarClockwise(Speed); break;        //NO.6
        case 0xBF40FF00: PlaySound(); IrReceiver.resume();break ; //OK
        case 0xAD52FF00: myServo.write(90); break;                // 0
        case 0xBD42FF00: myServo.write(180); break;               // *
        case 0xB54AFF00: myServo.write(0); break;                 // # 
        case 0xE718FF00: LEDBreathe(); break;                     // 5
        case 0xE619FF00: RunServo(); break;                       // 2
      }  
      last_decode = current_decode; // record the last signal
    }
    
    IrReceiver.resume(); // Continue to receive IR Signal
  }
  
  // If No IR Signal more than 100 millisec: Stop the car
  if (millis() - lastCommandTime > commandTimeout) {
    CarForward(0); 
  } 
  
  delay(10); // Clear Watchdog (Board Hang prevention/Restart)

  //Read the value of left tracking sensor
  //Read the value of left tracking sensor
  if (analogRead(Left_sensor) != Left_memory) {
    Serial.print("Left_sensor_value:");
    Serial.println(analogRead(Left_sensor));
    Left_memory = analogRead(Left_sensor);
  }
  //Read the value of Middle tracking sensor
  if (analogRead(Middle_sensor) != Middle_memory) {
    Serial.print("Middle_sensor_value:");
    Serial.println(analogRead(Middle_sensor));
    Middle_memory = analogRead(Middle_sensor);
  }

 //Read the value of right tracking sensor
  if (analogRead(Right_sensor) != Right_memory) {
    Serial.print("Right_sensor_value:");
    Serial.println(analogRead(Right_sensor));
    Right_memory = analogRead(Right_sensor);
  }
}


/////////////////////////////////////////////////
//  void CarForward  
/////////////////////////////////////////////////
void CarForward(int Speed){
  //Control car forward moving
  MyCar.motorControl(1, Speed);
  MyCar.motorControl(2, Speed); 
  MyCar.motorControl(3, Speed); 
  MyCar.motorControl(4, Speed); 
}

/////////////////////////////////////////////////
//  void CarBackward  
/////////////////////////////////////////////////
void CarBackward(int Speed){
  //Control car Backward
  MyCar.motorControl(1, -Speed);  
  MyCar.motorControl(2, -Speed); 
  MyCar.motorControl(3, -Speed); 
  MyCar.motorControl(4, -Speed); 
}

/////////////////////////////////////////////////
//  void CarRight  
/////////////////////////////////////////////////
void CarRight(int Speed){
  //Control car Turn Right
  MyCar.motorControl(1, Speed);  
  MyCar.motorControl(2, -Speed); 
  MyCar.motorControl(3, -Speed); 
  MyCar.motorControl(4, Speed); 
}

/////////////////////////////////////////////////
//  void CarLeft  
/////////////////////////////////////////////////
void CarLeft(int Speed){
  //Control car Turn Right
  MyCar.motorControl(1, -Speed);  
  MyCar.motorControl(2, Speed); 
  MyCar.motorControl(3, Speed); 
  MyCar.motorControl(4, -Speed); 
}

/////////////////////////////////////////////////
//  void CarNE diagonal movement  
/////////////////////////////////////////////////
void CarNE(int Speed){
  //Control car Turn Right
  MyCar.motorControl(1, Speed);  
  MyCar.motorControl(4, Speed); 
}

/////////////////////////////////////////////////
//  void CarNW diagional movement  
/////////////////////////////////////////////////
void CarNW(int Speed){
  //Control car Turn Right
  MyCar.motorControl(2, Speed);  
  MyCar.motorControl(3, Speed); 
}

/////////////////////////////////////////////////
//  void CarSW diagional movement  
/////////////////////////////////////////////////
void CarSW(int Speed){
  //Control car Turn Right
  MyCar.motorControl(1, -Speed);  
  MyCar.motorControl(4, -Speed); 
}

/////////////////////////////////////////////////
//  void CarSE diagional movement  
/////////////////////////////////////////////////
void CarSE(int Speed){
  //Control car Turn Right
  MyCar.motorControl(2, -Speed);  
  MyCar.motorControl(3, -Speed); 
}

/////////////////////////////////////////////////
//  void CarClockwise Rotation movement  
/////////////////////////////////////////////////
void CarClockwise(int Speed){
  //Control car Clockwise Rotate
  MyCar.motorControl(1, Speed);  
  MyCar.motorControl(2, Speed); 
  MyCar.motorControl(3, -Speed); 
  MyCar.motorControl(4, -Speed); 
}

/////////////////////////////////////////////////
//  void CarCounterClockwise Rotation movement  
/////////////////////////////////////////////////
void CarCounterClockwise(int Speed){
  //Control car Counter Clockwise Rotate
  MyCar.motorControl(1, -Speed);  
  MyCar.motorControl(2, -Speed); 
  MyCar.motorControl(3, Speed); 
  MyCar.motorControl(4, Speed); 
}

/////////////////////////////////////////////////
//  void Playsound Buzzer Play Sound  
/////////////////////////////////////////////////
void PlaySound(){
  for(int x = 0; x < 28; x++) { 
    // Re-attach pin before driving frequency
    if (!buzzerPWM.attached()) {
      buzzerPWM.attachPin(Buzzer, 1000, 10);
    }
    
    buzzerPWM.writeTone(tune[x]); 
    delay(60000 / bpm * durt[x]);
    
    // Detach pin entirely to cut power cleanly and safely silence it
    buzzerPWM.detachPin(Buzzer); 
    delay(20); // Small rest between notes for music clarity
  }
}

/////////////////////////////////////////////////
//  void LEDBreathe (Blink slowly)   
/////////////////////////////////////////////////
void LEDBreathe(){
  for (int brightness = 0; brightness <= 255; brightness++)
  {
    analogWrite(leftLed,brightness);
    analogWrite(rightLed,brightness);
    delay(fadeDelay);
  }//gradually Turn on the headlights 
  for (int brightness = 255; brightness >= 0; brightness--)
  {
    analogWrite(leftLed,brightness);
    analogWrite(rightLed,brightness);
    delay(fadeDelay);
  }//Gradually extinguish the headlights
}

/////////////////////////////////////////////////
//  void RunServo servo motor movement  
/////////////////////////////////////////////////
void RunServo() {
  for(int angle = 0;angle <= 180;angle++){
    //Servo motor from 0 degrees to 180 degrees
    myServo.write(angle);
    delay(10); 
  }
  for(int angle = 180;angle >= 0;angle--){
    //Servo motor from 180 degrees to 0 degrees
    myServo.write(angle);
    delay(10); 
  }
}
