import json
import pygame
import sys
import time

def draw_palette(screen, pixels, start_x, start_y, size, order):
    for idx, (row, col) in enumerate(order):
        r, g, b = pixels[idx]
        pygame.draw.rect(screen, (r, g, b), (start_x + col * size, start_y + row * size, size, size))

def simulate_frames(json_path, palette_size=6, palettes_per_channel=5, channels=6, pixel_size=10):
    with open(json_path, 'r') as f:
        data = json.load(f)

    fps = data['fps']
    frames = data['frames']

    # For one channel: 30x6 grid
    width = palettes_per_channel * palette_size * pixel_size
    height = channels * palette_size * pixel_size

    pygame.init()
    screen = pygame.display.set_mode((width, height))
    pygame.display.set_caption('LED Stage Simulator')

    clock = pygame.time.Clock()
    palette_order = zigzag_order()  # Reuse from converter if shared

    frame_idx = 0
    running = True
    while running:
        for event in pygame.event.get():
            if event.type == pygame.QUIT:
                running = False

        screen.fill((0, 0, 0))

        frame = frames[frame_idx % len(frames)]
        pixel_idx = 0
        palette_order = zigzag_order()
        for ch in range(channels):
            for pal in range(palettes_per_channel):
                pal_pixels = frame[pixel_idx : pixel_idx + 36]
                draw_palette(screen, pal_pixels, pal * palette_size * pixel_size, ch * palette_size * pixel_size, pixel_size, palette_order)
                pixel_idx += 36

        pygame.display.flip()
        time.sleep(1 / fps)
        frame_idx += 1

    pygame.quit()
    sys.exit()

def zigzag_order():
    order = []
    for col in range(6):
        if col % 2 == 0:
            for row in range(6):
                order.append((row, col))
        else:
            for row in range(5, -1, -1):
                order.append((row, col))
    return order

# Example
simulate_frames('show1.ledframes')
