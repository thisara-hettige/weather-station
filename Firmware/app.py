from flask import Flask, render_template, jsonify
import json
from influxdb_client import InfluxDBClient
# Import necessary components from predictor.py (or define them here)
from predictor import client, org, DATA_BUCKET, PREDICTION_BUCKET, query_api

app = Flask(__name__)

# --- Air Quality Thresholds (Adjust these values based on your sensor calibration) ---
# Assuming MQ7 measures CO/LPG and MQ2 measures Smoke/LPG
MQ7_POOR_THRESHOLD = 500  # PPM
MQ7_CRITICAL_THRESHOLD = 1000 # PPM
MQ2_POOR_THRESHOLD = 700  # ADC Value (assuming higher means more gas/smoke)
MQ2_CRITICAL_THRESHOLD = 800 # ADC Value
# ---------------------------------------------------------------------------------

def fetch_current_data():
    """Fetches the latest reading for all sensors and calculates combined air quality."""
    current_data = {}
    
    # Query Flux for the last known value of each measurement
    measurements = ["temperature", "pressure", "altitude", "humidity", "mq7", "mq2", "rain_status", "uv_index"]
    
    for meas in measurements:
        flux_query = f'''
        from(bucket: "{DATA_BUCKET}")
          |> range(start: -1h)
          |> filter(fn: (r) => r["_measurement"] == "{meas}")
          |> last()
          |> yield(name: "last_value")
        '''
        tables = query_api.query(query=flux_query, org=org)
        for table in tables:
            for record in table.records:
                value = record.get_value()
                # Map values to keys
                if meas == "temperature": current_data['T'] = round(value, 1)
                elif meas == "humidity": current_data['H'] = round(value, 1)
                elif meas == "pressure": current_data['P'] = round(value, 1)
                elif meas == "altitude": current_data['A'] = round(value, 1)
                elif meas == "rain_status": current_data['Rain'] = value
                elif meas == "uv_index": current_data['UVI'] = round(value, 0)
                elif meas == "mq7": current_data['MQ7'] = round(value, 0) # LPG/CO in PPM
                elif meas == "mq2": current_data['MQ2'] = round(value, 0) # Smoke/LPG in ADC

    # Convert Rain status to a better display
    current_data['Rain'] = "Rain Detected" if 'Rain' in current_data and "Detected" in current_data['Rain'] else "No Rain"
    
    # --- NEW: Calculate Combined Air Quality Status ---
    mq7_val = current_data.get('MQ7', 0)
    mq2_val = current_data.get('MQ2', 0)
    
    air_quality_status = "Good"
    status_class = "good"
    
    # Check for Critical Status
    if mq7_val > MQ7_CRITICAL_THRESHOLD or mq2_val > MQ2_CRITICAL_THRESHOLD:
        air_quality_status = "Critical"
        status_class = "critical"
    # Check for Poor Status
    elif mq7_val > MQ7_POOR_THRESHOLD or mq2_val > MQ2_POOR_THRESHOLD:
        air_quality_status = "Poor"
        status_class = "poor"
        
    current_data['air_quality_status'] = air_quality_status
    current_data['air_quality_class'] = status_class # Used for styling in HTML
    
    return current_data
    
def fetch_chart_data():
    """Fetches historical and prediction data for the chart."""
    
    # 1. Historical Data (last 24 hours, hourly average)
    hist_query = f'''
    from(bucket: "{DATA_BUCKET}")
      |> range(start: -24h)
      |> filter(fn: (r) => r["_measurement"] == "temperature")
      |> filter(fn: (r) => r["_field"] == "value")
      |> aggregateWindow(every: 1h, fn: mean, createEmpty: false)
      |> yield(name: "mean_temp")
    '''
    
    # 2. Prediction Data (the forecast)
    pred_query = f'''
    from(bucket: "{PREDICTION_BUCKET}")
      |> range(start: -5m)
      |> filter(fn: (r) => r["_measurement"] == "forecast")
      |> filter(fn: (r) => r["sensor"] == "temperature")
      |> yield(name: "prediction")
    '''
    
    # Combine results for chart rendering
    datasets = {
        'Historical': {'times': [], 'values': [], 'color': 'rgba(75, 192, 192, 1)'},
        'Prediction': {'times': [], 'values': [], 'color': 'rgba(255, 99, 132, 1)'}
    }
    
    # Fetch Historical Data
    tables = query_api.query(query=hist_query, org=org)
    for table in tables:
        for record in table.records:
            datasets['Historical']['times'].append(record.get_time().isoformat())
            datasets['Historical']['values'].append(round(record.get_value(), 1))

    # Fetch Prediction Data
    tables = query_api.query(query=pred_query, org=org)
    for table in tables:
        for record in table.records:
            datasets['Prediction']['times'].append(record.get_time().isoformat())
            # Use 'predicted_value' field from the predictor script
            datasets['Prediction']['values'].append(round(record.get_value(), 1)) 

    return datasets

@app.route('/')
def index():
    """Main dashboard view."""
    current_data = fetch_current_data()
    chart_data = fetch_chart_data()
    
    return render_template('index.html', 
                            current_data=current_data, 
                            chart_data=json.dumps(chart_data))

# --- NEW ROUTE FOR DETAILED AIR QUALITY VIEW ---
@app.route('/air_quality_details')
def air_quality_details():
    """Detailed view for MQ7 (CO/LPG) and MQ2 (Smoke/LPG) sensors."""
    current_data = fetch_current_data()
    # Fetch 24h historical data for MQ7 and MQ2 for charts on the detail page
    mq_chart_data = fetch_mq_chart_data() 
    
    return render_template('air_quality_details.html',
                           current_data=current_data,
                           mq_chart_data=json.dumps(mq_chart_data))

def fetch_mq_chart_data():
    """Fetches 24-hour historical data for MQ7 and MQ2."""
    mq_query = f'''
    from(bucket: "{DATA_BUCKET}")
      |> range(start: -24h)
      |> filter(fn: (r) => r["_measurement"] == "mq7" or r["_measurement"] == "mq2")
      |> filter(fn: (r) => r["_field"] == "value")
      |> aggregateWindow(every: 1h, fn: mean, createEmpty: false)
      |> yield(name: "hourly_gas")
    '''
    
    datasets = {
        'MQ7': {'times': [], 'values': [], 'color': 'rgba(255, 165, 0, 1)'},
        'MQ2': {'times': [], 'values': [], 'color': 'rgba(100, 100, 100, 1)'}
    }
    
    tables = query_api.query(query=mq_query, org=org)
    for table in tables:
        for record in table.records:
            measurement = record["_measurement"].upper()
            datasets[measurement]['times'].append(record.get_time().isoformat())
            datasets[measurement]['values'].append(round(record.get_value(), 0))
            
    return datasets


@app.route('/api/data')
def api_data():
    """Endpoint for AJAX calls to refresh data without reloading the page."""
    return jsonify(fetch_current_data())

if __name__ == '__main__':
    # Run the Flask app on the Raspberry Pi's network. Accessible at http://<RPi_IP_Address>:5000/
    app.run(debug=True, host='0.0.0.0', port=5000)
