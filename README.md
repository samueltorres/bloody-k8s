<div align="center">
  <img src="docs/assets/logo.svg" alt="bloody-k8s logo" width="120" height="120" />
  <h1>bloody-k8s</h1>
  <p><strong>A fast, native Kubernetes TUI written in <a href="https://github.com/anomalyco/blood">Blood</a>.</strong></p>

  <p>
    <a href="https://samueltorres.github.io/bloody-k8s/"><img src="https://img.shields.io/badge/website-samueltorres.github.io%2Fbloody--k8s-f43f5e?style=flat-square" alt="Website" /></a>
    <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/language-Blood-d946ef?style=flat-square" alt="Blood" /></a>
    <a href="https://kubernetes.io"><img src="https://img.shields.io/badge/kubernetes-v1.24%2B-326ce5?style=flat-square&logo=kubernetes&logoColor=white" alt="Kubernetes" /></a>
    <a href="CHANGELOG.md"><img src="https://img.shields.io/badge/release-v0.2.1-10b981?style=flat-square" alt="Release v0.2.1" /></a>
    <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-f59e0b?style=flat-square" alt="License: MIT" /></a>
  </p>

  <p><a href="https://samueltorres.github.io/bloody-k8s/">Website &amp; Interactive Tour</a> &middot; <a href="docs/reference.md">Reference Docs</a> &middot; <a href="https://github.com/samueltorres/bloody-k8s/releases">Releases</a></p>

  <img src="docs/demos/overview.gif" alt="bloody-k8s overview demo" width="900" />
</div>

---

`bloody-k8s` is a terminal UI for exploring and operating Kubernetes clusters without the lag. It compiles to a single native binary with no garbage collector, connects directly over HTTP/2 mTLS, and helps you go from "something is broken" to the root cause in a couple of keystrokes.

## Highlights

- **Fast and lightweight** — Native binary with instant startup and local disk caching for snappy reloads.
- **Built for debugging** — Cluster-wide triage (`!`), root-cause diagnostics (`X`), and dependency graphs (`R`) out of the box.
- **Everyday cluster ops** — Multi-pod logs, port-forwarding, interactive shells, manifest editing, scaling, and rollouts.
- **GitOps & Helm ready** — First-class support for Flux CD, Argo CD, and Helm v3 releases.
- **Customizable** — 14 built-in theme families (dark & light, auto-detected), saved pins, and custom columns.

## Install

**Homebrew (macOS & Linux)**

```bash
brew install samueltorres/tap/bloody-k8s
```

**One-line installer (macOS arm64, Linux x86_64 & arm64)**

```bash
curl -fsSL https://raw.githubusercontent.com/samueltorres/bloody-k8s/main/install.sh | sh
```

You can also grab prebuilt tarballs directly from [GitHub Releases](https://github.com/samueltorres/bloody-k8s/releases).

## Quick Start

Try it immediately with the built-in demo cluster (no Kubernetes cluster needed):

```bash
bloody-k8s --demo
```

Or connect to your current kubeconfig context:

```bash
bloody-k8s

# Open a specific context and namespace in read-only mode
bloody-k8s --context prod-eu-west --namespace payments --readonly
```

Run `bloody-k8s --help` or see the [full reference](docs/reference.md#cli-flags) for all CLI flags and subcommands.

## A Quick Look

All demos are recorded directly against `./bloody_k8s --demo` with [VHS](https://github.com/charmbracelet/vhs).

**Triage & diagnostics** — Rank unhealthy workloads across namespaces and jump into root-cause analysis.

![Cluster-wide triage and incident diagnostics demo](docs/demos/triage-diagnostics.gif)

**Relations & workload logs** — Trace dependencies between resources and stream merged logs across pods.

![Multi-hop relations and workload logs demo](docs/demos/relations-logs.gif)

**Secrets & snapshot diffs** — Decode secrets strictly in memory and diff live tables against a saved baseline.

![Safe secret decode and snapshot diff demo](docs/demos/secrets-diff.gif)

## Essential Keys

Press `?` anywhere in the app to open the searchable keybinding list.

| Key | Action |
| --- | --- |
| `j` / `k` | Move selection down / up |
| `:` | Open command palette (jump to any resource or command) |
| `/` | Filter table (`!neg`, `/regex/`, `restarts>3`, `ns=prod`) |
| `Enter` / `y` | View YAML (or drill into a CRD) |
| `d` | Describe resource |
| `l` | View pod or workload logs |
| `!` / `X` | Cluster triage / Incident diagnostics |
| `R` | View resource relations |
| `n` / `c` | Switch namespace / context |
| `T` | Switch theme and appearance |
| `q` | Quit |

See [docs/reference.md](docs/reference.md) for the complete keybinding table, command palette commands, themes, and configuration schema.

## Safe by Default

- **Read-only mode** — Start with `--readonly` (`-R`) or toggle `:readonly` to block all mutating actions.
- **In-memory secrets** — Secrets stay masked by default; decoding (`x`) happens only in memory and never touches disk.
- **No cached secrets** — The local cold-start cache excludes `Secret` objects and Helm releases, and mTLS credentials are passed in memory without temp files.

## Building from Source

Requires the [Blood toolchain](https://github.com/anomalyco/blood), Clang 16+, and `libcurl` development headers (`libcurl4-openssl-dev` on Debian/Ubuntu; included with Xcode CLT on macOS).

```bash
blood check && blood test
blood build
./bloody_k8s --demo
```

## License

MIT — see [LICENSE](LICENSE).
