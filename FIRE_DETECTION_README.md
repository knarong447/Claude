# IoT Fire Detection System - State Change Detection

## Overview

This refactored Flask API implements **State Change Detection** for real-time satellite fire monitoring. It prevents continuous alarm triggering by comparing current fire data with previous checks.

## How State Change Detection Works

### Core Concept

The system maintains a **global state** of previously detected fires and compares each new request against this state to determine if fires are:
- **New** (trigger alarm)
- **Ongoing** (same fires, no alarm)
- **Safe** (no fires)

### Fire Identification

Each fire is uniquely identified using:
```
latitude (4 decimals) + longitude (4 decimals) + acquisition_time
```

**Example Fire ID**: `18.8406_98.9697_0245`
- Latitude: 18.8406
- Longitude: 98.9697
- Detected at: 02:45 UTC

**Why this works:**
- 4 decimal precision ≈ 11 meters, groups nearby fire pixels as same event
- Acquisition time distinguishes different fire events at the same location

### State Comparison Logic

The `determine_status()` function implements this logic:

```
┌─────────────────────────────────────┐
│  Current Request Fires              │
│  {fire_id_1, fire_id_2, fire_id_3}  │
└─────────────────────────────────────┘
            ↓
         Compare
            ↓
┌─────────────────────────────────────┐
│  Previous Request Fires             │
│  {fire_id_1, fire_id_2}             │
└─────────────────────────────────────┘
            ↓
    ┌───────┴───────┐
    ↓               ↓
NEW FIRE         SAME FIRE
fire_id_3       fire_id_1, fire_id_2
    ↓               ↓
NEW_ALERT       ONGOING
```

### Status Determination

| Scenario | Status | ESP32 Action |
|----------|--------|--------------|
| No fires detected | `SAFE` | No alarm, no light |
| New fire(s) appear | `NEW_ALERT` | **Ring alarm** + show light |
| Fire count increased | `NEW_ALERT` | **Ring alarm** + show light |
| Same fires as before | `ONGOING` | Show light only (no alarm) |

### Decision Tree

```
Fire count = 0?
    ↓ YES → Return "SAFE"
    ↓ NO
Previous state empty?
    ↓ YES → Return "NEW_ALERT" (first detection)
    ↓ NO
New fire IDs detected?
    ↓ YES → Return "NEW_ALERT"
    ↓ NO
Fire count increased?
    ↓ YES → Return "NEW_ALERT"
    ↓ NO
    → Return "ONGOING"
```

## API Response Format

### `/check_fire` Response

```json
{
  "status": "NEW_ALERT",
  "alert": true,
  "count": 3,
  "nearest_km": 4.52,
  "timestamp": "2025-12-12T10:30:45.123456"
}
```

**Fields:**
- `status`: `"NEW_ALERT"` | `"ONGOING"` | `"SAFE"`
- `alert`: Boolean (backward compatibility)
- `count`: Number of fires within radius
- `nearest_km`: Distance to nearest fire
- `timestamp`: Detection time (ISO 8601)

## Additional Endpoints

### Debug State: `GET /state`
View current stored state:
```json
{
  "previous_fire_count": 2,
  "previous_fire_ids": ["18.8406_98.9697_0245", "18.8500_98.9800_0248"],
  "previous_nearest_km": 4.52
}
```

### Reset State: `POST /reset_state`
Manually clear state (for testing):
```json
{
  "message": "State reset successful"
}
```

## ESP32 Integration Example

```cpp
// Parse JSON response
String status = doc["status"];

if (status == "NEW_ALERT") {
    // NEW FIRE DETECTED!
    digitalWrite(LED_PIN, HIGH);
    ringAlarm();  // Ring alarm
}
else if (status == "ONGOING") {
    // Same fire, already alerted
    digitalWrite(LED_PIN, HIGH);
    // NO alarm ring
}
else if (status == "SAFE") {
    // No fires
    digitalWrite(LED_PIN, LOW);
}
```

## Example Scenarios

### Scenario 1: First Fire Detection
```
Request 1:
  Current fires: {fire_A, fire_B}
  Previous fires: {}
  Result: NEW_ALERT ✅ (ESP32 rings alarm)

Request 2 (15 sec later):
  Current fires: {fire_A, fire_B}
  Previous fires: {fire_A, fire_B}
  Result: ONGOING ⚠️ (ESP32 shows light, no alarm)

Request 3 (15 sec later):
  Current fires: {fire_A, fire_B}
  Previous fires: {fire_A, fire_B}
  Result: ONGOING ⚠️ (ESP32 shows light, no alarm)
```

### Scenario 2: New Fire While Monitoring
```
Request 10:
  Current fires: {fire_A, fire_B}
  Previous fires: {fire_A, fire_B}
  Result: ONGOING ⚠️

Request 11:
  Current fires: {fire_A, fire_B, fire_C}  ← NEW FIRE!
  Previous fires: {fire_A, fire_B}
  Result: NEW_ALERT ✅ (ESP32 rings alarm again)
```

### Scenario 3: Fire Extinguished
```
Request 20:
  Current fires: {fire_A}
  Previous fires: {fire_A, fire_B}
  Result: ONGOING ⚠️ (fire_B gone, but fire_A still present)

Request 21:
  Current fires: {}
  Previous fires: {fire_A}
  Result: SAFE ✅ (ESP32 turns off light)
```

## Key Improvements Over Original Code

| Feature | Original | Refactored |
|---------|----------|------------|
| State tracking | ❌ None | ✅ Global state |
| Alarm behavior | Continuous | Single trigger per new event |
| Fire identification | ❌ Count only | ✅ Unique IDs (lat+lon+time) |
| Status types | Boolean | 3 states (NEW/ONGOING/SAFE) |
| Debug endpoints | ❌ None | ✅ /state and /reset_state |
| Logging | Minimal | Detailed with timestamps |

## Technical Details

### Global Variables
```python
previous_fire_ids = set()        # Set of fire identifiers
previous_fire_count = 0          # Count from last check
previous_nearest_dist = 0        # Nearest distance from last check
```

### Thread Safety Note
⚠️ **Important**: This implementation uses global variables which are **NOT thread-safe** for production with multiple workers.

For production deployment:
- Use Redis for state storage
- Or use Flask session storage
- Or run with single worker: `gunicorn -w 1 server:app`

### Fire ID Precision
- Coordinates rounded to 4 decimals ≈ 11 meters
- Groups satellite pixels from same fire event
- Prevents duplicate alerts for same fire

## Testing

### Manual Testing with cURL

```bash
# Check fire status
curl http://localhost:5000/check_fire

# View current state
curl http://localhost:5000/state

# Reset state
curl -X POST http://localhost:5000/reset_state
```

## Installation

```bash
pip install flask requests
python server.py
```

Server runs on: `http://0.0.0.0:5000`

## Configuration

Edit these constants in `server.py`:

```python
MY_LAT = 18.840633           # Your latitude
MY_LON = 98.969661           # Your longitude
ALERT_RADIUS_KM = 10.0       # Alert radius in km
DATA_URL = "..."             # NASA FIRMS data URL
```

## License

This code is provided as-is for IoT fire detection systems.
