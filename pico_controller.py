import neopixel
import machine
import time
import json

NUM_CHANNELS = 6
PIXELS_PER_CHANNEL = 180
TOTAL_PIXELS = NUM_CHANNELS * PIXELS_PER_CHANNEL  # 1080
PINS = [0, 1, 2, 3, 4, 5]  # Adjust pins as needed for each channel

# Color order configuration for each channel: 'RGB', 'BRG', 'GRB', 'RBG', 'GBR', 'BGR'
# Default is 'RGB' if not specified
CHANNEL_COLOR_ORDER = {
    0: 'RGB',  # Channel 0: RGB (default)
    1: 'RGB',  # Channel 1: BRG
    2: 'RGB',  # Channel 2: RGB
    3: 'RGB',  # Channel 3: RGB
    4: 'RGB',  # Channel 4: RGB
    5: 'BRG',  # Channel 5: RGB
}

def reorder_color(color, order):
    """Reorder color tuple based on specified order (e.g., 'RGB', 'BRG', 'GRB')"""
    r, g, b = color[0], color[1], color[2]
    color_map = {'R': r, 'G': g, 'B': b}
    return (color_map[order[0]], color_map[order[1]], color_map[order[2]])

nps = [neopixel.NeoPixel(machine.Pin(pin), PIXELS_PER_CHANNEL) for pin in PINS]

# Assuming one file for all, or load multiple. User said put multiple in one file.
with open('show1.ledframes', 'r') as f:
    data = json.load(f)

fps = data['fps']
frames = data['frames']

while True:
    for frame in frames:
        for ch in range(NUM_CHANNELS):
            offset = ch * PIXELS_PER_CHANNEL
            color_order = CHANNEL_COLOR_ORDER.get(ch, 'RGB')  # Default to RGB if not specified
            for i in range(PIXELS_PER_CHANNEL):
                original_color = tuple(frame[offset + i])
                reordered_color = reorder_color(original_color, color_order)
                nps[ch][i] = reordered_color
        for np in nps:
            np.write()
        time.sleep(1 / fps)
