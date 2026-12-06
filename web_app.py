
from flask import Flask, render_template, request, jsonify
import os
import csv
import math

app = Flask(__name__)
FILE = os.path.join(os.path.dirname(__file__), "sensors_data.txt")


def load_sensors():
    sensors = []
    if not os.path.exists(FILE):
        return sensors

    with open(FILE, "r", newline="") as file:
        reader = csv.reader(file)
        for row in reader:
            if len(row) == 4:
                try:
                    sensors.append({
                        "id": int(row[0]),
                        "name": row[1],
                        "reading": float(row[2]),
                        "status": row[3]
                    })
                except ValueError:
                    continue
    return sensors


def save_sensors(sensors):
    with open(FILE, "w", newline="") as file:
        writer = csv.writer(file)
        for s in sensors:
            writer.writerow([
                s["id"], s["name"], s["reading"], s["status"]
            ])


def get_input(data):
    sensor_id = int(data["id"])
    name = data.get("name", "").strip()
    reading = float(data["reading"])

    if sensor_id <= 0:
        raise ValueError()

    if not name or "," in name:
        raise ValueError()

    if not math.isfinite(reading) or not -50 <= reading <= 500:
        raise ValueError()

    status = "HIGH ALERT" if reading > 40 else "NORMAL"

    return {
        "id": sensor_id,
        "name": name,
        "reading": reading,
        "status": status
    }


@app.route("/")
def home():
    return render_template("index.html")


@app.route("/add", methods=["POST"])
def add():
    try:
        sensor = get_input(request.json)
        sensors = load_sensors()

        if any(s["id"] == sensor["id"] for s in sensors):
            return jsonify(message="ERROR: Sensor ID already exists!")

        sensors.append(sensor)
        save_sensors(sensors)
        return jsonify(message="Sensor added successfully!")

    except (ValueError, KeyError, TypeError):
        return jsonify(message="ERROR: Invalid sensor information!")


@app.route("/view", methods=["POST"])
def view():
    sensors = load_sensors()

    if not sensors:
        return jsonify(message="No sensors registered yet!")

    message = "\n".join(
        f'ID: {s["id"]} | Name: {s["name"]} | '
        f'Reading: {s["reading"]} | Status: {s["status"]}'
        for s in sensors
    )

    return jsonify(message=message)


@app.route("/search", methods=["POST"])
def search():
    try:
        sensor_id = int(request.json["id"])

        for s in load_sensors():
            if s["id"] == sensor_id:
                return jsonify(message=str(s))

        return jsonify(message="Sensor not found!")

    except (ValueError, KeyError, TypeError):
        return jsonify(message="Invalid Sensor ID!")


@app.route("/update", methods=["POST"])
def update():
    try:
        sensor = get_input(request.json)
        sensors = load_sensors()

        for i, s in enumerate(sensors):
            if s["id"] == sensor["id"]:
                sensors[i] = sensor
                save_sensors(sensors)
                return jsonify(message="Sensor updated successfully!")

        return jsonify(message="Sensor not found!")

    except (ValueError, KeyError, TypeError):
        return jsonify(message="ERROR: Invalid sensor information!")


@app.route("/delete", methods=["POST"])
def delete():
    try:
        sensor_id = int(request.json["id"])
        sensors = load_sensors()
        updated = [s for s in sensors if s["id"] != sensor_id]

        if len(updated) == len(sensors):
            return jsonify(message="Sensor not found!")

        save_sensors(updated)
        return jsonify(message="Sensor deleted successfully!")

    except (ValueError, KeyError, TypeError):
        return jsonify(message="Invalid Sensor ID!")


if __name__ == "__main__":
    app.run(host="127.0.0.1", port=5000, debug=True)
