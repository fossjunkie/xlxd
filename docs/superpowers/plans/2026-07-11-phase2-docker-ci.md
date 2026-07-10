# Phase 2: Docker Images + GitHub Actions → GHCR — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Ship two multi-arch (amd64+arm64) container images — `ghcr.io/<owner>/xlxd` (the daemon) and `ghcr.io/<owner>/xlxd-dashboard` (the PHP dashboard) — published to GitHub Container Registry by GitHub Actions, plus a `docker-compose.yml` that wires them together and a CI workflow that compiles/test-checks every push.

**Architecture:** Two multi-stage Dockerfiles under `docker/`. The xlxd image builds the C++ daemon in a Debian build stage and copies the binary into a slim runtime; it runs `xlxd -f -c /etc/xlxd/xlxd.ini` (foreground mode from Phase 1) with config/state/status as mounted volumes, host networking, and the `NET_RAW` capability (G3 opens a raw ICMP socket). The dashboard image layers `dashboard2/` onto `php:8-apache` and reads the reflector's XML status file from a shared volume. A `ci.yml` workflow builds the daemon + runs the Phase 1 unit tests + compile-checks ambed + PHP-lints the dashboards; a `docker.yml` workflow uses buildx+QEMU to build and push both images to GHCR with `docker/metadata-action` tagging.

**Tech Stack:** Docker multi-stage builds, Docker Buildx + QEMU, GitHub Actions (checkout@v4, setup-qemu-action@v3, setup-buildx-action@v3, login-action@v3, metadata-action@v5, build-push-action@v6, shivammathur/setup-php@v2), GHCR, `actionlint` for workflow validation.

**Spec:** `docs/superpowers/specs/2026-07-10-xlxd-modernization-design.md` (Phase 2 section).

---

## Prerequisites & environment notes (read first)

1. **Depends on Phase 1.** The xlxd image runs `xlxd -f -c /etc/xlxd/xlxd.ini`; the `-f` flag and INI config come from Phase 1. This Phase 2 branch MUST be based on a commit that already contains Phase 1 (either Phase 1 merged to `master`, or branch Phase 2 off `worktree-phase1-runtime-config`). Before starting, verify Phase 1 is present:
   ```bash
   test -f src/cconfig.cpp && grep -q 'foreground' src/main.cpp && echo "Phase 1 present" || echo "STOP: base this work on the Phase 1 branch first"
   ```
   If it prints STOP, do not proceed — rebase onto Phase 1.

2. **Docker is required** for local verification of Tasks 1–3 and 6. Check once at the start:
   ```bash
   docker version >/dev/null 2>&1 && echo "docker ok" || echo "docker unavailable"
   ```
   If docker is unavailable in the execution environment, still create the files and validate what you can (`actionlint`, `hadolint` if present, `docker build` when possible), and report the un-run docker steps as DONE_WITH_CONCERNS rather than inventing results. Never fabricate build/run output.

3. **`actionlint`** validates workflow YAML. If not installed, install the single static binary:
   ```bash
   bash <(curl -s https://raw.githubusercontent.com/rhysd/actionlint/main/scripts/download-actionlint.bash) >/dev/null 2>&1 && ./actionlint --version || echo "actionlint unavailable — fall back to python yaml check"
   ```
   Fallback if it cannot be installed: `python3 -c "import yaml,sys; yaml.safe_load(open(sys.argv[1]))" <file>` at least proves the YAML parses.

4. **GHCR image owner is not hardcoded.** Workflows use `${{ github.repository_owner }}` lowercased at runtime. Local builds in this plan tag images as `xlxd:localtest` / `xlxd-dashboard:localtest` — no registry needed.

5. **`git` note:** each task commits only its own files. Run every `docker build` from the repo root so the build context is correct.

---

## File structure

| File | Responsibility |
|------|----------------|
| `.dockerignore` | Keep the build context small (exclude .git, docs, dashboards from the daemon build, build artifacts). |
| `docker/Dockerfile.xlxd` | Multi-stage build of the xlxd daemon → slim runtime image. |
| `docker/Dockerfile.dashboard` | `php:8-apache` + `dashboard2/` dashboard image. |
| `docker/entrypoint-xlxd.sh` | Small entrypoint: ensure state dirs exist, exec xlxd in foreground. |
| `docker-compose.yml` | Wire daemon + dashboard with a shared status volume, host net + NET_RAW for the daemon. |
| `.github/workflows/ci.yml` | Per-push: build xlxd, run unit tests, compile-check ambed, PHP-lint dashboards. |
| `.github/workflows/docker.yml` | On master + tags: buildx multi-arch build & push both images to GHCR. |
| `README.md` | Add a "Docker" section documenting image usage and compose. |

---

### Task 1: xlxd daemon image (`docker/Dockerfile.xlxd` + entrypoint + `.dockerignore`)

**Files:**
- Create: `.dockerignore`
- Create: `docker/entrypoint-xlxd.sh`
- Create: `docker/Dockerfile.xlxd`

- [ ] **Step 1: Create `.dockerignore`**

```gitignore
.git
.github
docs
.claude
.worktrees
*.o
src/xlxd
src/tests/test_cconfig
ambed/ambed
ambedtest/ambedtest
dashboard1
**/.DS_Store
```

- [ ] **Step 2: Create the entrypoint `docker/entrypoint-xlxd.sh`**

```sh
#!/bin/sh
# xlxd container entrypoint: ensure runtime dirs exist, then run the daemon
# in the foreground (Phase 1 -f flag) so it is PID 1-friendly for Docker.
set -e

# state / list files live here (whitelist, blacklist, interlink, dmrid.dat...)
mkdir -p /xlxd
# xml status file default location (/var/log/xlxd.xml) — dashboard reads it
mkdir -p /var/log

CONFIG="${XLXD_CONFIG:-/etc/xlxd/xlxd.ini}"

if [ ! -f "$CONFIG" ]; then
    echo "No config at $CONFIG — mount one there (see /etc/xlxd/xlxd.ini.sample)." >&2
    echo "Example: docker run -v \$PWD/xlxd.ini:/etc/xlxd/xlxd.ini ..." >&2
    exit 1
fi

exec /usr/local/bin/xlxd -f -c "$CONFIG"
```

- [ ] **Step 3: Create `docker/Dockerfile.xlxd`**

```dockerfile
# syntax=docker/dockerfile:1

# ---- build stage -------------------------------------------------------
FROM debian:bookworm-slim AS build
RUN apt-get update \
 && apt-get install -y --no-install-recommends build-essential ca-certificates \
 && rm -rf /var/lib/apt/lists/*
WORKDIR /src
# only the daemon sources are needed to build xlxd
COPY src/ ./src/
RUN make -C src -j"$(nproc)"

# ---- runtime stage -----------------------------------------------------
FROM debian:bookworm-slim AS runtime
LABEL org.opencontainers.image.title="xlxd" \
      org.opencontainers.image.description="XLX multiprotocol D-Star/DMR/YSF reflector" \
      org.opencontainers.image.source="https://github.com/LX3JL/xlxd" \
      org.opencontainers.image.licenses="GPL-3.0-or-later"
RUN apt-get update \
 && apt-get install -y --no-install-recommends libstdc++6 \
 && rm -rf /var/lib/apt/lists/*
COPY --from=build /src/src/xlxd /usr/local/bin/xlxd
# ship the commented sample so operators can copy it out of the image
COPY config/xlxd.ini /etc/xlxd/xlxd.ini.sample
COPY docker/entrypoint-xlxd.sh /usr/local/bin/entrypoint-xlxd.sh
RUN chmod +x /usr/local/bin/entrypoint-xlxd.sh
# UDP protocol ports (host networking is recommended; these are documentation)
EXPOSE 10001/udp 10002/udp 20001/udp 30001/udp 30051/udp 42000/udp 62030/udp 8880/udp 21110/udp
VOLUME ["/etc/xlxd", "/xlxd", "/var/log"]
ENTRYPOINT ["/usr/local/bin/entrypoint-xlxd.sh"]
```

- [ ] **Step 4: Build the image locally**

Run (from repo root):
```bash
docker build -f docker/Dockerfile.xlxd -t xlxd:localtest .
```
Expected: build succeeds; final line `naming to docker.io/library/xlxd:localtest` (or similar). If docker is unavailable, note it and skip to commit per the Prerequisites guidance.

- [ ] **Step 5: Smoke-test the image — missing config fails clearly**

Run:
```bash
docker run --rm xlxd:localtest ; echo "exit=$?"
```
Expected: prints `No config at /etc/xlxd/xlxd.ini — mount one there ...` and `exit=1`.

- [ ] **Step 6: Smoke-test the image — with a config it starts**

Run:
```bash
printf '[reflector]\ncallsign = xlx999\n' > /tmp/xlxd-docker.ini
docker run --rm --name xlxdtest --cap-add NET_RAW \
  -v /tmp/xlxd-docker.ini:/etc/xlxd/xlxd.ini \
  xlxd:localtest &
sleep 6
docker logs xlxdtest 2>&1 | grep -E 'Starting xlxd|Reflector XLX999|Configuration' | head
docker rm -f xlxdtest 2>/dev/null || true
```
Expected: logs show `Starting xlxd 2.6.0`, the config `Configuration:` dump, and `Reflector XLX999 ... started` (with `--cap-add NET_RAW` the G3 raw socket opens, so it fully starts). If your docker cannot grant NET_RAW, the log will instead end at `Error opening raw socket for ICMP` / `Error starting reflector` — record which you saw; both prove config loaded and the binary ran.

- [ ] **Step 7: Commit**

```bash
git add .dockerignore docker/Dockerfile.xlxd docker/entrypoint-xlxd.sh
git commit -m "feat(docker): xlxd daemon image (multi-stage, foreground, NET_RAW)"
```

---

### Task 2: dashboard image (`docker/Dockerfile.dashboard`)

**Files:**
- Create: `docker/Dockerfile.dashboard`

Context: `dashboard2/` is a plain PHP app. Its `index.php` is the web root; `pgs/config.inc.php` includes `../config.inc.php` (resolved relative to the running script `index.php`, i.e. one directory ABOVE the web root) if present, so operators can drop an override there without editing shipped files. The dashboard reads the reflector status XML from `/var/log/xlxd.xml` (default `$Service['XMLFile']`) and needs a writable `/tmp` for the calling-home hash file. The official `php:8-apache` image already bundles the `curl` and SimpleXML extensions the dashboard uses.

- [ ] **Step 1: Create `docker/Dockerfile.dashboard`**

```dockerfile
# syntax=docker/dockerfile:1
FROM php:8.3-apache
LABEL org.opencontainers.image.title="xlxd-dashboard" \
      org.opencontainers.image.description="Web dashboard for the XLX reflector" \
      org.opencontainers.image.source="https://github.com/LX3JL/xlxd" \
      org.opencontainers.image.licenses="GPL-3.0-or-later"

# dashboard2 is the web root; index.php includes ../config.inc.php (one level
# above the web root) as an optional operator override.
COPY dashboard2/ /var/www/html/
# provide an empty overridable config placeholder location above the web root
RUN touch /var/www/config.inc.php \
 && chown -R www-data:www-data /var/www/html /var/www/config.inc.php

# the daemon writes its status XML here; share this path via a volume with the
# xlxd container (read-only is fine for the dashboard)
VOLUME ["/var/log"]
EXPOSE 80
# php:8-apache already sets the apache foreground CMD
```

- [ ] **Step 2: Build it locally**

```bash
docker build -f docker/Dockerfile.dashboard -t xlxd-dashboard:localtest .
```
Expected: build succeeds.

- [ ] **Step 3: Smoke-test the dashboard serves a page**

The dashboard tolerates a missing/empty XML file (it renders the shell with no stations). Verify it responds:
```bash
docker run -d --rm --name dashtest -p 8099:80 xlxd-dashboard:localtest
sleep 4
curl -fsS -o /dev/null -w "HTTP %{http_code}\n" http://localhost:8099/ || echo "curl failed"
docker logs dashtest 2>&1 | tail -5
docker rm -f dashtest 2>/dev/null || true
```
Expected: `HTTP 200` (the index renders). If the app hard-errors on a missing XML, the log will show the PHP error — record it; a 200 or a graceful "no data" page is success. (A fatal PHP error here is a real finding: report it, do not paper over it.)

- [ ] **Step 4: Commit**

```bash
git add docker/Dockerfile.dashboard
git commit -m "feat(docker): php dashboard image"
```

---

### Task 3: `docker-compose.yml` + README Docker section

**Files:**
- Create: `docker-compose.yml`
- Modify: `README.md`

- [ ] **Step 1: Create `docker-compose.yml`**

```yaml
# Example deployment: xlxd reflector + web dashboard.
# The daemon uses host networking because it binds ~10 fixed UDP ports and
# needs a raw ICMP socket (NET_RAW) for the Icom G3 protocol.
services:
  xlxd:
    image: ghcr.io/fossjunkie/xlxd:latest        # or: build: { context: ., dockerfile: docker/Dockerfile.xlxd }
    container_name: xlxd
    restart: unless-stopped
    network_mode: host
    cap_add:
      - NET_RAW
    volumes:
      - ./config/xlxd.ini:/etc/xlxd/xlxd.ini:ro
      - xlxd-data:/xlxd
      - xlxd-status:/var/log

  dashboard:
    image: ghcr.io/fossjunkie/xlxd-dashboard:latest  # or: build: { context: ., dockerfile: docker/Dockerfile.dashboard }
    container_name: xlxd-dashboard
    restart: unless-stopped
    depends_on:
      - xlxd
    ports:
      - "8080:80"
    volumes:
      - xlxd-status:/var/log:ro
      # optional operator overrides (uncomment to use):
      # - ./dashboard-config.inc.php:/var/www/config.inc.php:ro

volumes:
  xlxd-data:
  xlxd-status:
```

- [ ] **Step 2: Validate the compose file parses**

```bash
docker compose -f docker-compose.yml config >/dev/null && echo "compose valid" || echo "compose INVALID"
```
Expected: `compose valid`. (If `docker compose` is unavailable, run `python3 -c "import yaml;yaml.safe_load(open('docker-compose.yml'))" && echo yaml-ok`.)

- [ ] **Step 3: Add a Docker section to `README.md`**

Insert this section immediately after the `# Configuration` section added in Phase 1 (and before the next `#`-level heading):

```markdown
# Docker

Prebuilt multi-arch (amd64/arm64) images are published to GitHub Container
Registry on every release:

- `ghcr.io/fossjunkie/xlxd` — the reflector daemon
- `ghcr.io/fossjunkie/xlxd-dashboard` — the web dashboard

Quick start:

    # 1. create your config from the sample shipped in the image
    docker run --rm ghcr.io/fossjunkie/xlxd:latest cat /etc/xlxd/xlxd.ini.sample > config/xlxd.ini
    # 2. edit config/xlxd.ini (at minimum set [reflector] callsign)
    # 3. bring up daemon + dashboard
    docker compose up -d

The daemon runs with `network_mode: host` and the `NET_RAW` capability: it
binds a fixed set of UDP ports and opens a raw ICMP socket for the Icom G3
protocol, neither of which works behind Docker's default bridge NAT. The
dashboard is published on <http://localhost:8080>. The two containers share a
volume so the dashboard can read the daemon's XML status file.

The AMBE transcoder (`ambed`) is not containerized here because it needs a
physical USB AMBE-3000/3003 device; run it on the host or pass the USB device
into a container yourself.
```

- [ ] **Step 4: Commit**

```bash
git add docker-compose.yml README.md
git commit -m "feat(docker): compose example and README docker section"
```

---

### Task 4: CI workflow (`.github/workflows/ci.yml`)

**Files:**
- Create: `.github/workflows/ci.yml`

Context: this workflow catches build/test regressions on every push and PR. It (a) builds xlxd and runs the Phase 1 `CConfig` unit tests, (b) compile-checks the ambed sources WITHOUT linking (linking needs the proprietary FTDI `libftd2xx`, unavailable in CI; compiling the objects still catches C++ regressions), and (c) runs `php -l` over both dashboards.

- [ ] **Step 1: Create `.github/workflows/ci.yml`**

```yaml
name: CI

on:
  push:
    branches: [ master ]
  pull_request:

permissions:
  contents: read

jobs:
  build-xlxd:
    name: Build xlxd + unit tests
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - name: Install toolchain
        run: sudo apt-get update && sudo apt-get install -y --no-install-recommends build-essential
      - name: Build xlxd
        run: make -C src -j"$(nproc)"
      - name: Run CConfig unit tests
        run: make -C src test

  compile-ambed:
    name: Compile-check ambed
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - name: Install toolchain
        run: sudo apt-get update && sudo apt-get install -y --no-install-recommends build-essential
      - name: Compile ambed objects (no link; libftd2xx unavailable in CI)
        run: |
          cd ambed
          status=0
          for f in *.cpp; do
            echo "compiling $f"
            g++ -c -std=c++11 -pthread "$f" -o /dev/null || status=1
          done
          exit $status

  lint-php:
    name: PHP lint dashboards
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - uses: shivammathur/setup-php@v2
        with:
          php-version: '8.3'
      - name: php -l all dashboard PHP files
        run: |
          status=0
          while IFS= read -r -d '' f; do
            php -l "$f" || status=1
          done < <(find dashboard1 dashboard2 -name '*.php' -print0)
          exit $status
```

- [ ] **Step 2: Validate the workflow**

```bash
./actionlint .github/workflows/ci.yml && echo "actionlint ok"
```
Expected: no output from actionlint + `actionlint ok`. (Fallback: `python3 -c "import yaml;yaml.safe_load(open('.github/workflows/ci.yml'))" && echo yaml-ok`.)

- [ ] **Step 3: Locally reproduce the three checks (proves the commands themselves work)**

```bash
make -C src -j"$(nproc)" && make -C src test 2>&1 | tail -1        # -> All tests passed
cd ambed && for f in *.cpp; do g++ -c -std=c++11 -pthread "$f" -o /dev/null || { echo "AMBED COMPILE FAIL $f"; break; }; done; cd ..
command -v php >/dev/null && find dashboard1 dashboard2 -name '*.php' -print0 | xargs -0 -n1 php -l | grep -v 'No syntax errors' || echo "(php not installed locally — CI will run it)"
```
Expected: xlxd tests pass; ambed compiles with no `AMBED COMPILE FAIL`; php lint prints only "No syntax errors" lines (or the local-php skip note). If ambed fails to compile-check, STOP and report — it means the compile-check command needs adjustment (e.g. an include path), which must be fixed in the workflow before committing.

- [ ] **Step 4: Commit**

```bash
git add .github/workflows/ci.yml
git commit -m "ci: build xlxd + unit tests, compile-check ambed, lint dashboards"
```

---

### Task 5: Docker publish workflow (`.github/workflows/docker.yml`)

**Files:**
- Create: `.github/workflows/docker.yml`

Context: builds both images for `linux/amd64,linux/arm64` and pushes to GHCR on pushes to `master` and on version tags (`v*`). Uses the built-in `GITHUB_TOKEN` (no external secrets). `docker/metadata-action` derives tags: `latest` on the default branch, semver on tags, and the git SHA always.

- [ ] **Step 1: Create `.github/workflows/docker.yml`**

```yaml
name: Docker publish

on:
  push:
    branches: [ master ]
    tags: [ 'v*' ]

permissions:
  contents: read
  packages: write

jobs:
  images:
    name: Build & push ${{ matrix.image }}
    runs-on: ubuntu-latest
    strategy:
      matrix:
        include:
          - image: xlxd
            dockerfile: docker/Dockerfile.xlxd
          - image: xlxd-dashboard
            dockerfile: docker/Dockerfile.dashboard
    steps:
      - uses: actions/checkout@v4

      - name: Lowercase owner
        id: owner
        run: echo "owner=${GITHUB_REPOSITORY_OWNER,,}" >> "$GITHUB_OUTPUT"

      - name: Docker metadata
        id: meta
        uses: docker/metadata-action@v5
        with:
          images: ghcr.io/${{ steps.owner.outputs.owner }}/${{ matrix.image }}
          tags: |
            type=raw,value=latest,enable={{is_default_branch}}
            type=semver,pattern={{version}}
            type=semver,pattern={{major}}.{{minor}}
            type=sha

      - name: Set up QEMU
        uses: docker/setup-qemu-action@v3

      - name: Set up Buildx
        uses: docker/setup-buildx-action@v3

      - name: Log in to GHCR
        uses: docker/login-action@v3
        with:
          registry: ghcr.io
          username: ${{ github.actor }}
          password: ${{ secrets.GITHUB_TOKEN }}

      - name: Build and push
        uses: docker/build-push-action@v6
        with:
          context: .
          file: ${{ matrix.dockerfile }}
          platforms: linux/amd64,linux/arm64
          push: true
          tags: ${{ steps.meta.outputs.tags }}
          labels: ${{ steps.meta.outputs.labels }}
          cache-from: type=gha
          cache-to: type=gha,mode=max
```

- [ ] **Step 2: Validate the workflow**

```bash
./actionlint .github/workflows/docker.yml && echo "actionlint ok"
```
Expected: no findings + `actionlint ok`. (Fallback YAML parse check as in Task 4.)

- [ ] **Step 3: Verify the daemon Dockerfile builds under Buildx for arm64 (cross-build sanity)**

This proves the multi-arch build in the workflow will actually work, not just the native build from Task 1. Requires QEMU/buildx locally (`docker buildx version`).
```bash
docker buildx version >/dev/null 2>&1 && \
  docker buildx build --platform linux/arm64 -f docker/Dockerfile.xlxd -t xlxd:arm64test . \
  || echo "buildx unavailable locally — the workflow runner provides it"
```
Expected: either a successful arm64 build, or the "buildx unavailable" note. If it builds for amd64 (Task 1) but FAILS for arm64 here, that is a real portability bug in the Dockerfile — STOP and report it (do not commit a workflow that will fail on arm64).

- [ ] **Step 4: Commit**

```bash
git add .github/workflows/docker.yml
git commit -m "ci: publish multi-arch xlxd + dashboard images to GHCR"
```

---

### Task 6: Final verification sweep

**Files:** none (verification only)

- [ ] **Step 1: All new files present and workflows valid**

```bash
ls .dockerignore docker/Dockerfile.xlxd docker/Dockerfile.dashboard docker/entrypoint-xlxd.sh docker-compose.yml .github/workflows/ci.yml .github/workflows/docker.yml
./actionlint .github/workflows/*.yml && echo "workflows lint clean"
docker compose config >/dev/null && echo "compose valid"
```
Expected: all files listed, workflows clean, compose valid.

- [ ] **Step 2: Both images build from a clean context**

```bash
docker build -f docker/Dockerfile.xlxd -t xlxd:localtest .
docker build -f docker/Dockerfile.dashboard -t xlxd-dashboard:localtest .
```
Expected: both succeed. (Skip with a recorded note if docker is unavailable.)

- [ ] **Step 3: End-to-end compose smoke test (best-effort)**

```bash
mkdir -p config && printf '[reflector]\ncallsign = xlx999\n' > config/xlxd.ini
# point compose at the locally-built images for this test
XLXD_IMAGE=xlxd:localtest docker compose up -d 2>/dev/null || docker compose up -d
sleep 8
docker compose ps
docker compose logs xlxd 2>&1 | grep -E 'Starting xlxd|Reflector XLX999|Error starting' | head
curl -fsS -o /dev/null -w "dashboard HTTP %{http_code}\n" http://localhost:8080/ || echo "dashboard curl failed"
docker compose down -v
```
Expected: xlxd container logs the startup/dump (and either full start with NET_RAW or the raw-socket stop without it); dashboard returns HTTP 200. Record exactly what happened. This step is best-effort: if the environment can't run containers, document it — do not fabricate.

- [ ] **Step 4: Confirm no secrets or hardcoded owner leaked**

```bash
grep -rn 'password\|secret\|token' .github/workflows/ | grep -vi 'secrets.GITHUB_TOKEN\|password: ' && echo "REVIEW above" || echo "no stray secrets"
grep -rn 'ghcr.io' .github/workflows/ docker-compose.yml
```
Expected: the only credential reference is `${{ secrets.GITHUB_TOKEN }}`; workflow image refs use `${{ steps.owner.outputs.owner }}` (not a hardcoded owner). `docker-compose.yml` may hardcode `ghcr.io/fossjunkie/...` as the published example — that's intended.

- [ ] **Step 5: Commit any fixes; Phase 2 done**

If steps surfaced fixes, commit them. Then Phase 2 is complete — proceed to Phase 3 (improvements inventory) or Phase 4 planning per the spec.

---

## Self-review notes

- **Spec coverage:** GHCR ✓ (docker.yml), xlxd image ✓ (Task 1), dashboard image ✓ (Task 2), ambed excluded ✓ (documented in README + only compile-checked in CI), amd64+arm64 ✓ (build-push platforms), compose ✓ (Task 3), CI compile+test+lint ✓ (Task 4), metadata tagging ✓ (Task 5).
- **ambed nuance:** the spec says CI should "compile … ambed"; because linking needs the proprietary `libftd2xx`, CI compile-checks objects only. This is called out explicitly in Task 4 so it isn't mistaken for a gap.
- **Owner not hardcoded** in workflows (uses `github.repository_owner` lowercased); the compose/README use `lx3jl` as the canonical published example, which operators change to their own if self-building.
- **No fabrication rule** repeated at every docker step so an executor without docker reports honestly instead of inventing output.
