
import serial
import threading
import time

BLUETOOTH_PORT = "COM4"
BAUD_RATE = 115200

VALID_COMMANDS = {
    "FORWARD",
    "BACKWARD",
    "LEFT",
    "RIGHT",
    "STOP"
}

HEARTBEAT_INTERVAL = 0.25

current_command = "STOP"
running = True

# Protect serial writes from different threads
serial_lock = threading.Lock()


def send_command(esp32, command):
    message = (command + "\n").encode()

    with serial_lock:
        esp32.write(message)


def heartbeat_loop(esp32):
    global running

    while running:
        try:
            with serial_lock:
                if current_command != "STOP":
                    esp32.write(b"HB\n")

        except serial.SerialException as error:
            print("\nBluetooth communication lost:", error)
            running = False
            break

        time.sleep(HEARTBEAT_INTERVAL)


try:
    with serial.Serial(
        BLUETOOTH_PORT,
        BAUD_RATE,
        timeout=2,
        write_timeout=2
    ) as esp32:

        print("Connected to ferry ESP32!")
        print("Available commands:")
        print("FORWARD, BACKWARD, LEFT, RIGHT, STOP")
        print("Type EXIT to disconnect.\n")

        # Start heartbeat thread
        heartbeat_thread = threading.Thread(
            target=heartbeat_loop,
            args=(esp32,),
            daemon=True
        )

        heartbeat_thread.start()

        while running:
            command = input("Enter command: ").strip().upper()

            if command == "EXIT":
                current_command = "STOP"
                send_command(esp32, "STOP")
                break

            if command not in VALID_COMMANDS:
                print("Invalid command")
                continue

            # Pause heartbeats until command is sent
            current_command = "STOP"

            send_command(esp32, command)

            # Wait for acknowledgment
            response = esp32.readline().decode(
                errors="replace"
            ).strip()

            print("ESP32:", response)

            # Only activate the heartbeat after an
            # acknowledgment of the requested command.
            if response == f"ACK: {command}":
                current_command = command
            else:
                current_command = "STOP"
                print("Command not confirmed; remaining stopped.")
                try:
                    send_command(esp32, "STOP")
                except serial.SerialException:
                    pass

        running = False
        heartbeat_thread.join(timeout=1)

except (serial.SerialException, OSError) as error:
    running = False
    print("Bluetooth connection error:", error)

except KeyboardInterrupt:
    running = False
    current_command = "STOP"
    print("\nController interrupted.")
