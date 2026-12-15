# ryzenpm

A small command-line tool for AMD Ryzen Hackintoshes. It switches Core Performance Boost and the low-power P-state mode of
[AMDRyzenCPUPowerManagement.kext](https://github.com/trulyspinach/SMCAMDProcessor) and can apply them at every login, without root.

## Why

On macOS a Ryzen desktop CPU often runs every core at boost clock while the machine is idle, and the board's fans follow the temperature.
On a Ryzen 5 5600X (macOS 26.7.3) I measured this at idle:

| | Package power | Temperature | CPU fan |
|---|---|---|---|
| Default (boost on) | 40–55 W | 62–65 °C | ~1900 rpm |
| `ryzenpm boost off` | ~35 W | 56–59 °C | ~1600 rpm |
| `ryzenpm quiet` (boost off + LPM on) | ~30–35 W | 45–49 °C | ~1500 rpm |

These numbers come from one machine. Turning boost off caps the clock at the base frequency (3.7 GHz on a 5600X), so single-threaded
work gets slower. Run `ryzenpm default` before heavy work if you need full speed.

The kext's AMD Power Gadget app has the same switches in a GUI. ryzenpm is for the terminal and can reapply them at every login.

## Requirements

- AMDRyzenCPUPowerManagement.kext loaded (tested with 0.7.2)
- Xcode Command Line Tools to build

## Build

```
./build.sh
```

Or download the binary from Releases.

## Usage

```
ryzenpm                 # status: boost, PPM, LPM, power, temperature, per-core clocks
ryzenpm watch 2         # print power, temperature and clocks every 2 s
ryzenpm boost on|off
ryzenpm lpm on|off
ryzenpm ppm on|off
ryzenpm quiet           # boost off + LPM on
ryzenpm default         # boost on + LPM off
```

The kext forgets these settings at reboot. To apply `quiet` at every login:

```
scripts/install-login-agent.sh quiet
```

This installs `~/.local/bin/ryzenpm` and `~/Library/LaunchAgents/io.github.tarikkemalyanik.ryzenpm.plist`.
`scripts/uninstall-login-agent.sh` removes both and turns boost back on.

## How it works

The kext publishes a user client (`AMDRyzenCPUPMUserClient`). ryzenpm calls its methods through `IOConnectCallMethod`.
The selector numbers come from that project's `AMDRyzenCPUPMUserClient.cpp`. ryzenpm only uses the documented read
methods and the boost, PPM and LPM switches. It doesn't write P-state definitions.

## Credits

AMDRyzenCPUPowerManagement and AMD Power Gadget are by [trulyspinach](https://github.com/trulyspinach/SMCAMDProcessor).
ryzenpm contains no code from that project. It only calls the interface the kext exposes.

## License

MIT
