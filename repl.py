import sys
import time
import serial
import serial.tools.list_ports

def find_serial_port(hw_id_string):
    """Finds a serial port matching a specific hardware ID string (e.g., 'VID:PID=CAFE:1101').

    Returns the port device path (e.g., 'COM3' or '/dev/ttyACM0'), or None if
    not found.
    """
    # Normalize the query string to uppercase to avoid case-sensitivity issues
    query = hw_id_string.upper()

    print(f"Searching for device with identifier: {query}...")
    ports = serial.tools.list_ports.comports()

    for port in ports:
        # hwid contains VID, PID, location, and serial number strings
        if port.hwid and query in port.hwid.upper():
            print(f"Found match: {port.device} ({port.description})")
            return port.device

    return None


def read_from_port(port_path, baudrate=115200):
    """Connects to the specified serial port and prints incoming messages."""
    try:
        # Adjust timeout (in seconds) based on how quickly you expect data.
        # timeout=1 means read() or readline() will return after 1 second if no data arrives.
        with serial.Serial(
            port_path, baudrate, timeout=1, rtscts=False, dsrdtr=False
        ) as ser:
            print(f"Successfully connected to {port_path} at {baudrate} baud.")
            print("Listening for messages... (Press Ctrl+C to stop)\n")

            # Flush input buffer to clear any stale data before we start reading
            ser.reset_input_buffer()

            while True:
                # Read a line of data terminated by '\n'
                if ser.in_waiting > 0:  # Only read if there is data waiting
                    line = ser.readline()

                    try:
                        # Decode bytes to a string. 'replace' handles unexpected character errors gracefully.
                        decoded_line = (
                            line.decode("utf-8", errors="replace").strip()
                        )
                        print(f"Received: {decoded_line}")
                    except Exception as e:
                        print(f"Decoding error: {e} | Raw data: {line}")

                # Tiny sleep to prevent 100% CPU usage in the while loop
                time.sleep(0.01)

    except serial.SerialException as e:
        print(f"Serial error: {e}", file=sys.stderr)
    except KeyboardInterrupt:
        print("\nStopping connection. Goodbye!")


if __name__ == "__main__":
    # 1. Search for the port using your hardware ID string
    target_hwid = "USB VID:PID=CAFE:1101"
    portinfo = find_serial_port(target_hwid)

    # 2. If found, connect and read. Otherwise, exit.
    if portinfo:
        # Standard default baudrate is often 9600 or 115200 depending on your device
        read_from_port(portinfo, baudrate=115200)
    else:
        print(
            f"Error: Device with hardware ID '{target_hwid}' was not found."
        )
        print("Available devices were:")
        for p in serial.tools.list_ports.comports():
            print(f" - {p.device}: {p.hwid} ({p.description})")
