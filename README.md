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