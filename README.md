Link to repo: https://github.com/sisisila/MontrealFerrySystem/edit/main/README.md
# Montreal Ferry System
Term project for SOEN 422 Embedded Systems.

## Project Overview
This miniature ferry and docking system aims to provide a possible solution to the overbearing traffic caused by people travelling from Greater Montréal to Montréal. By taking maritime routes over bridges and public transport, a weight could be taken off from the city's road-based transportation.   
The solution is presented in three parts: 1) a remote-controlled ferry with obstacle detection, 2) a web server displaying information about the ferry and its surroundings, and 3) an automated docking system for safe parking.

### Team members:
| Last Name  | First Name | Student ID |
| ------------- | ------------- | ------------- |
| Norane | Ibrir | 40278282 |
| Sila | Ben Khelifa | 40317881 |
| Sag Sesen | Elif | 40283343 |

## Setup & Running
There are 2 .ino files, each running on a different ESP32. Like their names say, `automated-docking.ino` must compile on the side and contains the message-sending logic during docking, while `ferry-controller.ino` runs on the ferry itself and unifies the logic for controlling the motors, deploying the web-server and receiving messages from the docking system.   
The entirety of the functionality resides on the branch called `docking`, as not everything has been merged to the main branch.

### Create environment:
```
python -m venv .venv
```

### Go into environment:
```
source .venv/Scripts/activate
```

### Update requirements:
```
pip freeze > requirements.txt
```

### Run main app which is the web server:
```
python app.py
```

### Run simulation of esp32 receiving requests and sending them to web server:
```
python simulate_esp32.py
```

### Run dummy bluetooth controller:
```
python bluetooth_controller.py
```
