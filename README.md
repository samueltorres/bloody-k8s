<div align="center">
  <img src="docs/assets/logo.svg" alt="bloody-k8s logo" width="136" height="136" />
  <h1>bloody-k8s</h1>
  <p><strong>A fast, native Kubernetes TUI written in <a href="https://github.com/anomalyco/blood">Blood</a> — zero GC, HTTP/2 mTLS, built-in incident diagnostics, cluster triage, and GitOps control.</strong></p>

  <p>
    <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/language-Blood-d946ef?style=flat-square" alt="Blood" /></a>
    <a href="https://kubernetes.io"><img src="https://img.shields.io/badge/kubernetes-v1.24%2B-326ce5?style=flat-square&logo=kubernetes&logoColor=white" alt="Kubernetes" /></a>
    <a href="CHANGELOG.md"><img src="https://img.shields.io/badge/release-v0.2.0-10b981?style=flat-square" alt="Release v0.2.0" /></a>
    <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-f59e0b?style=flat-square" alt="License: MIT" /></a>
  </p>

  <img src="docs/demos/overview.gif" alt="bloody-k8s overview demo: browsing pods, live filtering, fuzzy command palette, and theme switching" width="900" />
</div>

---

## See It In Action

All demos below were recorded directly against `./bloody_k8s --demo` using [VHS](https://github.com/charmbracelet/vhs) ([`docs/demos/`](docs/demos/)).

### Cluster-Wide Triage (`!`) & Incident Diagnostics (`X`)
Rank failing and degraded workloads across namespaces, then jump straight into deterministic root-cause analysis and back with `Backspace`.

![Cluster-wide triage and incident diagnostics demo](docs/demos/triage-diagnostics.gif)

### Multi-Hop Blast-Radius Relations (`R`) & Multi-Pod Workload Logs (`l` / `J`)
Trace end-to-end dependency graphs (`Deployment → Pods → Node`, `Ingress → Service → Pods`, `GitRepository → Kustomization → Deployment`) and stream JSON pretty-printed logs across matching pods.

![Multi-hop relations and workload logs demo](docs/demos/relations-logs.gif)

### Safe In-Memory Secret Decode (`x`) & Snapshot Time-Travel Diff (`B` / `D`)
Secrets stay masked by default and decode strictly in memory; bookmark any table (`B`) before a change and inspect exact cell-level `before → after` diffs (`D`).

![Safe secret decode and snapshot diff demo](docs/demos/secrets-diff.gif)

---

## Why `bloody-k8s`?

- **Zero-GC Native Binary** — Compiled directly to native machine code via Blood + LLVM. Instant startup, crisp frame pacing, and predictable memory usage.
- **HTTP/2 Multiplexed `libcurl` Transport** — Persistent HTTP/2 keep-alive pool with gzip compression, in-memory PEM mTLS, server-side `Table` streaming, and instant stale-while-revalidate disk-cached startup (`~/.cache/bloody-k8s/<ctx>/`).
- **Deterministic Incident Diagnostics (`X`)** — One keypress runs structured root-cause analysis on any unhealthy Pod, Workload, or GitOps resource and explains *why* it is failing.
- **Cluster-Wide Triage (`!`)** — Scans cached resources across namespaces and ranks incidents by health (`Failing` → `Degraded` → `Progressing`) so you can jump straight to the fire.
- **Multi-Hop Blast-Radius Relations (`R`)** — Interactive dependency tree with live health badges tracing end-to-end paths like `Ingress → Service → Pods → Node` and `GitRepository → Kustomization → Deployment → Pods`.
- **Safe In-Memory Secret Decoding (`x`)** — Secrets stay masked by default; toggle decoded view strictly in memory with UTF-8/binary safety, plus one-key copy for `ns/name` (`C`) and equivalent `kubectl` commands (`K`).
- **Multi-Pod Workload Logs (`l`)** — Stream and inspect logs from a single Pod or merged across all matching pods of a `Deployment`, `StatefulSet`, `DaemonSet`, `ReplicaSet`, or `Service` — with container cycling (`c`), previous crash logs (`p`), JSON pretty-printing (`J`), follow (`s`), and level filters (`e`/`w`/`a`).
- **Rollout Control & Revision History (`o` / `O`)** — Trigger rolling restarts on Deployments/StatefulSets/DaemonSets and inspect Deployment `ReplicaSet` revision history with image tags and active markers.
- **Snapshot Time-Travel Diff (`B` / `D`)** — Bookmark the current table state before a deploy, then diff live state against your baseline with cell-level `before → after` changes.
- **Custom Views & Columns** — Define JSON Pointer (RFC 6901), dot-path, or condition columns in `views.json` or interactively via `:col`.
- **GitOps & Helm Native** — First-class Flux CD (`*.toolkit.fluxcd.io`) and Argo CD (`argoproj.io`) actions (reconcile, reconcile with source, suspend/resume) plus native Helm v3 release inspection.
- **14 Built-In Theme Families (28 Palettes)** — Every theme ships with both Dark and Light variants and follows your OS/terminal background automatically.

---

## Installation

### Homebrew (macOS & Linux)

```bash
brew install samueltorres/tap/bloody-k8s
```

### One-Line Installer (macOS arm64, Linux x86_64 & arm64)

Downloads the latest prebuilt binary from [GitHub Releases](https://github.com/samueltorres/bloody-k8s/releases), verifies its `SHA256SUMS.txt` checksum, and installs to `~/.local/bin/bloody-k8s`:

```bash
curl -fsSL https://raw.githubusercontent.com/samueltorres/bloody-k8s/main/install.sh | sh
```

Pin a specific version or custom directory:

```bash
VERSION=v0.1.0 INSTALL_DIR=/usr/local/bin curl -fsSL https://raw.githubusercontent.com/samueltorres/bloody-k8s/main/install.sh | sh
```

### Prebuilt Archives

Grab the tarball for your platform directly from [GitHub Releases](https://github.com/samueltorres/bloody-k8s/releases):
- `bloody-k8s-vX.Y.Z-darwin-arm64.tar.gz` (macOS 15+ Apple Silicon)
- `bloody-k8s-vX.Y.Z-linux-x86_64.tar.gz` (Linux x86_64, glibc 2.35+)
- `bloody-k8s-vX.Y.Z-linux-arm64.tar.gz` (Linux arm64, glibc 2.35+)

---

## Quick Start

### Try it instantly (no cluster required)

`bloody-k8s` ships with a realistic built-in demo cluster complete with failing pods, Flux/Argo GitOps resources, secrets, events, and rollout history:

```bash
bloody-k8s --demo
```

### Connect to a live cluster

```bash
# Use current kubeconfig context (all namespaces)
bloody-k8s

# Open production context in read-only mode, starting on Deployments
bloody-k8s --context prod-eu-west --namespace payments --resource deploy --readonly

# Benchmark kubeconfig, API roundtrip, JSON decode, projection & paint latency
bloody-k8s --bench
```

### CLI Flags

| Flag | Short | Description |
| --- | --- | --- |
| `--demo` | | Run with built-in realistic demo cluster (no Kubernetes cluster required) |
| `--bench` | | Run repeatable live-cluster + UI hot-path latency benchmark |
| `--check` | | Connect, run discovery & metrics probe, print summary, and exit (headless) |
| `--readonly`, `--read-only` | `-R` | Enforce read-only mode (blocks delete, scale, shell, edit, rollout, GitOps mutations) |
| `--write` | `-W` | Override config `read_only` / `readonly_contexts` for this session |
| `--kubeconfig <PATH>` | `-k` | Path to kubeconfig file |
| `--context <NAME>` | `-c` | Kubeconfig context to use |
| `--namespace <NS>` | `-n` | Initial namespace (default: all namespaces) |
| `--all-namespaces` | `-A` | Start in all-namespaces view |
| `--resource <KIND>` | `-r` | Initial resource (e.g. `pods`, `deploy`, `svc`, `no`, `ev`, `ks`, `crd`) |
| `--theme <NAME>` | `-t` | Theme family (see [Themes](#themes--custom-views)) |
| `--appearance <MODE>` | | Appearance mode: `auto` (default), `dark`, or `light` (also `--light` / `--dark`) |
| `--config <PATH>` | | Path to config JSON (default: `~/.config/bloody-k8s/config.json`) |
| `--views <PATH>` | | Path to custom views/columns JSON (merged with config) |
| `--version` | `-V` | Print version and exit |
| `--help` | `-h` | Show CLI help text |

Subcommands: `bloody-k8s info` (runtime/config diagnostics), `bloody-k8s completion <zsh|bash|fish>` (shell completions).

---

## Keybindings & Command Palette

### Global & Navigation

| Key | Action |
| --- | --- |
| `j` / `k` | Move selection down / up |
| `g` / `G` | Jump to top / bottom of table |
| `H` / `M` / `L` | Jump to top / middle / bottom of viewport |
| `Ctrl+D` / `Ctrl+U` | Scroll half-page down / up |
| `Ctrl+F` / `Ctrl+B` | Scroll full page down / up |
| `:` | Open fuzzy command palette (`Ctrl+J/K/N/P` move, `Ctrl+W` word, `Ctrl+U` clear) |
| `/` | Structured live filter (`!neg`, `/regex/`, `restarts>3`, `age>1d`, `cpu>100m`, `ns=prod`) |
| `Ctrl+Z` | Toggle fault-only filter (hide healthy rows, show `[FAULTS]` pill) |
| `n` / `0` | Namespace picker / All namespaces |
| `c` | Switch Kubernetes context |
| `Ctrl+O` / `Backspace` | Jump back in navigation history |
| `Ctrl+I` / `>` | Jump forward in navigation history |
| `1`–`9` | Jump to saved view pin |
| `T` | Theme & Auto/Light/Dark picker (`Tab` cycles appearance mode) |
| `r` | Refresh current view |
| `?` | Toggle filterable keybindings help overlay (`/` filters inside Help) |
| `q` / `Ctrl+C` | Quit |

### Resource Actions & Inspection

| Key | Action |
| --- | --- |
| `y` / `Enter` | View YAML manifest (`Enter` on a CRD drills down into its custom resources) |
| `d` | Describe resource |
| `l` | Pod or multi-pod Workload logs |
| `f` / `F` | Port-forward picker (Pod/Svc/Workload) / Active port-forwards (`:pf`) |
| `E` / `e` | Interactive Pod shell (`:shell`) / Edit live manifest in `$EDITOR` (`:edit`) |
| `x` | Toggle in-memory base64 decode (on `Secret` YAML/Describe) |
| `X` | Deterministic Incident Diagnostics (root-cause analysis) |
| `!` | Cluster-wide Incident Triage (`Enter` diagnoses, `t` jumps to table) |
| `R` | Multi-hop Resource Relations graph (`Enter` jumps to target) |
| `o` / `O` | Rollout restart (Deploy/Sts/Ds) / Deployment rollout history |
| `B` / `D` | Bookmark baseline snapshot / Open snapshot time-travel diff |
| `C` / `K` | Copy `ns/name` reference / Copy equivalent `kubectl` command |
| `s` / `S` | Cycle sort column / Flip sort direction |
| `w` | Toggle wide columns |
| `Space` / `v` | Toggle bulk row mark / Clear marks |
| `+` / `-` | Scale Deployment / StatefulSet / ReplicaSet |
| `Ctrl+X` / `Del` | Delete selected resource(s) (with confirmation) |
| `t` | Suspend / resume Flux or Argo GitOps resource |
| `a` / `A` | Reconcile GitOps resource / Reconcile with source |

### Logs View

| Key | Action |
| --- | --- |
| `s` | Toggle live follow |
| `c` | Cycle container (including `initContainers`) |
| `p` | Toggle `--previous` terminated container logs |
| `J` | Toggle structured JSON log pretty-printing |
| `/` | Filter log lines |
| `f` | Switch filter mode |
| `n` / `N` | Next / previous search match |
| `e` / `w` / `a` | Filter by level: errors / warnings / all |

### Command Palette (`:`)

Type `:` followed by any Kubernetes resource name, short name, or CRD (e.g. `:pods`, `:deploy`, `:svc`, `:no`, `:ev`, `:ks`, `:hr`, `:app`), or any built-in command:

| Command | Description |
| --- | --- |
| `:ctx` / `:ns` / `:all` | Open context picker / namespace picker / switch to all namespaces |
| `:triage` (`:incidents`, `:inc`) | Open cluster-wide incident triage |
| `:rel` (`:relations`) | Open multi-hop resource relations graph |
| `:restart` / `:rollout` | Trigger rollout restart / open Deployment revision history |
| `:bookmark [label]` / `:diff` | Capture baseline snapshot / open snapshot time-travel diff |
| `:pin [name]` / `:unpin <slot\|name>` / `:pins` | Save, remove, or list `1`–`9` view pins |
| `:reconcile` (`:rec`) / `:reconcile-source` (`:recs`) | Trigger Flux/Argo reconciliation (optionally with source) |
| `:wide` | Toggle wide columns |
| `:col add NAME PATH [type]` | Add a custom column to the active resource view |
| `:theme [name]` | Open theme picker or switch directly (e.g. `:theme catppuccin`) |
| `:light` / `:dark` / `:auto` | Switch appearance mode (or `:appearance <mode>`) |
| `:readonly` (`:ro`) | Toggle read-only guardrail |

---

## Themes & Custom Views

### Built-in Theme Families

All **14** theme families include hand-tuned **Dark** and **Light** palettes (28 palettes total) and persist automatically to `~/.config/bloody-k8s/config.json`:

`charm` · `catppuccin` · `tokyo-night` · `rose-pine` · `kanagawa` · `dracula` · `nord` · `gruvbox` · `everforest` · `one-dark` · `monokai-pro` · `ayu` · `solarized` · `vesper`

In `auto` mode (the default), `bloody-k8s` detects your terminal/OS appearance via live OSC 11 / DEC 2031 background events, `COLORFGBG`, and macOS `AppleInterfaceStyle`.

### Configuration (`~/.config/bloody-k8s/config.json`)

```json
{
  "theme": "tokyo-night",
  "appearance": "auto",
  "read_only": false,
  "default_namespace": "payments",
  "default_resource": "pods",
  "pins": [
    { "name": "prod-pods", "resource": "pods", "namespace": "payments", "filter": "" }
  ]
}
```

### Custom Views (`~/.config/bloody-k8s/views.json`)

Custom views support RFC 6901 JSON Pointer paths (`/status/notAfter`), dot-separated paths (`.spec.nodeName`), condition extraction (`type: "condition"`), formatters (`image-tag`, `cpu`, `memory`), typed sorting (`text`, `number`, `quantity`, `time`, `condition`, `status`), and wide-only columns. Sibling `views.json` is automatically merged with `config.json`, or pass `--views <PATH>`.

```json
{
  "views": {
    "v1/pods": {
      "sort": "NAME:asc",
      "replace": false,
      "columns": [
        {
          "name": "IMAGE",
          "path": "/spec/containers/0/image",
          "type": "text",
          "format": "image-tag"
        },
        {
          "name": "NODE",
          "path": ".spec.nodeName",
          "type": "text",
          "wide": true
        }
      ]
    },
    "cert-manager.io/v1/certificates": {
      "sort": "EXPIRES:asc",
      "columns": [
        { "name": "READY", "path": "Ready", "type": "condition" },
        { "name": "EXPIRES", "path": "/status/notAfter", "type": "time" }
      ]
    }
  }
}
```

---

## Security & Read-Only Safety

- **Read-Only Guardrail** — Start with `--readonly` (`-R`) or toggle `:readonly` at runtime to block every mutating action (`delete`, `scale`, `rollout restart`, GitOps `suspend` / `reconcile`).
- **In-Memory-Only Secret Decoding** — `Secret` values remain base64-encoded/masked by default. Pressing `x` decodes values strictly in memory with a prominent `DECODED (in-memory)` indicator and binary-safe rendering (`<binary N bytes>`).
- **Disk Cache Secret Exclusion** — Local cold-start snapshots under `~/.cache/bloody-k8s/<ctx>/` explicitly exclude `Secret` objects and Helm storage/releases; sensitive payloads are never written to disk.
- **In-Memory mTLS PEM Blobs** — Client certificates, private keys, and CA bundles from kubeconfig are passed directly to `libcurl` via in-memory PEM blobs — no temporary credential files are created on disk.

---

## Building from Source

### Prerequisites

- **[Blood toolchain](https://github.com/anomalyco/blood)**:
  ```bash
  curl -fsSLO https://github.com/anomalyco/blood/raw/HEAD/tools/install/install.sh && sh install.sh
  export PATH="$HOME/.blood/bin:$PATH"
  ```
- **Clang 16+**
- **`libcurl` development headers**:
  - **macOS (`arm64`)**: Included with Xcode Command Line Tools (`xcode-select --install`).
  - **Linux (`x86_64` / `arm64`, Ubuntu/Debian)**:
    ```bash
    sudo apt-get update && sudo apt-get install -y libcurl4-openssl-dev clang
    ```

### Build, Test & Benchmark

```bash
# Type-check & lint
blood check
blood lint

# Run unit & TUI integration test suite
blood test

# Build native binary (outputs ./bloody_k8s)
blood build

# Run in demo mode
./bloody_k8s --demo

# Run live-cluster + UI hot-path latency benchmark
./bloody_k8s --bench
```

---

## License

MIT — see [LICENSE](LICENSE).
