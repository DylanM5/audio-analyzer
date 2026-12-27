import struct
import sys
import threading

import numpy as np
import pyqtgraph as pg
import serial
from PySide6.QtCore import QTimer
from PySide6.QtWidgets import QApplication

uart = serial.Serial("/dev/ttyACM0", 115200)
latest_packet = None
packet_lock = threading.Lock()


def reader():
    global latest_packet
    while True:
        uart.read_until(b"SPEC")
        packet = b"SPEC" + uart.read(1052)

        with packet_lock:
            latest_packet = packet


def main():
    app = QApplication(sys.argv)
    pg.setConfigOptions(antialias=True)

    window = pg.PlotWidget()
    window.setWindowTitle("Audio Analyzer")
    window.resize(1280, 720)
    window.setBackground("#212121")

    curve = window.plot(pen="orange")

    window.setLabel("bottom", "Frequency (Hz)")
    window.setLabel("left", "Amplitude (dBFS)")
    window.getAxis("bottom").setStyle(tickTextOffset=10)
    window.getAxis("left").setStyle(tickTextOffset=10)

    window.setLogMode(x=True, y=False)
    window.setXRange(np.log10(50), np.log10(8000), padding=0.015)
    window.setYRange(-120, 0, padding=0)

    window.showGrid(x=True, y=True, alpha=0.3)

    axis = window.getAxis("bottom")
    axis.setTicks([[(np.log10(f), str(f)) for f in [50, 100, 200, 500, 1000, 2000, 4000, 8000]]])

    window.show()

    def update():
        with packet_lock:
            packet = latest_packet

        if packet is None:
            return

        _, _, _, sample_rate, fft_size, bin_count = struct.unpack_from("<4sQQIHH", packet)

        reference = 32768 * (fft_size - 1) / 4
        magnitudes = np.frombuffer(packet, dtype="<f4", count=bin_count, offset=28)
        amplitudes = magnitudes / reference
        amplitudes[-1] *= 0.5
        db = 20 * np.log10(np.maximum(amplitudes, 1e-6))
        frequencies = np.arange(bin_count) * sample_rate / fft_size

        curve.setData(frequencies[1:], db[1:])

    timer = QTimer()
    timer.timeout.connect(update)
    timer.start(32)

    app.exec()


reader_thread = threading.Thread(target=reader, daemon=True)
reader_thread.start()

main()
