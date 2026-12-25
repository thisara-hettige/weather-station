import serial
import time
import os
from influxdb_client import InfluxDBClient, Point, WritePrecision
from influxdb_client.client.write_api import SYNCHRONOUS


token = os.environ.get("INFLUX_TOKEN", "tU42t5dKK-btDaZIipQZh7br2qB2TwHKpKyo4l0xUfODnuk_GX1TYSOJ5lbbqSNgzM7__J2OCscIrqzhovesWQ==")
org = os.environ.get("INFLUX_ORG", "project_entc")
bucket = os.environ.get("INFLUX_BUCKET", "database")
url = os.environ.get("INFLUX_URL", "http://192.168.112.85:8086") # Replace with your actual InfluxDB server URL

client = InfluxDBClient(url=url, token=token, org=org)
write_api = client.write_api(write_options=SYNCHRONOUS)

# Change '/dev/ttyUSB0' to your Arduino's serial port (e.g., 'COM3' on Windows)
SERIAL_PORT = '/dev/ttyUSB0'
BAUD_RATE = 9600

try:
    ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=5)
    print(f"Connected to serial port: {SERIAL_PORT}")
    time.sleep(2)  # wait for Arduino to reset
except serial.SerialException as e:
    print(f"Error opening serial port {SERIAL_PORT}: {e}")
    print("Please check the port name and ensure the Arduino is connected.")
    exit()

def parse_data(line):
    data = {}
    try:
        line = line.strip()
        parts = line.split(',')
        
        for part in parts:
            if ':' in part:
                key, value = part.split(':', 1)
                data[key.strip()] = value.strip()
    except Exception as e:
        print(f"Error parsing line '{line}': {e}")
    return data

def write_to_influx(data):
    """Writes the parsed sensor data to InfluxDB."""
    try:
        # Temperature (T)
        if 'T' in data:
            write_api.write(bucket, org,
                Point("temperature").field("value", float(data['T'])).time(time.time_ns(), WritePrecision.NS))

        # Humidity (H) 
        if 'H' in data:
            write_api.write(bucket, org,
                Point("humidity").field("value", float(data['H'])).time(time.time_ns(), WritePrecision.NS))

        # Pressure (P) 
        if 'P' in data:
            write_api.write(bucket, org,
                Point("pressure").field("value", float(data['P'])).time(time.time_ns(), WritePrecision.NS))

        # Altitude (A) 
        if 'A' in data:
            write_api.write(bucket, org,
                Point("altitude").field("value", float(data['A'])).time(time.time_ns(), WritePrecision.NS))

        # UV Index (UVI) 
        if 'UVI' in data:
            write_api.write(bucket, org,
                Point("uv_index").field("value", float(data['UVI'])).time(time.time_ns(), WritePrecision.NS))

        # MQ2 Gas Sensor (ADC Value) 
        if 'MQ2' in data:
            write_api.write(bucket, org,
                Point("mq2").field("value", float(data['MQ2'])).time(time.time_ns(), WritePrecision.NS))

        # MQ7 Gas Sensor (PPM)
        if 'MQ7' in data:
            write_api.write(bucket, org,
                Point("mq7").field("value", float(data['MQ7'])).time(time.time_ns(), WritePrecision.NS))
        
        # 'Rain' is stored as a string field
        if 'Rain' in data:
            write_api.write(bucket, org,
                Point("rain_status").field("status", data['Rain']).time(time.time_ns(), WritePrecision.NS)) # Use 'status' as field key for string

        print(f"Data successfully written t: {data}")

    except Exception as e:
        print(f"Error writing : {e}")


while True:
    try:
        line = ser.readline().decode('utf-8')
        
        if line:
            data = parse_data(line)
            if data:
                write_to_influx(data)

    except serial.SerialTimeoutException:
        print("Serial read timeout.")
    except serial.SerialException as e:
        print(f"Fatal Serial Error: {e}")
        time.sleep(5)
        # Attempt to reconnect
        try:
            ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=5)
            print("Successfully reconnected to serial port.")
            time.sleep(2)
        except:
            print("Reconnection failed. Retrying in 5 seconds...")
    except KeyboardInterrupt:
        print("\nExiting program.")
        break
    except Exception as e:
        print(f"An unexpected error occurred: {e}")
        time.sleep(1)

ser.close()
client.close()
