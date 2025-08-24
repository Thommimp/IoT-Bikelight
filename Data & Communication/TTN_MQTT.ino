/*
 * Author: Albert Saez and Tomás Ruiz
 * DTU, 34346
 * Date: 18-03-2025
 *
 * Transmit a one byte packet via TTN. This happens as fast as possible, while still keeping to
 * the 1% duty cycle rules enforced by the ESP32's built in LoRaWAN stack. Even though this is
 * allowed by the radio regulations of the 868MHz band, the fair use policy of TTN may prohibit this.
 *
 * CHECK THE RULES BEFORE USING THIS PROGRAM!
 *
 * CHANGE ADDRESS!
 * Change the device address, network (session) key, and app (session) key to the values
 * that are registered via the TTN dashboard.
 * The appropriate line is "myLora.initABP(XXX);" or "myLora.initOTAA(XXX);"
 * When using ABP, it is advised to enable "relax frame count".
 *
 * Connect the RN2xx3 as follows:
 * RN2xx3 -- ESP8266
 * Uart TX -- GPIO16
 * Uart RX -- GPIO17
 * Reset -- GPIO23
 * Vcc -- 3.3V
 * Gnd -- Gnd
 *
 */
#include <rn2xx3.h>
//#include <SoftwareSerial.h>
#include <Arduino.h>
#include <HardwareSerial.h>

HardwareSerial mySerial(1);

#define TXD2 17  // Define your TX pin
#define RXD2 16  // Define your RX pin
#define RST 23   // Define your reset pin

#define RESET 23

//create an instance of the rn2xx3 library,
//giving the software UART as stream to use,
//and using LoRa WAN
rn2xx3 myLora(mySerial);

// the setup routine runs once when you press reset:
void setup() {
  
  pinMode(5, OUTPUT);
  led_on();

  // Open serial communications and wait for port to open:
  Serial.begin(57600);
  //mySerial.begin(57600);

  mySerial.setRxBufferSize(1024);
  mySerial.begin(57600, SERIAL_8N1, RXD2, TXD2);
  mySerial.setTimeout(1000);

  delay(1000); //wait for the arduino ide's serial console to open

  Serial.println("Startup");

  initialize_radio();

  //transmit a startup message
  myLora.tx("TTN Mapper on ESP32 node");

  led_off();
  delay(2000);
}

void initialize_radio()
{
  //reset RN2xx3
  pinMode(RESET, OUTPUT);
  digitalWrite(RESET, LOW);
  delay(100);
  digitalWrite(RESET, HIGH);

  delay(100); //wait for the RN2xx3's startup message
  mySerial.flush();

  //check communication with radio
  String hweui = myLora.hweui();
  while(hweui.length() != 16)
  {
    Serial.println("Communication with RN2xx3 unsuccessful. Power cycle the board.");
    Serial.println(hweui);
    delay(10000);
    hweui = myLora.hweui();
  }

  //print out the HWEUI so that we can register it via ttnctl
  Serial.println("When using OTAA, register this DevEUI: ");
  Serial.println(hweui);
  Serial.println("RN2xx3 firmware version:");
  Serial.println(myLora.sysver());

  //configure your keys and join the network
  Serial.println("Trying to join TTN");
  bool join_result = false;

  //OTAA: initOTAA(String AppEUI, String AppKey);
  //join_result = myLora.initOTAA("BE7A000000001465", "DDF7252AF9C5AA943DF1E2B11663EE1F");
  join_result = myLora.initOTAA("0000000000000000", "92EEEED97901DAB5D18CCE7F6B59A179");

  while(!join_result)
  {
    Serial.println("Unable to join. Are your keys correct, and do you have TTN coverage?");
    delay(60000); //delay a minute before retry
    join_result = myLora.init();
  }
  Serial.println("Successfully joined TTN");

}

// the loop routine runs over and over again forever:
void loop() {
    led_on();

    Serial.println("TXing");
    myLora.tx("!"); //one byte, blocking function

    led_off();
    
    // Fetch and print received data
    static String lastReceived = "";  
    String str = myLora.getRx();

    if (str.length() > 0 && str != lastReceived) {
        Serial.println("Data received: " + str);
        lastReceived = str; 
    }
    

    delay(2000);
}

void led_on()
{
  digitalWrite(5, 1);
}

void led_off()
{
  digitalWrite(5, 0);
}
