import serial
import time

port = 'COM7'  # Update this if needed
baud_rate = 115200
log_file = "ble_devices_log.txt"

def main():
    with serial.Serial(port, baud_rate, timeout=1) as ser, open(log_file, "a") as log:
        print("=== BLE Device Monitor ===")
        while True:
            try:
                line = ser.readline().decode('utf-8', errors='ignore').strip()
                if not line:
                    continue

                if line.startswith("DEVICE"):
                    parts = line.split(',')
                    if len(parts) == 3:
                        _, mac, rssi = parts
                        print(f"{mac} - RSSI: {rssi}")
                        log.write(f"{mac}\t{rssi}\n")

                elif line.startswith("END"):
                    print("--- End of Scan Round ---\n")
                    log.write("\n")

            except KeyboardInterrupt:
                print("\nExiting BLE monitor.")
                break

if __name__ == "__main__":
    main()
