import json
from PIL import Image
import numpy as np

def zigzag_order():
    # Define the order for one 6x6 palette
    order = []
    for col in range(6):
        if col % 2 == 0:
            # Even columns: top to bottom
            for row in range(6):
                order.append((row, col))
        else:
            # Odd columns: bottom to top
            for row in range(5, -1, -1):
                order.append((row, col))
    return order

def convert_gifs_to_frames(gif_paths, repeats, output_path, speeds=1.0, fps=30, channels=6, palettes_per_channel=5, palette_size=6):
    if not isinstance(gif_paths, list):
        gif_paths = [gif_paths]
    if not isinstance(repeats, list):
        repeats = [repeats]
    if len(gif_paths) != len(repeats):
        raise ValueError("Number of GIF paths must match number of repeats")
    if not isinstance(speeds, list):
        speeds = [speeds] * len(gif_paths)
    if len(speeds) != len(gif_paths):
        raise ValueError("Number of speeds must match number of GIFs")

    width = palettes_per_channel * palette_size  # 30
    height = channels * palette_size  # 36
    total_pixels = width * height  # 1080

    all_frames = []

    for gif_path, repeat, speed in zip(gif_paths, repeats, speeds):
        if speed < 0.1 or speed > 1:
            raise ValueError(f"Speed {speed} for {gif_path} must be between 0.1 and 1")

        img = Image.open(gif_path)
        gif_frames = []
        palette_order = zigzag_order()

        try:
            while True:
                # Resize frame to stage size
                frame_img = img.convert('RGB').resize((width, height))
                pixels = np.array(frame_img)

                frame_data = [None] * total_pixels

                pixel_idx = 0
                palette_order = zigzag_order()
                for ch in range(channels):
                    for pal in range(palettes_per_channel):
                        for row, col in palette_order:
                            abs_row = ch * palette_size + row
                            abs_col = pal * palette_size + col
                            r, g, b = pixels[abs_row, abs_col]
                            frame_data[pixel_idx] = [int(r), int(g), int(b)]
                            pixel_idx += 1

                gif_frames.append(frame_data)
                img.seek(img.tell() + 1)
        except EOFError:
            pass

        # Apply speed by duplicating frames
        slowed_frames = []
        frame_multiplier = int(1 / speed) if speed < 1 else 1
        for frame in gif_frames:
            for _ in range(frame_multiplier):
                slowed_frames.append(frame)

        # Repeat the slowed animation
        for _ in range(repeat):
            all_frames.extend(slowed_frames)

    data = {
        "fps": fps,
        "frames": all_frames
    }
    with open(output_path, 'w') as f:
        json.dump(data, f)

# Example usage
convert_gifs_to_frames(
    gif_paths = ['1.gif', '2.gif'], 
    repeats = [5, 5], 
    speeds = [0.4, 0.5],
    output_path = 'show1.ledframes'
    )
