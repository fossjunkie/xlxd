# XLXD Modernization — Design Spec

Date: 2026-07-10
Status: Approved by operator (Mariusz)

## Background

xlxd is a multiprotocol ham radio reflector (D-Star DExtra/DPlus/DCS/G3, DMR
MMDVM/DMRPlus, YSF/Wires-X/IMRS, XLX interlink) written in C++11 with two
companion PHP dashboards. Today nearly all configuration is compile-time
`#define`s in `src/main.h` (ports, timers, module count, YSF frequencies,
database sources, file paths). Only callsign, listen IP and transcoder IP are
runtime-configurable, via positional argv. Daemonization (`RUN_AS_DAEMON`) is
also compile-time. The daemon exports status as an XML file written every 10 s
plus a JSON monitor on UDP 10001; the PHP dashboards parse the XML file from
local disk and have no authentication and no way to change the daemon's
configuration.

This spec covers four phases:

1. Runtime configuration via an INI file.
2. GitHub Actions pipeline building and publishing Docker images to GHCR.
3. A prioritized backend/frontend improvements inventory (document deliverable).
4. A modern frontend (Vue 3 SPA) with a public dashboard by default and an
   admin login enabling runtime config changes, backed by an HTTP API embedded
   in the daemon.

## Decisions (settled with operator)

- Config format: **INI** (ham ecosystem convention; no new dependencies).
- `NB_OF_MODULES` becomes **runtime-configurable** in Phase 1.
- Registry: **GHCR**; images for **xlxd + dashboard** (ambed excluded — needs
  USB AMBE hardware); architectures **amd64 + arm64**.
- Admin/data API: **HTTP server embedded in xlxd** (cpp-httplib, header-only).
- Frontend stack: **Vue 3 + Vite + TypeScript + Tailwind**.
- Admin auth: **single admin password as argon2/bcrypt hash in xlxd.ini** +
  HMAC-signed session cookie.
- Legacy CLI form `xlxd CALLSIGN LISTENIP AMBEDIP` **keeps working**; its
  values override the config file; a deprecation warning is printed.

---

## Phase 1 — Runtime configuration file

**Goal:** compile once, configure at deploy time.

**Invocation:** `xlxd [-c /etc/xlxd/xlxd.ini] [-f|--foreground]`. If invoked
with the legacy three positional args, those values override the config file.
Default config path: `/etc/xlxd/xlxd.ini`; if the file is missing, built-in
defaults (identical to today's `#define` values) apply.

**New component — `CConfig`:**
- Hand-rolled INI parser (~200 lines, no dependencies, codebase style:
  `cconfig.h/.cpp`).
- Loaded once at startup into an immutable global `g_Config` (same pattern as
  `g_Reflector`).
- Supports `;`/`#` comments, `key = value`, `[section]` headers, booleans
  (`true/false/on/off/1/0`), integers, strings, single-char module letters.
- Unknown keys → warning; invalid values → fail fast with file/line and a
  clear message; effective config echoed to the log at startup.

**Config file layout** (`config/xlxd.ini.sample`, installed by `make install`
using the same don't-clobber pattern as the white/blacklist files):

```ini
[reflector]
callsign = XLX999
listen_ip = 0.0.0.0
modules = 4                 ; 1..26, was compile-time NB_OF_MODULES
daemon = true               ; was compile-time RUN_AS_DAEMON

[transcoder]
ip = 127.0.0.1

; one section per protocol: [dextra] [dplus] [dcs] [xlx] [dmrplus]
; [dmrmmdvm] [g3] [imrs] — each with port and keepalive/timeout values
; (defaults = current main.h values)

[ysf]
port = 42000
default_tx_freq = 437000000
default_rx_freq = 437000000
autolink = off
autolink_module = B

[dmriddb]
source = http               ; http | file (was DMRIDDB_USE_RLX_SERVER)
path = /xlxd/dmrid.dat
refresh_min = 180

[ysfnodedb]
source = http
path = /xlxd/ysfnode.dat
refresh_min = 180

[files]
xml = /var/log/xlxd.xml
pid = /var/log/xlxd.pid
whitelist = /xlxd/xlxd.whitelist
blacklist = /xlxd/xlxd.blacklist
interlink = /xlxd/xlxd.interlink
terminal = /xlxd/xlxd.terminal

[reporting]
xml_update_period = 10
json_update_period = 10
json_port = 10001
lastheard_size = 100
```

**Key refactors:**
- `NB_OF_MODULES` → runtime value `g_Config.GetModuleCount()`. The ~10
  `std::array<T, NB_OF_MODULES>` members (protocol stream caches,
  `CReflector::m_Streams`, `m_RouterThreads`) become `std::vector` sized at
  startup, or stay fixed at `NB_MODULES_MAX` (26) with the active count gated
  by config — decided per call-site by which is less invasive. Behavior is
  identical either way; module count is read once at startup (not
  hot-reloadable).
- `RUN_AS_DAEMON` `#ifdef` → runtime: `daemon` key, overridden by
  `-f/--foreground`. Foreground mode logs to stdout/stderr; daemon mode keeps
  the existing fork + syslog redirect.
- `DMRIDDB_USE_RLX_SERVER` / `YSFNODEDB_USE_RLX_SERVER` `#if`s → runtime
  selection between the existing Http/File directory classes (they already
  share a base interface).
- All port/timer/path/YSF `#define` reads replaced with `g_Config` accessors;
  the `#define`s remain only as the source of default values.

**Deployment scripts:** new `scripts/xlxd.service` systemd unit (foreground
mode, `ExecStart=/xlxd/xlxd -f -c /etc/xlxd/xlxd.ini`); the sysvinit script
updated to pass `-c`.

**Testing:** unit tests for the INI parser and validation (standalone test
binary, wired into CI in Phase 2); smoke test: binary starts with the sample
config and opens the expected UDP ports.

**Out of scope for Phase 1:** hot reload of the config file; per-protocol
enable/disable flags (candidate for the Phase 3 list).

---

## Phase 2 — Docker + GitHub Actions → GHCR

**Images:**

1. `ghcr.io/<owner>/xlxd` — multi-stage Dockerfile: Debian build stage
   (g++, make) → `debian:stable-slim` runtime. Runs `xlxd -f -c
   /etc/xlxd/xlxd.ini`. Volumes: `/etc/xlxd` (config), `/var/lib/xlxd`
   (state/lists), shared status volume for the XML file. Documented to run
   with `network_mode: host` — the protocol suite spans ~10 fixed UDP ports
   and G3 needs a raw ICMP socket (`NET_RAW` capability).
2. `ghcr.io/<owner>/xlxd-dashboard` — `php:8-apache` + dashboard2. Reads the
   shared XML volume; operator config via mounted `config.inc.php` using
   dashboard2's existing external-include hook (`../config.inc.php`).

**Not built:** ambed image (requires physical USB AMBE dongles; noted in docs
with `--device` guidance for operators who want to containerize it manually).

**Compose example:** `docker-compose.yml` wiring daemon + dashboard with the
shared volume and host networking.

**Workflows:**
- `.github/workflows/ci.yml` — every PR/push: compile xlxd and ambed, run
  Phase 1 unit tests, `php -l` over the dashboards.
- `.github/workflows/docker.yml` — push to master + version tags (`v*`):
  QEMU + buildx, `linux/amd64,linux/arm64`, login to GHCR with the built-in
  `GITHUB_TOKEN`, `docker/metadata-action` for tags (`latest`, semver, sha),
  build and push both images.

---

## Phase 3 — Improvements inventory

Deliverable: `docs/IMPROVEMENTS.md`, prioritized (high/medium/low), each item
with rationale and rough effort. Not code. Seed list from analysis:

**Backend:**
- Hand-rolled XML/JSON serialization in `creflector.cpp` → proper library.
- No graceful shutdown — main loop cannot exit; add SIGTERM/SIGINT handling
  and orderly `Stop()`.
- Runs as root — add privilege drop (user/group in config).
- No IPv6 support.
- Logging: no levels, no timestamps in foreground mode → structured logging.
- Build: makefile → CMake; C++11 → C++17 modernization.
- No test suite beyond Phase 1's parser tests.
- Thread-per-protocol concurrency audit (mutex coverage, busy-wait patterns
  in `CTimePoint`).
- Hardcoded `xlxapi.rlx.lu` dependency for DMR ID / YSF node databases —
  mirror/fallback support.
- Per-protocol enable/disable flags in the config file.

**Frontend (interim, dashboard2 — mainly motivation for Phase 4):**
- Output escaping audit (XSS).
- Web server must share a disk with the daemon (XML file coupling).
- Full page reload refresh model; no mobile layout.

---

## Phase 4 — New frontend + admin runtime config

**Daemon side — `CHttpServer`** (new thread, cpp-httplib header-only):
- `GET /api/v1/status` — public. Modules, connected clients/nodes, last-heard
  users, peers/interlinks, reflector info + version. Same data as the XML
  export, sourced from the same reflector state under the existing mutexes.
- `POST /api/v1/auth/login` — verifies password against argon2/bcrypt hash
  from `xlxd.ini`; issues HMAC-signed session cookie (HttpOnly, SameSite;
  HMAC secret generated on first start and persisted to state dir).
  Rate-limited (per-IP backoff).
- `POST /api/v1/auth/logout`.
- `GET /api/v1/config` — admin: current effective config.
- `PUT /api/v1/config` — admin: update runtime-changeable settings (module
  names, YSF autolink/freqs, list-file reload triggers, reporting options).
  Applied live where safe and persisted back to `xlxd.ini` (comments in the
  file are preserved on rewrite, or the file is regenerated from a template —
  implementation detail for the plan). Settings that require restart (ports,
  module count) are accepted, persisted, and returned flagged
  `restart_required`.
- Serves the SPA's static files (removing the PHP requirement); in Docker,
  nginx may front it instead.
- Separate optional `admin_listen` bind address so status can be public while
  admin/API is LAN-only.

**Frontend — `frontend/` workspace (Vue 3 + Vite + TypeScript + Tailwind):**
- Anonymous default view: read-only dashboard — module activity, connected
  repeaters/nodes, last heard, peers/interlinks, reflector info; polls
  `/api/v1/status` every ~5 s.
- Admin login (unobtrusive) unlocks a settings section driven by
  `GET/PUT /api/v1/config`, including restart-required indicators.
- Build output not committed; CI builds the SPA and bakes it into the Docker
  image / release artifacts.
- dashboard1/dashboard2 remain in-tree, marked legacy in the README.

**Security:**
- Sessions: HttpOnly + SameSite cookies; CSRF protection via SameSite +
  custom request header requirement on mutating endpoints.
- Login rate limiting; constant-time hash comparison.
- No admin endpoints exposed unless a password hash is configured.

---

## Error handling & testing summary

- Config errors fail fast at startup with actionable messages; unknown keys
  warn only (forward compatibility).
- HTTP API returns structured JSON errors; auth failures are
  indistinguishable between bad-user/bad-password.
- Tests: INI parser unit tests (Phase 1), CI compile matrix (Phase 2), API
  endpoint tests + frontend type-check/lint/build in CI (Phase 4).

## Phase ordering & dependencies

Phase 1 → Phase 2 (Docker needs foreground mode + config file). Phase 3 is
independent (document only). Phase 4 depends on Phase 1 (config
plumbing/persistence) and benefits from Phase 2 (image packaging of the SPA).
Each phase gets its own implementation plan and is shippable on its own.
