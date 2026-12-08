# Montreal Ferry System
Term project for SOEN 422 Embedded Systems presented to Professor Alexis Yanez.

## Project Overview
This miniature ferry and docking system aims to provide a possible solution to the overbearing traffic caused by people travelling from Greater Montréal to Montréal. By taking maritime routes over bridges and public transport, a weight could be taken off from the city's road-based transportation.   
The solution is presented in three parts: 1) a remote-controlled ferry with obstacle detection, 2) a web server displaying information about the ferry and its surroundings, and 3) an automated docking system for safe parking.

### Team members:
| Last Name  | First Name | Student ID |
| ------------- | ------------- | ------------- |
| Norane | Ibrir | 40278282 |
| Sila | Ben Khelifa | 40317881 |
| Sag Sesen | Elif | 40283343 |

## Setup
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
