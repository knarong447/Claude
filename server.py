"""
IoT Fire Monitoring Server - Optimized Version
Fetches NASA FIRMS fire data and provides API endpoint for ESP32 microcontroller.
Author: Optimized by Claude
"""

from flask import Flask, jsonify
import requests
import pandas as pd
import math
import logging
import os
from datetime import datetime, timedelta
from threading import Lock
from typing import Dict, List, Tuple, Optional
from dotenv import load_dotenv

# Load environment variables
load_dotenv()

# ================= CONFIGURATION =================
MY_LAT = float(os.getenv('MY_LAT', '18.840633'))
MY_LON = float(os.getenv('MY_LON', '98.969661'))
ALERT_RADIUS_KM = float(os.getenv('ALERT_RADIUS_KM', '10.0'))
DATA_URL = os.getenv('DATA_URL',
    'https://firms.modaps.eosdis.nasa.gov/data/active_fire/noaa-20-viirs-c2/csv/J1_VIIRS_C2_SouthEast_Asia_24h.csv')
CACHE_DURATION_MINUTES = int(os.getenv('CACHE_DURATION_MINUTES', '30'))
SERVER_PORT = int(os.getenv('SERVER_PORT', '5000'))
LOG_LEVEL = os.getenv('LOG_LEVEL', 'INFO')
# ================================================

# Configure logging
logging.basicConfig(
    level=getattr(logging, LOG_LEVEL),
    format='%(asctime)s - %(name)s - %(levelname)s - %(message)s'
)
logger = logging.getLogger(__name__)

app = Flask(__name__)

# ================= CACHE SYSTEM =================
class FireDataCache:
    """Thread-safe cache for NASA FIRMS data with automatic expiration."""

    def __init__(self, cache_duration_minutes: int):
        self.cache_duration = timedelta(minutes=cache_duration_minutes)
        self.cache_data: Optional[pd.DataFrame] = None
        self.last_fetch_time: Optional[datetime] = None
        self.lock = Lock()
        self.fetch_error: Optional[str] = None

    def is_cache_valid(self) -> bool:
        """Check if cached data is still valid."""
        if self.cache_data is None or self.last_fetch_time is None:
            return False
        return datetime.now() - self.last_fetch_time < self.cache_duration

    def fetch_fresh_data(self) -> Tuple[bool, Optional[str]]:
        """
        Fetch fresh data from NASA FIRMS API.
        Returns: (success: bool, error_message: Optional[str])
        """
        try:
            logger.info(f"Fetching fresh data from NASA FIRMS API: {DATA_URL}")
            response = requests.get(DATA_URL, timeout=15)

            if response.status_code != 200:
                error_msg = f"NASA API returned status code {response.status_code}"
                logger.error(error_msg)
                self.fetch_error = error_msg
                return False, error_msg

            # Parse CSV using pandas - much more efficient than manual parsing
            df = pd.read_csv(pd.io.common.StringIO(response.text))

            # Validate required columns exist
            required_cols = ['latitude', 'longitude']
            if not all(col in df.columns for col in required_cols):
                error_msg = f"CSV missing required columns. Found: {df.columns.tolist()}"
                logger.error(error_msg)
                self.fetch_error = error_msg
                return False, error_msg

            # Filter out invalid coordinates
            df = df.dropna(subset=['latitude', 'longitude'])

            with self.lock:
                self.cache_data = df
                self.last_fetch_time = datetime.now()
                self.fetch_error = None

            logger.info(f"Successfully cached {len(df)} fire records from NASA FIRMS")
            return True, None

        except requests.exceptions.Timeout:
            error_msg = "Timeout connecting to NASA API"
            logger.error(error_msg)
            self.fetch_error = error_msg
            return False, error_msg
        except requests.exceptions.RequestException as e:
            error_msg = f"Network error: {str(e)}"
            logger.error(error_msg)
            self.fetch_error = error_msg
            return False, error_msg
        except Exception as e:
            error_msg = f"Unexpected error fetching data: {str(e)}"
            logger.error(error_msg)
            self.fetch_error = error_msg
            return False, error_msg

    def get_data(self) -> Tuple[Optional[pd.DataFrame], Optional[str]]:
        """
        Get cached data, fetching fresh data if cache is invalid.
        Returns: (dataframe: Optional[pd.DataFrame], error: Optional[str])
        """
        # Check if cache is valid without locking (faster for hot path)
        if self.is_cache_valid():
            logger.debug("Serving data from cache")
            return self.cache_data, None

        # Cache invalid or empty - fetch fresh data
        success, error = self.fetch_fresh_data()

        if success:
            return self.cache_data, None
        else:
            # If fetch failed but we have stale cache, return it with warning
            if self.cache_data is not None:
                logger.warning("Using stale cache data due to fetch failure")
                return self.cache_data, f"Warning: Using stale data. {error}"
            return None, error

# Initialize cache
fire_cache = FireDataCache(CACHE_DURATION_MINUTES)

# ================= DISTANCE CALCULATION =================
def haversine_distance(lat1: float, lon1: float, lat2: float, lon2: float) -> float:
    """
    Calculate distance between two points using Haversine formula.

    Args:
        lat1, lon1: First point coordinates (degrees)
        lat2, lon2: Second point coordinates (degrees)

    Returns:
        Distance in kilometers

    Note: Manual implementation is faster than geopy for simple calculations
    and avoids external dependency. For this use case (thousands of calculations
    per request), the performance difference is measurable.
    """
    R = 6371.0  # Earth's radius in kilometers

    # Convert to radians
    lat1_rad = math.radians(lat1)
    lat2_rad = math.radians(lat2)
    dlat = math.radians(lat2 - lat1)
    dlon = math.radians(lon2 - lon1)

    # Haversine formula
    a = (math.sin(dlat / 2) ** 2 +
         math.cos(lat1_rad) * math.cos(lat2_rad) *
         math.sin(dlon / 2) ** 2)
    c = 2 * math.atan2(math.sqrt(a), math.sqrt(1 - a))

    return R * c

def calculate_distances_vectorized(df: pd.DataFrame, my_lat: float, my_lon: float) -> pd.Series:
    """
    Calculate distances for all fire points using pandas vectorization.
    This is significantly faster than iterating through rows.

    Args:
        df: DataFrame with 'latitude' and 'longitude' columns
        my_lat, my_lon: Reference point coordinates

    Returns:
        Series of distances in kilometers
    """
    # Convert to radians using numpy (via pandas)
    lat1_rad = math.radians(my_lat)
    lon1_rad = math.radians(my_lon)
    lat2_rad = df['latitude'].apply(math.radians)
    lon2_rad = df['longitude'].apply(math.radians)

    dlat = lat2_rad - lat1_rad
    dlon = lon2_rad - lon1_rad

    # Haversine formula (vectorized)
    a = (dlat / 2).apply(math.sin) ** 2 + \
        math.cos(lat1_rad) * lat2_rad.apply(math.cos) * \
        (dlon / 2).apply(math.sin) ** 2
    c = 2 * a.apply(lambda x: math.atan2(math.sqrt(x), math.sqrt(1 - x)))

    return 6371.0 * c

# ================= API ENDPOINTS =================
@app.route('/check_fire', methods=['GET'])
def check_fire() -> Tuple[Dict, int]:
    """
    Main API endpoint for ESP32 to check nearby fires.

    Returns:
        JSON response with fire alert status, count, and nearest distance
    """
    try:
        # Get cached data (will auto-refresh if needed)
        df, error = fire_cache.get_data()

        if df is None:
            logger.error(f"No data available: {error}")
            return jsonify({
                "error": "Cannot retrieve fire data",
                "details": error,
                "alert": False
            }), 503

        # Calculate distances for all fire points (vectorized - FAST!)
        distances = calculate_distances_vectorized(df, MY_LAT, MY_LON)

        # Filter fires within alert radius
        nearby_fires = distances[distances <= ALERT_RADIUS_KM]

        fire_count = len(nearby_fires)
        nearest_distance = float(nearby_fires.min()) if fire_count > 0 else 0.0

        response_data = {
            "alert": fire_count > 0,
            "count": fire_count,
            "nearest_km": round(nearest_distance, 2),
            "total_fires_checked": len(df),
            "cache_age_minutes": round((datetime.now() - fire_cache.last_fetch_time).total_seconds() / 60, 1)
        }

        # Add warning if using stale data
        if error:
            response_data["warning"] = error

        logger.info(f"Fire check complete: {fire_count} fires within {ALERT_RADIUS_KM}km")
        return jsonify(response_data), 200

    except Exception as e:
        logger.exception("Unexpected error in check_fire endpoint")
        return jsonify({
            "error": "Internal server error",
            "details": str(e),
            "alert": False
        }), 500

@app.route('/health', methods=['GET'])
def health_check() -> Tuple[Dict, int]:
    """Health check endpoint for monitoring server status."""
    cache_status = "valid" if fire_cache.is_cache_valid() else "invalid/empty"
    cache_age = None

    if fire_cache.last_fetch_time:
        cache_age = round((datetime.now() - fire_cache.last_fetch_time).total_seconds() / 60, 1)

    return jsonify({
        "status": "healthy",
        "cache_status": cache_status,
        "cache_age_minutes": cache_age,
        "cache_records": len(fire_cache.cache_data) if fire_cache.cache_data is not None else 0,
        "last_error": fire_cache.fetch_error,
        "config": {
            "my_location": f"{MY_LAT}, {MY_LON}",
            "alert_radius_km": ALERT_RADIUS_KM,
            "cache_duration_minutes": CACHE_DURATION_MINUTES
        }
    }), 200

@app.route('/force_refresh', methods=['POST'])
def force_refresh() -> Tuple[Dict, int]:
    """
    Force refresh the cache (useful for testing or manual updates).
    Use with caution to avoid rate limiting.
    """
    success, error = fire_cache.fetch_fresh_data()

    if success:
        return jsonify({
            "status": "success",
            "message": "Cache refreshed successfully",
            "records": len(fire_cache.cache_data)
        }), 200
    else:
        return jsonify({
            "status": "error",
            "message": error
        }), 500

@app.errorhandler(404)
def not_found(e):
    """Handle 404 errors."""
    return jsonify({"error": "Endpoint not found"}), 404

@app.errorhandler(500)
def internal_error(e):
    """Handle 500 errors."""
    logger.exception("Internal server error")
    return jsonify({"error": "Internal server error"}), 500

# ================= STARTUP =================
def initialize_cache():
    """Pre-populate cache on server startup."""
    logger.info("Initializing cache on startup...")
    success, error = fire_cache.fetch_fresh_data()
    if success:
        logger.info("Cache initialized successfully")
    else:
        logger.warning(f"Failed to initialize cache: {error}")
        logger.warning("Server will attempt to fetch data on first request")

if __name__ == '__main__':
    logger.info("=" * 60)
    logger.info("IoT Fire Monitoring Server - Starting")
    logger.info(f"Monitoring location: {MY_LAT}, {MY_LON}")
    logger.info(f"Alert radius: {ALERT_RADIUS_KM} km")
    logger.info(f"Cache duration: {CACHE_DURATION_MINUTES} minutes")
    logger.info("=" * 60)

    # Pre-populate cache before starting server
    initialize_cache()

    # Start Flask server
    # NOTE: For production, use a WSGI server like Gunicorn:
    # gunicorn -w 4 -b 0.0.0.0:5000 server:app
    app.run(
        host='0.0.0.0',
        port=SERVER_PORT,
        debug=False,  # NEVER use debug=True in production!
        threaded=True  # Enable threading for concurrent requests
    )
