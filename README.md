# 🎭 LED Stage Controller

A complete system for controlling LED stage displays using Raspberry Pi Pico, featuring GIF-to-LED conversion, real-time simulation, and multi-channel pixel control.

> **Note**: If you need to change pixel ordering, number of LEDs, channel configuration, or any other hardware-specific settings, please open an issue so we can add these features.

## ✨ Features

- **GIF to LED Conversion**: Convert animated GIFs into LED frame data with customizable speed and repeat settings
- **Real-time Simulation**: Preview your LED animations before deploying to hardware
- **Multi-channel Control**: Support for 6 independent LED channels (1080 total pixels)
- **Custom Color Ordering**: Per-channel color order configuration (RGB, BRG, GRB, etc.)
- **Zigzag Pixel Mapping**: Intelligent pixel arrangement for optimal visual display
- **FPS Control**: Adjustable frame rate for smooth animations

## 📋 Requirements

### For Development (PC)
- Python 3.7+
- `pygame` - For LED simulation
- `Pillow` (PIL) - For GIF processing
- `numpy` - For image array manipulation

### For Hardware (Raspberry Pi Pico)
- MicroPython
- `neopixel` library (built-in with MicroPython)

## 🚀 Installation

### Development Environment

```bash
pip install pygame pillow numpy
```

### Raspberry Pi Pico Setup

1. Flash MicroPython to your Raspberry Pi Pico
2. Install the `neopixel` library (usually included with MicroPython)
3. Upload `pico_controller.py` and your `.ledframes` file to the Pico

## 📖 Usage

### 1. Convert GIFs to LED Frames

Edit `converter.py` to configure your GIF conversion:

```python
convert_gifs_to_frames(
    gif_paths=['1.gif', '2.gif'],  # Input GIF files
    repeats=[5, 5],                # Number of times to repeat each GIF
    speeds=[0.4, 0.5],             # Speed multiplier (0.1 to 1.0)
    output_path='show1.ledframes'  # Output file name
)
```

**Parameters:**
- `gif_paths`: List of GIF file paths to convert
- `repeats`: Number of times each GIF should repeat
- `speeds`: Speed multiplier (0.1 = slowest, 1.0 = fastest)
- `output_path`: Output JSON file for LED frames
- `fps`: Frames per second (default: 30)
- `channels`: Number of LED channels (default: 6)
- `palettes_per_channel`: Number of 6x6 palettes per channel (default: 5)
- `palette_size`: Size of each palette grid (default: 6)

### 2. Simulate LED Display

Preview your animation before deploying:

```bash
python simulator.py
```

The simulator displays:
- 6 channels (rows)
- 5 palettes per channel (columns)
- Each palette is a 6x6 grid
- Total: 30x36 pixel display (1080 pixels)

### 3. Deploy to Raspberry Pi Pico

1. Upload `pico_controller.py` to your Pico
2. Upload your `.ledframes` file (e.g., `show1.ledframes`)
3. The script will automatically start playing the animation

## ⚙️ Configuration

### Hardware Configuration

Edit `pico_controller.py` to match your setup:

```python
NUM_CHANNELS = 6                    # Number of LED channels
PIXELS_PER_CHANNEL = 180            # Pixels per channel
PINS = [0, 1, 2, 3, 4, 5]          # GPIO pins for each channel
```

### Color Order Configuration

Configure color order for each channel if your LEDs use non-RGB ordering:

```python
CHANNEL_COLOR_ORDER = {
    0: 'RGB',  # Channel 0: Red-Green-Blue
    1: 'BRG',  # Channel 1: Blue-Red-Green
    2: 'RGB',  # Channel 2: Red-Green-Blue
    # ... etc
}
```

Supported orders: `'RGB'`, `'BRG'`, `'GRB'`, `'RBG'`, `'GBR'`, `'BGR'`

## 📐 Pixel Layout

The system uses a **zigzag pattern** for pixel mapping:

- Each channel contains 5 palettes
- Each palette is a 6x6 grid (36 pixels)
- Total: 180 pixels per channel × 6 channels = 1080 pixels

**Zigzag Pattern:**
```
Column 0: Top → Bottom
Column 1: Bottom → Top
Column 2: Top → Bottom
... and so on
```

## 📁 Project Structure

```
Stage/
├── converter.py          # GIF to LED frame converter
├── simulator.py          # LED display simulator
├── pico_controller.py    # Raspberry Pi Pico controller
├── show1.ledframes       # LED frame data (JSON)
├── 1.gif                 # Input GIF file
└── 2.gif                 # Input GIF file
```

## 🔧 File Format

The `.ledframes` file is a JSON structure:

```json
{
  "fps": 30,
  "frames": [
    [[r, g, b], [r, g, b], ...],  // Frame 0: 1080 pixels
    [[r, g, b], [r, g, b], ...],  // Frame 1: 1080 pixels
    ...
  ]
}
```

## 🎨 Tips

- **Speed Control**: Lower speed values (0.1-0.5) create smoother, slower animations
- **Color Accuracy**: Adjust `CHANNEL_COLOR_ORDER` if colors appear incorrect
- **Performance**: Reduce FPS if animations are choppy on the Pico

## 🐛 Troubleshooting

**Colors look wrong?**
- Check `CHANNEL_COLOR_ORDER` matches your LED strip type

**Animation is choppy?**
- Reduce FPS in the converter
- Check power supply for LED strips
- Verify GPIO pins are correctly configured

**Simulator won't start?**
- Ensure pygame is installed: `pip install pygame`
- Check that `show1.ledframes` exists

## 📝 License

This project is open source and available for personal and commercial use.

## 🤝 Contributing

Feel free to submit issues, fork the repository, and create pull requests for any improvements.

---
