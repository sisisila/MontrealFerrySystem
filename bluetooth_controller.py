
import time
import pygame
import serial

BLUETOOTH_PORT = "COM4"
BAUD_RATE = 115200
HEARTBEAT_INTERVAL = 0.25

WIDTH, HEIGHT = 520, 520

BG = (25, 30, 42)
BUTTON = (54, 69, 88)
ACTIVE = (69, 160, 125)
WHITE = (255, 255, 255)
GRAY = (180, 190, 205)
RED = (190, 55, 65)
GREEN = (100, 230, 170)

KEY_COMMANDS = {
    pygame.K_UP: "FORWARD",
    pygame.K_DOWN: "BACKWARD",
    pygame.K_LEFT: "LEFT",
    pygame.K_RIGHT: "RIGHT",
}

# Rectangles are x, y, width, height
BUTTONS = {
    "FORWARD": pygame.Rect(225, 210, 70, 65),
    "BACKWARD": pygame.Rect(225, 370, 70, 65),
    "LEFT": pygame.Rect(135, 290, 70, 65),
    "RIGHT": pygame.Rect(315, 290, 70, 65),
    "STOP": pygame.Rect(220, 295, 80, 55),
}

SYMBOLS = {
    "FORWARD": "↑",
    "BACKWARD": "↓",
    "LEFT": "←",
    "RIGHT": "→",
    "STOP": "■",
}


def send_command(esp32, command):
    esp32.write((command + "\n").encode())


def get_mouse_command():
    if not pygame.mouse.get_pressed()[0]:
        return None

    pos = pygame.mouse.get_pos()

    for command, rect in BUTTONS.items():
        if rect.collidepoint(pos):
            return command

    return None


def draw_controller(screen, title_font, font, small_font,
                    current_command, connected):

    screen.fill(BG)

    title = title_font.render(
        "Montreal Ferry Controller", True, WHITE
    )
    screen.blit(title, title.get_rect(center=(260, 45)))

    connection_text = (
        "Bluetooth connected" if connected
        else "Disconnected"
    )
    connection = small_font.render(
        connection_text, True, GREEN if connected else RED
    )
    screen.blit(
        connection,
        connection.get_rect(center=(260, 85))
    )

    # Status display
    status_rect = pygame.Rect(85, 110, 350, 70)
    pygame.draw.rect(
        screen, (38, 51, 67),
        status_rect, border_radius=12
    )

    status = font.render(
        f"Movement: {current_command}", True, GREEN
    )
    screen.blit(
        status,
        status.get_rect(center=status_rect.center)
    )

    # Directional buttons
    for command, rect in BUTTONS.items():

        if command == "STOP":
            color = RED
        elif command == current_command:
            color = ACTIVE
        else:
            color = BUTTON

        pygame.draw.rect(
            screen, color, rect, border_radius=12
        )

        symbol = font.render(
            SYMBOLS[command], True, WHITE
        )
        screen.blit(
            symbol,
            symbol.get_rect(center=rect.center)
        )

    instructions = small_font.render(
        "Hold arrows or click buttons | SPACE: Stop",
        True, GRAY
    )

    screen.blit(
        instructions,
        instructions.get_rect(center=(260, 470))
    )

    pygame.display.flip()


def main():
    pygame.init()

    screen = pygame.display.set_mode((WIDTH, HEIGHT))
    pygame.display.set_caption("Montreal Ferry Controller")

    title_font = pygame.font.SysFont("arial", 27, bold=True)
    font = pygame.font.SysFont("segoeuisymbol", 28, bold=True)
    small_font = pygame.font.SysFont("arial", 17)
    clock = pygame.time.Clock()

    pressed_keys = set()
    current_command = "STOP"
    last_heartbeat = time.monotonic()
    emergency_stop = False

    esp32 = None
    running = True

    try:
        esp32 = serial.Serial(
            BLUETOOTH_PORT,
            BAUD_RATE,
            timeout=0,
            write_timeout=0.25,
        )

        print("Connected to ferry ESP32!")
        send_command(esp32, "STOP")

        while running:

            for event in pygame.event.get():

                if event.type == pygame.QUIT:
                    running = False

                elif event.type == pygame.KEYDOWN:
                    if event.key == pygame.K_ESCAPE:
                        running = False
                    elif event.key in KEY_COMMANDS:
                        pressed_keys.add(event.key)

                elif event.type == pygame.KEYUP:
                    pressed_keys.discard(event.key)

                elif event.type == pygame.WINDOWFOCUSLOST:
                    pressed_keys.clear()

            if not running:
                break

            if not pygame.key.get_focused():
                pressed_keys.clear()

            keys = pygame.key.get_pressed()

            # STOP overrides movement while held
            emergency_stop = keys[pygame.K_SPACE]

            mouse_command = get_mouse_command()

            if emergency_stop or mouse_command == "STOP":
                new_command = "STOP"

            elif mouse_command is not None:
                new_command = mouse_command

            elif len(pressed_keys) == 1:
                key = next(iter(pressed_keys))
                new_command = KEY_COMMANDS[key]

            else:
                new_command = "STOP"

            if new_command != current_command:
                send_command(esp32, new_command)
                current_command = new_command
                last_heartbeat = time.monotonic()
                print("Command:", current_command)

            now = time.monotonic()

            if (
                current_command != "STOP"
                and now - last_heartbeat >= HEARTBEAT_INTERVAL
            ):
                send_command(esp32, "HB")
                last_heartbeat = now

            # Read acknowledgment without blocking the UI
            if esp32.in_waiting:
                response = esp32.readline().decode(
                    errors="replace"
                ).strip()

                if response:
                    print("ESP32:", response)

            draw_controller(
                screen,
                title_font,
                font,
                small_font,
                current_command,
                True,
            )

            clock.tick(60)

    except (serial.SerialException, OSError) as error:
        print("Bluetooth error:", error)

    finally:
        if esp32 is not None:
            try:
                send_command(esp32, "STOP")
            except (serial.SerialException, OSError):
                pass

            esp32.close()

        pygame.quit()
        print("Controller closed.")


if __name__ == "__main__":
    main()
