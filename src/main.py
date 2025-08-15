import pyautogui
import serial
import threading
import queue
import math
import dataclasses

SERIAL_PORT = "/dev/ttyUSB0"  # COM1 for Windows, /dev/ttyUSB0 for linux (typically)
TX_START_FLAG = "Device: Starting data transmission"

PACKET_START = ">"
PACKET_END = "<"
PACKET_VAL_SEP = ","

YAW_CENTER_RANGE = 0.25
PITCH_CENTER_RANGE = 0.25

MOUSE_INITIAL_SPEED = 10

EXIT_FLAG = threading.Event()

@dataclasses.dataclass
class MouseHandler:
    conn: serial.Serial
    cmd_queue: queue.Queue

    def start(self):
        t_monitor = threading.Thread(target=self.monitor, name="mouse-packet-monitor")
        t_executer = threading.Thread(
            target=self.execute_packet, name="mouse-packet-executer"
        )

        t_monitor.start()
        t_executer.start()

        t_monitor.join()
        t_executer.join()

    def monitor(self):
        initial_data = ""
        while self.conn.is_open and not EXIT_FLAG.is_set():
            if not self.conn.in_waiting:  # No data in buffer
                continue

            cur_data: str = self.conn.read_all().decode()  # type: ignore

            if TX_START_FLAG not in initial_data:
                initial_data += cur_data  # Wait till data transmision flag is sent

            else:
                for packet in self.process_packet(cur_data):
                    self.cmd_queue.put(packet)

    def execute_packet(self):
        while True:
            yaw, pitch = self.cmd_queue.get()
            x, y = None, None

            if yaw < YAW_CENTER_RANGE and yaw > -YAW_CENTER_RANGE:
                pass  # mouse has no left right movement
            elif yaw > YAW_CENTER_RANGE:
                x = MOUSE_INITIAL_SPEED
            else:
                x = - MOUSE_INITIAL_SPEED
            
            if pitch < PITCH_CENTER_RANGE and pitch > -PITCH_CENTER_RANGE:
                pass  # mouse has no up down movement
            elif yaw > YAW_CENTER_RANGE:
                # pyautogui considers negative values for position above cursor, very unintitutive
                y = - MOUSE_INITIAL_SPEED
            else:
                y = MOUSE_INITIAL_SPEED

            try:
                pyautogui.move(x, y)
            except Exception:
                EXIT_FLAG.set()
                break

            self.cmd_queue.task_done()

    def process_packet(self, data: str):
        yaw = ""
        pitch = ""

        ps_flag = False
        vs_flag = False
        for char in data:
            if char == ">" and ps_flag is False:
                yaw = pitch = ""
                ps_flag = True

            elif ps_flag is True:
                if char == PACKET_VAL_SEP:
                    vs_flag = True

                elif (char.isnumeric() or char in "-.") and not vs_flag:
                    yaw += char  # type: ignore

                elif (char.isnumeric() or char in "-.") and vs_flag:
                    pitch += char  # type: ignore

                elif char == PACKET_END:
                    yaw = math.degrees(float(yaw))
                    pitch = math.degrees(float(pitch))

                    ps_flag = False
                    vs_flag = False
                    yield (yaw, pitch)


if __name__ == "__main__":
    conn = serial.Serial(SERIAL_PORT, 115200)
    cmd_queue = queue.Queue()
    handler = MouseHandler(conn, cmd_queue)
    handler.start()
