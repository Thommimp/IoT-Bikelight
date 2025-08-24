//-----------------------------
// GPS 7N Module to ESP32 code.
// 34346, DTU.
// Tomás Ruiz Aybar
// Albert Saez
//-----------------------------

#include <Wire.h>
#include <TinyGPS++.h>

// Define RX and TX pins for Serial2 on ESP32
#define RXD2 16
#define TXD2 17

// Create a HardwareSerial object on port 1
HardwareSerial neogps(1);

// Variable to store incoming characters
char datoCmd = 0;

// Set to 1 to print raw NMEA sentences from the GPS module
#define NMEA 0

// Create TinyGPS++ object to parse GPS data
TinyGPSPlus gps;

//-------------------------------------------------------------------------------------------------------------------

void setup() 
{
  // Initialize USB Serial Monitor
  Serial.begin(115200);

  // Initialize GPS serial communication on defined pins and 9600 baud rate
  neogps.begin(9600, SERIAL_8N1, RXD2, TXD2); 

  // Small delay to ensure everything is ready
  delay(2000);
}

//-------------------------------------------------------------------------------------------------------------------

void loop() 
{
  // If NMEA is enabled, print raw GPS NMEA sentences to Serial
  if (NMEA)
  {
    while (neogps.available())
    {
      datoCmd = (char)neogps.read(); 
      Serial.print(datoCmd);
    }
  } 
  else
  {
    // Try to read and decode GPS data for up to 1 second
    boolean newData = false;
    for (unsigned long start = millis(); millis() - start < 1000;)
    {
      while (neogps.available())
      {
        if (gps.encode(neogps.read()))
        {
          newData = true;         
        }
      }
    }  

    // If new GPS data was successfully decoded
    if(newData == true)
    {
      newData = false;

      // Print number of satellites (for debugging)
      Serial.println(gps.satellites.value());    

      // Display full GPS information
      Visualizacion_Serial();
    }
  }
}

//-------------------------------------------------------------------------------------------------------------------

void Visualizacion_Serial(void)
{ 
  // Check if location data is valid
  if (gps.location.isValid() == 1)
  {  
    Serial.print("Lat: ");
    Serial.println(gps.location.lat(), 6);

    Serial.print("Lng: ");
    Serial.println(gps.location.lng(), 6);  

    Serial.print("Speed: ");
    Serial.println(gps.speed.kmph());    

    Serial.print("SAT:");
    Serial.println(gps.satellites.value());

    Serial.print("ALT:");   
    Serial.println(gps.altitude.meters(), 0);     

    Serial.print("Date: ");
    Serial.print(gps.date.day()); Serial.print("/");
    Serial.print(gps.date.month()); Serial.print("/");
    Serial.println(gps.date.year());

    Serial.print("Hour: ");
    Serial.print(gps.time.hour()); Serial.print(":");
    Serial.print(gps.time.minute()); Serial.print(":");
    Serial.println(gps.time.second());

    Serial.println("---------------------------");
  }
  else
  {
    // Location is invalid – likely no satellite fix yet
    Serial.println("No GPS signal");  
  }  
}
