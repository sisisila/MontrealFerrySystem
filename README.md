Link to repo: https://github.com/sisisila/MontrealFerrySystem/edit/main/README.md

Link to webserver: https://montrealferrysystem.onrender.com/

# Montreal Ferry System
Term project for SOEN 422 Embedded Systems.

## Project Overview
This miniature ferry and docking system aims to provide a possible solution to the overbearing traffic caused by people travelling from Greater Montréal to Montréal. By taking maritime routes over bridges and public transport, a weight could be taken off from the city's road-based transportation.   
The solution is presented in three parts: 1) a remote-controlled ferry with obstacle detection, 2) a web server displaying information about the ferry and its surroundings, and 3) an automated docking system for safe parking.

## Devices
### ESP32 #1 - Ferry & Its Controller
- Connects to bluetooth by phone with BLE
- '1' and '4' are used to control speed
- When '2' is pressed connect to the webserver with WiFi to send temperature and humidity sensor information and perform safety check
- '3' is for locking the motors and preps the system for sending safety check again
- Up, down, left and right lets you control the propellors to move whichever way
- Performs obstacle detection with IR sensor
- Connects to ESP32 #2 via ESP-NOW: receives state messages and sends departure approval message

### ESP32 #2 - Automated Docking System
- Connects to ESP32 #1 using ESP-NOW: sends state update messages during docking and receives departure approval
- When the boat gets close close enough to the dock's IR sensor, it sends a signal to ESP32 to activate docking by taking control of the motors
- LEDs light up correspondingly according to the ferry's state

## Setup & Running
There are 2 .ino files, each running on a different ESP32. Like their names say, `automated-docking.ino` must compile on the side and contains the message-sending logic during docking, while `ferry-controller.ino` runs on the ferry itself and unifies the logic for controlling the motors, deploying the web-server and receiving messages from the docking system.   
The entirety of the functionality resides on the branch called `docking`, as not everything has been merged to the main branch.

## Team members:
| Last Name  | First Name | Student ID |
| ------------- | ------------- | ------------- |
| Norane | Ibrir | 40278282 |
| Sila | Ben Khelifa | 40317881 |
| Sag Sesen | Elif | 40283343 |
