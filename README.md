# ESP32-C6 Sub-GHz Radio Tool

This project turns an **ESP32-C6** and a **CC1101** transceiver into a powerful Sub-GHz radio tool. It can scan the spectrum, sniff smart home protocols (433MHz), and even send telemetry data to a remote InfluxDB instance via a Tailscale tunnel.

## What it does
- **Spectrum Scanning:** Scans common frequencies (315, 433, 868, 915 MHz) and visualizes them in real-time.
- **OOK Sniffing:** Decodes "On-Off Keying" signals from remotes and smart plugs using the `rc-switch` library.
- **Cloud Telemetry:** Syncs with NTP and sends nanosecond-precise signal data to a remote Grafana dashboard over HTTPS.
- **Signal Replay:** Can re-transmit captured codes to control hardware wirelessly.

## How I work with it
I use a `Makefile` to handle the cross-compilation for the ESP32-C6:
- `make push`: Syncs code to the remote builder.
- `make build`: Compiles for either RX (Receiver) or TX (Transmitter) mode.
- `make flash`: Locally burns the firmware via USB-C.
- `make monitor`: Opens high-speed serial logging (921,600 baud).

## The Hardware
- **Board:** ESP32-C6-DevKitC-1.
- **Radio:** TI CC1101 (Connected via SPI).
- **Antenna:** Optimized for 433 MHz (17.3cm).

## Structure
- `src/main.cpp`: The main radio logic with Scanner and Sniffer modes.
- `platformio.ini`: CC1101 library settings and environment flags.