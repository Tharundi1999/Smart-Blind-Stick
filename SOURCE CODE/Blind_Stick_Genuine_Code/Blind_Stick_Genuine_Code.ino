#include <SoftwareSerial.h>
#include <TinyGPS++.h>
#include <SoftwareSerial.h>

static const int RXPin = 14, TXPin = 15; //
static const uint32_t GPSBaud = 9600;
TinyGPSPlus gps;                        // The TinyGPS++ object
SoftwareSerial ss(RXPin, TXPin);        // The serial connection to the GPS device
double latitude;
double longitude;
//**

//SIM900 TX is connected to Arduino D5
#define SIM800_TX_PIN 5

//SIM900 RX is connected to Arduino D4
#define SIM800_RX_PIN 12 //7

//Create software serial object to communicate with SIM800
SoftwareSerial serialSIM800(SIM800_TX_PIN, SIM800_RX_PIN);


#define echoPin_1 6 // attach pin D2 Arduino to pin Echo of HC-SR04
#define trigPin_1 7 //attach pin D3 Arduino to pin Trig of HC-SR04

#define echoPin_2 8 // attach pin D2 Arduino to pin Echo of HC-SR04
#define trigPin_2 10 //attach pin D3 Arduino to pin Trig of HC-SR04

int buzzer = 4;
int water_Sensor = 11;
int water_State;
int vibration_Motor = 2;

// digital pin 2 has a pushbutton attached to it. Give it a name:
int pushButton = 9;

// defines variables
long duration_1; // variable for the duration of sound wave travel
int distance_1; // variable for the distance measurement
long duration_2; // variable for the duration of sound wave travel
int distance_2; // variable for the distance measurement

void setup() {
  pinMode(trigPin_1, OUTPUT); // Sets the trigPin as an OUTPUT
  pinMode(echoPin_1, INPUT); // Sets the echoPin as an INPUT
  pinMode(trigPin_2, OUTPUT); // Sets the trigPin as an OUTPUT
  pinMode(echoPin_2, INPUT); // Sets the echoPin as an INPUT
  Serial.begin(9600); // // Serial Communication is starting with 9600 of baudrate speed

  pinMode(buzzer, OUTPUT); // Sets the trigPin as an OUTPUT
  pinMode(water_Sensor, INPUT); // Sets the trigPin as an OUTPUT
  pinMode(vibration_Motor, OUTPUT); // Sets the trigPin as an OUTPUT
  pinMode(pushButton, INPUT);

  //  while (!Serial);

  //Being serial communication witj Arduino and SIM800
  serialSIM800.begin(9600);
  delay(1000);
  ss.begin(GPSBaud);///gps  // put this after gsm module connection check

  randomSeed(analogRead(A3));//**


}
void loop() {
  read_Ultra_1();
  read_Ultra_2();
  read_Water_Sensor();
  int buttonState = digitalRead(pushButton);
  if (buttonState == 1) {
    int a = 0;
    do {
      a = a + 1;
      delay(10);
      Serial.println(a);
      int buttonState = digitalRead(pushButton);
      if (buttonState == 0) {
        one_Pressed_Send_Sms();
      }

    } while (a < 400);
    long_Pressed_Send_Sms();
  }



  if ((distance_2 < 70) || (distance_1 < 30)) {
    digitalWrite(buzzer, HIGH);
  }
  else {
    digitalWrite(buzzer, LOW);
  }


  delay(1000);

}

void read_Ultra_1() {
  // Clears the trigPin condition
  digitalWrite(trigPin_1, LOW);
  delayMicroseconds(2);
  // Sets the trigPin HIGH (ACTIVE) for 10 microseconds
  digitalWrite(trigPin_1, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin_1, LOW);
  // Reads the echoPin, returns the sound wave travel time in microseconds
  duration_1 = pulseIn(echoPin_1, HIGH);
  // Calculating the distance
  distance_1 = duration_1 * 0.034 / 2; // Speed of sound wave divided by 2 (go and back)
  // Displays the distance on the Serial Monitor
  Serial.print("Distance: ");
  Serial.print(distance_1);
  Serial.println(" cm");
  delay(100);
}

void read_Ultra_2() {
  // Clears the trigPin condition
  digitalWrite(trigPin_2, LOW);
  delayMicroseconds(2);
  // Sets the trigPin HIGH (ACTIVE) for 10 microseconds
  digitalWrite(trigPin_2, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin_2, LOW);
  // Reads the echoPin, returns the sound wave travel time in microseconds
  duration_2 = pulseIn(echoPin_2, HIGH);
  // Calculating the distance
  distance_2 = duration_2 * 0.034 / 2; // Speed of sound wave divided by 2 (go and back)
  // Displays the distance on the Serial Monitor
  Serial.print("Distance 2: ");
  Serial.print(distance_2);
  Serial.println(" cm");

  delay(100);
}

void read_Water_Sensor() {
  water_State = digitalRead(water_Sensor);
  Serial.println(water_State);

  if (water_State == 0) {
    digitalWrite(vibration_Motor, HIGH);

  }
  else {
    digitalWrite(vibration_Motor, LOW);
  }
}

void one_Pressed_Send_Sms() {
  Serial.println("Setup Complete!");
  Serial.println("Sending short SMS...");

  //Set SMS format to ASCII
  serialSIM800.write("AT+CMGF=1\r\n");
  delay(1000);

  //Send new SMS command and message number
  serialSIM800.write("AT+CMGS=\"0771807979\"\r\n");
  delay(1000);


  //Send SMS content
  serialSIM800.write("I have Safely Arrived.");
  delay(1000);

  //Send Ctrl+Z / ESC to denote SMS message is complete
  serialSIM800.write((char)26);
  delay(1000);

  Serial.println("SMS Sent!");

  asm volatile ("  jmp 0");
  // delay(100);        // delay in between reads for stability
}

void long_Pressed_Send_Sms() {


  find_GPS();

  Serial.println("Setup Complete!");
  Serial.println("Sending long SMS...");

  //Set SMS format to ASCII
  serialSIM800.write("AT+CMGF=1\r\n");
  delay(1000);

  //Send new SMS command and message number
  serialSIM800.write("AT+CMGS=\"0771807979\"\r\n");
  delay(1000);


  //Send SMS content
  serialSIM800.write("Please Track my Location. ");
  delay(1000);
  serialSIM800.write("https://www.google.com/maps/place/");
  delay(1000);
  serialSIM800.print(latitude, 6); //Send SMS content
  serialSIM800.print(",");     //Send SMS content
  serialSIM800.print(longitude, 6); //Send SMS content

  //Send Ctrl+Z / ESC to denote SMS message is complete
  serialSIM800.write((char)26);
  delay(1000);

  Serial.println("SMS Sent!");


  //delay(100);        // delay in between reads for stability
  asm volatile ("  jmp 0");
}

void find_GPS() {
  unsigned long start = millis();
  // ss.begin(9600);///gps
  do
  {
    while (ss.available())
      gps.encode(ss.read());

  } while (millis() - start < 2000);



  if (gps.location.isUpdated()) {
    //Serial.println(gps.location.lat(),6);
    //Serial.println(gps.location.lng(),6);
    //    latitude1 = gps.location.lat(),6;
    //    longitude1 = gps.location.lng(),6;
    latitude = (gps.location.lat());
    longitude = (gps.location.lng());

  }

  Serial.println(latitude, 6);
  Serial.println(longitude, 6);
  //          mySerial.print(latitude,6);//Send SMS content
  //          mySerial.print(", ");     //Send SMS content
  //          mySerial.print(longitude,6);//Send SMS content
  //          delay(1000);
}
