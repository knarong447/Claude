from flask import Flask, jsonify
import requests
import math
import csv
import io
from datetime import datetime

app = Flask(__name__)

# ================= CONFIG =================
MY_LAT = 18.840633
MY_LON = 98.969661
ALERT_RADIUS_KM = 10.0
DATA_URL = "https://firms.modaps.eosdis.nasa.gov/data/active_fire/noaa-20-viirs-c2/csv/J1_VIIRS_C2_SouthEast_Asia_24h.csv"
# ==========================================

# ================= STATE STORAGE =================
# Store previous fire state as a set of unique fire identifiers
previous_fire_ids = set()
previous_fire_count = 0
previous_nearest_dist = 0
# =================================================

def calculate_distance(lat1, lon1, lat2, lon2):
    """Calculate distance between two coordinates using Haversine formula"""
    R = 6371.0
    dlat = math.radians(lat2 - lat1)
    dlon = math.radians(lon2 - lon1)
    a = (math.sin(dlat / 2) * math.sin(dlat / 2) +
         math.cos(math.radians(lat1)) * math.cos(math.radians(lat2)) *
         math.sin(dlon / 2) * math.sin(dlon / 2))
    c = 2 * math.atan2(math.sqrt(a), math.sqrt(1 - a))
    return R * c

def create_fire_id(latitude, longitude, acq_time):
    """
    Create a unique identifier for each fire event.
    Combines lat, lon, and acquisition time to identify unique fire instances.

    Example: "18.8406_98.9697_0245" for a fire at those coords detected at 02:45
    """
    # Round coordinates to 4 decimal places (~11 meters precision)
    # This groups very close fires together as the same event
    lat_rounded = round(latitude, 4)
    lon_rounded = round(longitude, 4)
    return f"{lat_rounded}_{lon_rounded}_{acq_time}"

@app.route('/')
def home():
    return "NASA Fire Monitor API is Running! - State Change Detection Enabled"

@app.route('/check_fire', methods=['GET'])
def check_fire():
    global previous_fire_ids, previous_fire_count, previous_nearest_dist

    print(f"[{datetime.now().strftime('%Y-%m-%d %H:%M:%S')}] ESP32 requesting data...")

    try:
        # Fetch data from NASA FIRMS
        response = requests.get(DATA_URL, timeout=10)
        if response.status_code != 200:
            return jsonify({"error": "Cannot connect to NASA"}), 500

        file_content = response.content.decode('utf-8')
        csv_reader = csv.DictReader(io.StringIO(file_content))

        # Store current fires
        current_fire_ids = set()
        fire_count = 0
        nearest_dist = 9999.0

        # Process each fire in the CSV
        for row in csv_reader:
            try:
                f_lat = float(row['latitude'])
                f_lon = float(row['longitude'])
                acq_time = row.get('acq_time', '0000')  # e.g., "0245" for 02:45

                dist = calculate_distance(MY_LAT, MY_LON, f_lat, f_lon)

                # Check if fire is within alert radius
                if dist <= ALERT_RADIUS_KM:
                    fire_count += 1

                    # Create unique identifier for this fire
                    fire_id = create_fire_id(f_lat, f_lon, acq_time)
                    current_fire_ids.add(fire_id)

                    # Track nearest fire
                    if dist < nearest_dist:
                        nearest_dist = dist

            except (ValueError, KeyError) as e:
                # Skip malformed rows
                continue

        # ================= STATE CHANGE DETECTION =================
        status = determine_status(current_fire_ids, fire_count)

        # Log the detection
        print(f"  Status: {status}")
        print(f"  Current fires: {fire_count}")
        print(f"  Previous fires: {previous_fire_count}")
        print(f"  New fire IDs: {current_fire_ids - previous_fire_ids}")
        print(f"  Removed fire IDs: {previous_fire_ids - current_fire_ids}")

        # Update global state for next comparison
        previous_fire_ids = current_fire_ids.copy()
        previous_fire_count = fire_count
        previous_nearest_dist = nearest_dist if fire_count > 0 else 0
        # ==========================================================

        # Prepare response
        result = {
            "status": status,
            "alert": fire_count > 0,  # Backward compatibility
            "count": fire_count,
            "nearest_km": round(nearest_dist, 2) if fire_count > 0 else 0,
            "timestamp": datetime.now().isoformat()
        }

        return jsonify(result)

    except Exception as e:
        print(f"  Error: {str(e)}")
        return jsonify({"error": str(e)}), 500

def determine_status(current_fire_ids, fire_count):
    """
    Determine fire status based on comparison with previous state.

    Returns:
        - "NEW_ALERT": New fire(s) detected OR fire count increased
        - "ONGOING": Same fires as before (no change)
        - "SAFE": No fires detected
    """
    global previous_fire_ids, previous_fire_count

    # Case 1: No fires detected
    if fire_count == 0:
        return "SAFE"

    # Case 2: First run (no previous data) or fires appeared after being safe
    if len(previous_fire_ids) == 0:
        return "NEW_ALERT"

    # Case 3: Check for new fires
    new_fires = current_fire_ids - previous_fire_ids

    if len(new_fires) > 0:
        # New fire event(s) detected
        return "NEW_ALERT"

    # Case 4: Check if fire count increased (might be same location but more intense)
    if fire_count > previous_fire_count:
        return "NEW_ALERT"

    # Case 5: Same fires, no new additions
    # (current_fire_ids is subset of or equal to previous_fire_ids)
    return "ONGOING"

@app.route('/reset_state', methods=['POST'])
def reset_state():
    """
    Manual reset endpoint for testing or manual intervention.
    Clears the previous fire state.
    """
    global previous_fire_ids, previous_fire_count, previous_nearest_dist

    previous_fire_ids = set()
    previous_fire_count = 0
    previous_nearest_dist = 0

    print(f"[{datetime.now().strftime('%Y-%m-%d %H:%M:%S')}] State manually reset")
    return jsonify({"message": "State reset successful"})

@app.route('/state', methods=['GET'])
def get_state():
    """
    Debug endpoint to view current state.
    """
    return jsonify({
        "previous_fire_count": previous_fire_count,
        "previous_fire_ids": list(previous_fire_ids),
        "previous_nearest_km": round(previous_nearest_dist, 2)
    })

if __name__ == '__main__':
    app.run(host='0.0.0.0', port=5000, debug=True)
