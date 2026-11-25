from flask import Flask, render_template, jsonify, request
from datetime import datetime, timezone

app = Flask(__name__)

# Simulated route data
ROUTES = {
    "dock_1": {
        "destination": "dock_2",
        "route": ["Dock 1", "Dock 2"]
    },
    "dock_2": {
        "destination": "dock_1",
        "route": ["Dock 2", "Dock 1"]
    }
}

# Information received from latest ESP32 Request
latest_status = {
    "current_dock": None,
    "destination": None,
    "temperature": None,
    "humidity": None,
    "battery": None,
    "departure_authorized": None,
    "reason": "Waiting for ESP32 data",
    "last_updated": None
}

# Main webpage
@app.route("/")
def home():
    return render_template("index.html")

# Retrieve readings from ESP32 to display on dashboard
@app.route("/api/status")
def get_status():
    return jsonify(latest_status)

# Function call when route is requested
@app.route("/api/request-route", methods=["POST"])
def request_route():
    data = request.get_json(silent=True) or {}

    current_dock = data.get("current_dock")
    temperature = data.get("temperature")
    humidity = data.get("humidity")
    battery = data.get("battery")

    if current_dock not in ROUTES:
        return jsonify({"error": "Invalid dock"}), 400

    # Validate incoming sensor readings
    for value in (temperature, humidity, battery):
        if type(value) not in (int, float):
            return jsonify({
                "error": "Missing or invalid sensor data"
            }), 400

    if not (0 <= humidity <= 100 and 0 <= battery <= 100):
        return jsonify({
            "error": "Sensor values out of range"
        }), 400

    # Simulated pre-departure safety conditions
    if temperature <= 2:
        authorized = False
        reason = "Low temperature warning"

    elif battery < 25:
        authorized = False
        reason = "Battery too low"

    else:
        authorized = True
        reason = "Pre-departure checks passed"

    # Determine assigned route
    assigned_route = ROUTES[current_dock]

    # Save latest readings for the dashboard
    latest_status.update({
        "current_dock": current_dock,
        "destination": assigned_route["destination"],
        "temperature": temperature,
        "humidity": humidity,
        "battery": battery,
        "departure_authorized": authorized,
        "reason": reason,
        "last_updated": datetime.now(
            timezone.utc
        ).isoformat()
    })

    # Prepare server response
    response = {
        "departure_authorized": authorized,
        "reason": reason
    }

    if authorized:
        response["destination"] = assigned_route["destination"]
        response["route"] = assigned_route["route"]

    return jsonify(response)


@app.route("/api/route/<current_dock>")
def get_route(current_dock):
    if current_dock not in ROUTES:
        return jsonify({
            "error": "Unknown docking station"
        }), 404

    return jsonify(ROUTES[current_dock])


if __name__ == "__main__":
    app.run(
        host="0.0.0.0",
        port=5000,
        debug=False
    )
