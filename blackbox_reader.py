"""
EDR Telemetry Extraction and Visualization Tool.

Establishes a serial connection with the STM32 EDR hardware, 
transmits a dump request, parses the incoming CSV payload, 
and generates a time-relative matplotlib visualization of the crash event.
"""

import serial
import matplotlib.pyplot as plt
import time

# --- Configuration ---
COM_PORT = 'COM3'
BAUD_RATE = 115200
TOTAL_SAMPLES = 50

def main():
    """
    Main execution routine for telemetry extraction and rendering.
    """
    print(f"[INFO] Initializing serial connection on {COM_PORT} at {BAUD_RATE} baud...")
    
    try:
        ser = serial.Serial(COM_PORT, BAUD_RATE, timeout=3)
        time.sleep(1)
    except serial.SerialException:
        print(f"[ERROR] Failed to open {COM_PORT}. Verify the port is not locked by another process.")
        return

    print("[INFO] Transmitting telemetry dump request...")
    ser.write(b'D')

    raw_data = ser.readlines()
    ser.close()

    if not raw_data:
        print("[ERROR] Timeout: No telemetry received. Verify EDR trigger state and serial pipeline.")
        return

    x_data, y_data, z_data = [], [], []
    
    # Generate time axis from -250ms to +240ms (10ms steps based on 100Hz ODR)
    time_axis = [ (i - 25) * 10 for i in range(TOTAL_SAMPLES) ]

    print("[INFO] Parsing serial payload...")
    for line in raw_data:
        try:
            decoded_line = line.decode('utf-8').strip()
            
            # Skip CSV headers and empty frames
            if decoded_line == "X,Y,Z" or not decoded_line:
                continue
                
            x, y, z = map(int, decoded_line.split(','))
            x_data.append(x)
            y_data.append(y)
            z_data.append(z)
        except ValueError:
            # Drop malformed bytes caused by UART framing errors
            continue

    if len(x_data) != TOTAL_SAMPLES:
        print(f"[WARN] Payload size mismatch. Expected {TOTAL_SAMPLES} samples, received {len(x_data)}.")

    print("[INFO] Rendering telemetry visualization...")
    plt.figure(figsize=(10, 6))
    
    plt.plot(time_axis, x_data, label='X-Axis', color='blue', linewidth=2)
    plt.plot(time_axis, y_data, label='Y-Axis', color='red', linewidth=2)
    plt.plot(time_axis, z_data, label='Z-Axis', color='green', linewidth=2)

    plt.axvline(x=0, color='black', linestyle='--', label='Impact Trigger (t=0)')
    
    plt.title('EDR Crash Telemetry', fontsize=14, fontweight='bold')
    plt.xlabel('Time Relative to Impact (milliseconds)', fontsize=12)
    plt.ylabel('Raw Acceleration (4mg/LSB)', fontsize=12)
    plt.grid(True, linestyle=':', alpha=0.7)
    plt.legend(loc='upper right')
    
    plt.axvspan(-250, 0, color='gray', alpha=0.1, label='Pre-Crash Buffer')
    plt.axvspan(0, 250, color='red', alpha=0.05, label='Post-Crash Log')

    plt.tight_layout()
    plt.show()

if __name__ == '__main__':
    main()