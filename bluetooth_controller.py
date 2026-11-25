
import serial

# Replace COM7 with your actual Bluetooth COM port
BLUETOOTH_PORT = "COM4"
BAUD_RATE = 115200

VALID_COMMANDS = {
    "FORWARD",
    "BACKWARD",
    "LEFT",
    "RIGHT",
    "STOP"
}

try:
    with serial.Serial(
        BLUETOOTH_PORT,
        BAUD_RATE,
        timeout=2,
        write_timeout=2
    ) as esp32:

        print("Connected to ferry ESP32!")
        print("Commands: FORWARD, BACKWARD, LEFT, RIGHT, STOP")
        print("Type EXIT to disconnect.\n")

        while True:
            command = input("Enter command: ").strip().upper()

            if command == "EXIT":
                esp32.write(b"STOP\n")
                break

            if command not in VALID_COMMANDS:
                print("Invalid command.")
                continue

            # Send command to ESP32
            esp32.write((command + "\n").encode())

            # Read ESP32 acknowledgment
            response = esp32.readline().decode(
                errors="replace"
            ).strip()

            print("ESP32:", response)

except serial.SerialException as error:
    print("Bluetooth connection error:", error)
