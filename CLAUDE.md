# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

XLX is a multiprotocol gateway reflector server for amateur radio digital voice networks. It supports multiple protocols including D-Star (DExtra, DPlus, DCS), DMR (DMRPlus, DMRMmdvm), C4FM (YSF, Wires-X, IMRS), and XLX interlink protocol.

## Build Commands

### Main XLX Server (xlxd)
```bash
cd src/
make clean
make
make install
```

### AMBE Transcoder Server (ambed)
```bash
cd ambed/
make clean
make
make install
```

### AMBE Test Utility (ambedtest)
```bash
cd ambedtest/
make clean
make
```

## Project Structure

The project consists of three main components:

1. **Main Server (`src/`)**: The core XLX reflector server that handles multiple digital voice protocols
2. **AMBE Transcoder (`ambed/`)**: Hardware-based transcoding service for voice codec conversion between protocols
3. **AMBE Test (`ambedtest/`)**: Test utility for AMBE transcoding functionality

### Key Architecture Components

- **Protocol Handlers**: Separate classes for each supported protocol (DExtra, DPlus, DCS, XLX, DMRPlus, DMRMmdvm, YSF, G3, IMRS)
- **Client Management**: Client/peer connection handling with keepalive mechanisms
- **Module System**: 26 available modules (A-Z) for organizing voice traffic
- **Transcoding**: Cross-protocol voice transcoding via AMBE hardware devices
- **Configuration**: File-based configuration for whitelists, blacklists, interlinks, and terminal options

### Important Configuration

- Protocol ports and timeouts defined in `src/main.h`
- Default installation path: `/xlxd/`
- Configuration files: `/xlxd/xlxd.{whitelist,blacklist,interlink,terminal}`
- Log files: `/var/log/xlxd.xml`, `/var/log/messages`

## Service Management

### System Service
```bash
# Install service script
cp scripts/xlxd /etc/init.d/xlxd
update-rc.d xlxd defaults

# Start/stop service
service xlxd start
service xlxd stop
```

### AMBE Transcoder
```bash
# Must run as root due to FTDI driver requirements
cd /ambed
./run
```

## Network Requirements

The server requires specific UDP/TCP ports to be open (see README.md for complete list):
- UDP 10001 (JSON interface)
- UDP 10002 (XLX interlink)
- UDP 30001 (DExtra), 20001 (DPlus), 30051 (DCS)
- UDP 42000 (YSF), 62030 (MMDVM), 8880 (DMRPlus)
- UDP 10100-10199 (AMBE transcoding)

## Configuration

### YAML Configuration (New Feature)
XLX now supports runtime configuration via YAML files:
- **Configuration file**: `/xlxd/xlxd.yaml` (auto-created on install)
- **Sample configuration**: See `config/xlxd.yaml` for all available options
- **Fallback behavior**: Uses hardcoded defaults if YAML file doesn't exist
- **Runtime changes**: Modify YAML file and restart service to apply changes

### Configurable Settings via YAML
- **Network ports**: All protocol ports (DExtra, DPlus, DCS, XLX, DMR, YSF, etc.)
- **Timing settings**: Keepalive periods and timeouts for all protocols
- **Protocol options**: DMR slots/colors, YSF frequencies, module assignments
- **Reporting**: XML/JSON update periods, last heard list size
- **File paths**: Custom paths for logs and configuration files (limited)

### Legacy Configuration
Some settings still require compile-time configuration:
- Database selection (HTTP vs file-based) - requires `#define` changes
- YSF auto-link feature - requires `#define` changes
- Module count - currently fixed at compile time

## Development Notes

- C++11 codebase with standard threading and STL containers
- YAML configuration system using yaml-cpp library
- No automated testing framework present
- Uses FTDI D2XX drivers for AMBE hardware communication
- Daemon mode with syslog redirection (configurable via `RUN_AS_DAEMON`)
- JSON monitoring interface available (configurable via `JSON_MONITOR`)