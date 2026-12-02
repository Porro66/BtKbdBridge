
import serial
from pynput import keyboard

ser = serial.Serial('/dev/rfcomm0', 9600, timeout=1)

def on_press(key):
    try:
        if key.char:
            ser.write(key.char.encode('utf-8'))
    except AttributeError:
        if key == keyboard.Key.space:
            ser.write(b' ')
        elif key == keyboard.Key.enter:
            ser.write(b'\n')
        elif key == keyboard.Key.backspace:
            ser.write(b'\b')

with keyboard.Listener(on_press=on_press) as listener:
    listener.join()

