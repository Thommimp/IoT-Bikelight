# Data & Communication for the Project

This folder contains the code and documentation related to the project's communication system.

## Contents
- `TTN_MQTT.ino`: LoRaWAN communication code for the ESP32. It allows the MCU to connect to the TTN network to send and receive information.
    - The ESP32 was able to connect to the TTN network and send a very simple payload. This first part of the whole communication system was subscribed to a MQTT broker thanks to the already given TTN-MQTT TLS integration. Thus, the transmitted payload from the ESP32 client could reach the MQTT broker; then, from another client (PC) also listening to the same topic, it could receive the initial payload. Finally, to test bidirectional communication, a downlink message was sent from this second client to a second MQTT topic, which was listened to by the TTN network and then decoded in the ESP32. 
- `NEO_GPS.ino`: This Arduino sketch reads and parses GPS data from a **NEO-7N GPS module** connected to an **ESP32**, using the `TinyGPS++` library. It retrieves and displays the following real-time information:

    - Latitude & Longitude  
    - Speed [km/h]  
    - Number of Satellites  
    - Altitude [m]  
    - Date [UTC]  
    - Time [UTC]  

    The GPS data is received over `HardwareSerial` using custom TX/RX pins on the ESP32 (`GPIO16` and `GPIO17`), at a baud rate of 9600.

    You can optionally enable raw NMEA sentence output for debugging by setting the `NMEA` flag to `1` in the code.


## Authors
- Albert Saez
- Tomás Ruiz
