
import requests

# Flask server address
SERVER_URL = "http://127.0.0.1:5000"

# Simulated ESP32 sensor reading
current_dock = "dock_2"

# Simulated sensor readings
temperature = 8.0
humidity = 45.0
battery = 15

# Information sent to the cloud
payload = {
    "current_dock": current_dock,
    "temperature": temperature,
    "humidity": humidity,
    "battery": battery
}

print("ESP32: Requesting route...")
print("Current dock:", current_dock)
print("Temperature:", temperature, "°C")
print("Humidity:", humidity, "%")
print("Battery:", battery, "%")

try:
    # UPLINK: ESP32 -> Flask
    response = requests.post(
        f"{SERVER_URL}/api/request-route",
        json=payload,
        timeout=5
    )

    response.raise_for_status()

    # DOWNLINK: Flask -> ESP32
    data = response.json()

    print("\nServer response:")

    if data["departure_authorized"]:
        print("Departure APPROVED!")
        print("Destination:", data["destination"])
        print("Route:", " -> ".join(data["route"]))
    else:
        print("Departure DENIED!")
        print("Reason:", data["reason"])
        print("Ferry remains docked.")


except requests.exceptions.RequestException as error:
    print("Communication error:", error)
