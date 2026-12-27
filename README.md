# Audio Analyzer

A real-time embedded audio spectrum analyzer using Zephyr RTOS, CMSIS-DSP, and PyQtGraph on the Seeed XIAO nRF52840 Sense.

https://github.com/user-attachments/assets/a268a81c-7d0f-452a-a414-e4ef160e28ce

## Architecture

```mermaid
flowchart LR
    A[PDM Microphone] --> B[Capture Thread]
    B -->|Audio Queue| C[Processing Thread]
    C -->|Spectrum Queue| D[Transmission Thread]
    D -->|USB CDC| E[Python Visualizer]
```

## Specifications

- **Sample rate:** 16 kHz
- **Sample format:** 16-bit PCM
- **FFT size:** 512 samples
- **Frequency resolution:** 31.25 Hz

## Quick Start

1. Install Zephyr and CMSIS-DSP.

_Adjust the following paths to match your installation._

2. Build

```
cd ~/zephyrproject
source .venv/bin/activate
```

```
cd ~/programming/audio-analyzer/firmware
```

Build for the XIAO nRF52840 Sense:

```
west build -b xiao_ble/nrf52840/sense .
```

3. Flash to your board.

4. Run the visualizer

```
cd ~/programming/audio-analyzer/software
uv sync
uv run src/software/main.py
```

The default device is `/dev/ttyACM0`.

## Resources

- https://docs.zephyrproject.org/latest/index.html
    - https://github.com/zephyrproject-rtos/zephyr/blob/main/samples/basic/threads
    - https://github.com/zephyrproject-rtos/zephyr/tree/main/samples/drivers/audio/dmic
    - https://github.com/zephyrproject-rtos/zephyr/tree/main/samples/modules/cmsis_dsp/moving_average
- https://arm-software.github.io/CMSIS-DSP/latest/index.html
- https://pic-microcontroller.com/spectrum-analyser/
- https://www.youtube.com/watch?v=d1KvgOwWvkM
- https://pyserial.readthedocs.io/en/latest/pyserial.html
- https://pyqtgraph.readthedocs.io/en/latest/index.html
