🏠 ESP8266 Smart Home Automation System

An IoT-based Smart Home Automation System developed using the ESP8266 microcontroller. This project provides a web-based interface and MQTT communication for remotely monitoring and controlling household electrical appliances.

The system is designed to demonstrate the integration of embedded systems, wireless communication, IoT technologies, and web-based control in a practical home automation application.

🚀 Project Features

- Wireless Control: Control household electrical appliances through a web-based interface.
- MQTT Communication: Exchange control commands and device status using the MQTT protocol.
- Multi-Channel Relay Control: Independently control five electrical outputs.
- Web-Based Interface: User-friendly interface for managing connected devices.
- User Authentication: Login system to restrict access to the control panel.
- Session Management: Automatic session timeout for improved access control.
- State Persistence: Store relay states using the ESP8266 EEPROM functionality.
- Remote Accessibility: Support for controlling devices through an internet-connected MQTT broker.

🛠️ Hardware Components

- ESP8266 NodeMCU Development Board
- 5-Channel Relay Outputs
- 12V Power Supply
- DC-DC Buck Converter
- Connecting Wires and Electronic Components

💻 Software & Technologies

- Arduino IDE
- C/C++ (Embedded Programming)
- ESP8266 Wi-Fi
- MQTT Protocol
- PubSubClient Library
- ESP8266WebServer Library
- EEPROM
- HTML
- CSS
- JavaScript

⚙️ System Architecture

The ESP8266 acts as the main controller of the system.

It connects to a Wi-Fi network and communicates with an MQTT broker to exchange commands and device status information.

Users can access the web interface to control the connected electrical appliances. The ESP8266 processes the received commands and controls the corresponding relay channels.

📡 Communication Protocol

MQTT is used as the messaging protocol between the ESP8266 and the MQTT broker.

The system uses separate MQTT topics for controlling each output and publishing its current state.

🔐 User Interface & Authentication

The project includes a web-based control panel with a login system.

Users must authenticate before accessing the home automation dashboard.

Session management is implemented to automatically terminate inactive sessions.

🎯 Project Objectives

- Gain practical experience in embedded systems development.
- Understand wireless communication using ESP8266.
- Implement MQTT-based IoT communication.
- Develop web-based hardware control applications.
- Integrate hardware and software components into a complete system.

🔮 Future Improvements

- Integration with mobile applications.
- Improved system security and authentication.
- Real-time energy consumption monitoring.
- Integration with additional sensors.
- Development of a more advanced IoT dashboard.

👨‍💻 Developer

Arian Mahmoudi

Electrical Engineering | Electronics

Interested in Embedded Systems, IoT, Analog Electronics, and Circuit Design.
