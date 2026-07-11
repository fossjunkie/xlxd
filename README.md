# Copyright

© 2016 Jean-Luc Deltombe LX3JL and Luc Engelmann LX1IQ

The XLX Multiprotocol Gateway Reflector Server is part of the software system
for the D-Star Network.
The sources are published under GPL Licenses.

# Supported Protocols since XLX v2.5.x

- In D-Star, Icom-G3Terminal, DExtra, DPLus and DCS
- In DMR, DMRPlus (dongle) and DMRMmdvm
- In C4FM, YSF, Wires-X and IMRS
- XLX Interlink protocol

# Usage

The packages which are described in this document are designed to install server
software which is used for the D-Star network infrastructure.
It requires a 24/7 internet connection which can support 20 voice streams or more
to connect repeaters and hotspot dongles!!

- The server requires a fix IP-address !
- The public IP address should have a DNS record which must be published in the
common host files.

If you want to run this software please make sure that you can provide this
service free of charge, like the developer team provides the software and the
network infrastructure free of charge!

# Configuration

Since v2.6.0 xlxd reads all of its settings from an INI file (default
`/etc/xlxd/xlxd.ini`). Everything that previously required editing `src/main.h`
and recompiling — UDP ports, number of modules, YSF default frequencies and
autolink, keepalive timing, database sources, file paths — is now a runtime
option. Any key you leave out keeps its built-in default, so a minimal file is
enough to get started.

    xlxd [-c /etc/xlxd/xlxd.ini] [-f]

`-f` keeps the process in the foreground (required for systemd and Docker; see
`scripts/xlxd.service`). Without `-f` the daemon forks into the background if
`[reflector] daemon = true`. The historical invocation
`xlxd XLX999 <listenip> <ambedip>` still works and overrides the config file,
but is deprecated.

`config/xlxd.ini` in this repository is a fully commented sample; `make install`
copies it to `/etc/xlxd/xlxd.ini`. The settings most operators need:

```ini
[reflector]
callsign  = XLX999        ; your reflector callsign (REQUIRED)
listen_ip = 0.0.0.0       ; IP to bind the protocol sockets to
modules   = 4             ; number of active modules, 1..26 (A, B, C, ...)
daemon    = true          ; false (or run with -f) to stay in the foreground

[transcoder]
ip = 127.0.0.1            ; address of the ambed AMBE transcoder

[ysf]
default_tx_freq = 438000000   ; Hz — set to your hotspot/repeater frequency
default_rx_freq = 438000000   ; Hz
autolink        = off         ; auto-link new YSF clients to a module
autolink_module = B

[dmriddb]                 ; DMR-ID database: http = download from xlxapi.rlx.lu
source = http             ; use "file" + path to serve a local dmrid.dat instead
```

The other protocol sections (`[dextra] [dplus] [dcs] [xlx] [dmrplus]
[dmrmmdvm] [g3] [imrs]`), the `[files]` paths and `[reporting]` options only
need entries if you want to change a default — see the comments in
`config/xlxd.ini` for the full list.

# Docker

xlxd ships as two container images:

- `xlxd` — the reflector daemon
- `xlxd-dashboard` — the web dashboard (PHP)

The AMBE transcoder (`ambed`) is **not** containerized because it needs a
physical USB AMBE-3000/3003 device; run it on the host or pass the USB device
into a container yourself, and point `[transcoder] ip` at it.

## 1. Get the images

**Build them from this checkout** (works today, no registry needed):

    docker build -f docker/Dockerfile.xlxd      -t ghcr.io/fossjunkie/xlxd:latest .
    docker build -f docker/Dockerfile.dashboard -t ghcr.io/fossjunkie/xlxd-dashboard:latest .

**Or pull prebuilt multi-arch (amd64/arm64) images** once a release has been
published to GitHub Container Registry:

    docker pull ghcr.io/fossjunkie/xlxd:latest
    docker pull ghcr.io/fossjunkie/xlxd-dashboard:latest

Publishing is automatic: pushing to `master` or a `v*` tag triggers the
`.github/workflows/docker.yml` workflow, which builds and pushes both images.
New GHCR packages are private by default — make them public in the repo's
package settings, or `docker login ghcr.io` with a token before pulling.

## 2. Configure

Create a `config/` directory next to `docker-compose.yml` and put your
`xlxd.ini` there (the daemon image also ships the commented sample, which you
can copy out):

    mkdir -p config
    docker run --rm ghcr.io/fossjunkie/xlxd:latest \
        cat /etc/xlxd/xlxd.ini.sample > config/xlxd.ini
    # edit config/xlxd.ini — at minimum set [reflector] callsign, and
    # [transcoder] ip if you run ambed. See the Configuration section above.

## 3. Run

    docker compose up -d          # start daemon + dashboard
    docker compose logs -f xlxd   # watch the reflector start up
    docker compose down           # stop everything

The dashboard is served on <http://localhost:8080>.

`docker-compose.yml` wires the two together:

- the daemon runs with `network_mode: host` and the `NET_RAW` capability — it
  binds a fixed set of UDP ports and opens a raw ICMP socket for the Icom G3
  protocol, neither of which works behind Docker's default bridge NAT;
- `./config/xlxd.ini` is mounted read-only as the daemon's config;
- a named `xlxd-data` volume holds the list files and DMR-ID/Wires-X caches
  (`/xlxd`), and a named `xlxd-status` volume holds the XML status file
  (`/var/log/xlxd.xml`) that the dashboard reads.

To run the daemon on its own (without compose):

    docker run -d --name xlxd \
        --network host --cap-add NET_RAW \
        -v "$PWD/config/xlxd.ini:/etc/xlxd/xlxd.ini:ro" \
        -v xlxd-data:/xlxd -v xlxd-status:/var/log \
        ghcr.io/fossjunkie/xlxd:latest

# Requirements

The software packages for Linux are tested on Debian7 (Wheezy) 32 and 64bit or newer.
Raspbian will work but is not recommended.
Please use the stable version listed above, we cannot support others.

# Installation

## Debian 7 (Wheezy) 32 and 64bit

###### After a clean installation of debian make sure to run update and upgrade
```
# apt-get update
# apt-get upgrade
```
###### Install Git
```
# apt-get install git git-core
```
###### Install webserver with PHP5 support
```
# apt-get install apache2 php5
```

###### Install g++ compiler
```
 # apt-get install build-essential
 # apt-get install g++-4.7 (skip this step on Debian 8.x) 
```
###### After downloading and before compiling, please have a look at the main.h file
```
 # nano /xlxd/src/main.h

 For YSF you need to define a default HotSpot frequency !!!

```
###### Download and compile the XLX sources
```
# git clone https://github.com/LX3JL/xlxd.git
# cd xlxd/src/
# make clean
# make
# make install
```

###### Copy startup script "xlxd" to /etc/init.d
```
# cp ~/xlxd/scripts/xlxd /etc/init.d/xlxd
```

###### Adapt the default startup parameters to your needs
```
# pico /etc/init.d/xlxd
```
###### Download the dmrid.dat from the XLXAPI server to your xlxd folder
```
# wget -O /xlxd/dmrid.dat http://xlxapi.rlx.lu/api/exportdmr.php
```

###### Check your FTDI driver and install the AMBE service according to the readme in AMBEd
```
 
```

###### Last step is to declare the service for automatic startup and shutdown
```
# update-rc.d xlxd defaults
```

###### Start or stop the service with
```
# service xlxd start
# service xlxd stop
```

###### Copy dashboard to /var/www
```
# cp -r ~/xlxd/dashboard /var/www/db
```

###### Give the dashboard read access to the server log file 
```
# chmod +r /var/log/messages 
```

###### Reboot server to see if the auto-start is working
```
# reboot
```

# Firewall settings #

XLX Server requires the following ports to be open and forwarded properly for in- and outgoing network traffic:
 - TCP port 80            (http) optional TCP port 443 (https)
 - TCP port 8080          (RepNet) optional
 - UDP port 10001         (json interface XLX Core)
 - UDP port 10002         (XLX interlink)
 - TCP port 22            (ssh) optional  TCP port 10022
 - UDP port 42000         (YSF protocol)
 - UDP port 30001         (DExtra protocol)
 - UPD port 20001         (DPlus protocol)
 - UDP port 30051         (DCS protocol)
 - UDP port 8880          (DMR+ DMO mode)
 - UDP port 62030         (MMDVM protocol)
 - UDP port 10100         (AMBE controller port)
 - UDP port 10101 - 10199 (AMBE transcoding port)
 - UDP port 12345 - 12346 (Icom Terminal presence and request port)
 - UDP port 40000         (Icom Terminal dv port)
 - UDP port 21110         (Yaesu IMRS protocol)

# YSF Master Server

Pay attention, the XLX Server acts as an YSF Master, which provides 26 wires-x rooms.
It has nothing to do with the regular YSFReflector network, hence you don’t need to register your XLX at ysfreflector.de !
Nevertheless it is possible.

© 2016 Jean-Luc Deltombe (LX3JL) and Luc Engelmann (LX1IQ)
