# esploop (ESP32 Loopback AP)

This ESP-IDF project turns an ESP32 into a Wi-Fi AP and performs a loopback for packets sent to `10.7.0.1`.

Behavior:
- Hosts a Wi-Fi network (`esploop`, open/no password)
- For IPv4 packets received on AP interface with destination `10.7.0.1`, it swaps source/destination IP and sends them back to the sender (same pattern used by `sidestore-vpn` / `LocalDevVPN`)

## Build

Requirements:
- ESP-IDF set up (`idf.py` in PATH)
- ESP32 board connected over USB

Commands:

```bash
idf.py set-target esp32
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

On Linux, your USB port is usually `/dev/ttyUSB0` or `/dev/ttyACM0`.

## Notes

- If you want a different SSID/password/IP, edit `main/main.c`.
