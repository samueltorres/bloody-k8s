# bloody-k8s Reference

Full reference for CLI flags, keybindings, command palette commands, configuration, custom views, and security details. For an overview and install instructions, see the [README](../README.md).

## CLI Flags

| Flag | Short | Description |
| --- | --- | --- |
| `--demo` | | Run with built-in demo cluster (no Kubernetes cluster required) |
| `--bench` | | Run repeatable live-cluster and UI hot-path latency benchmark |
| `--check` | | Connect, run discovery & metrics probe, print summary, and exit |
| `--readonly`, `--read-only` | `-R` | Enforce read-only mode (blocks delete, scale, shell, edit, rollout, GitOps mutations) |
| `--write` | `-W` | Override config `read_only` / `readonly_contexts` for this session |
| `--kubeconfig <PATH>` | `-k` | Path to kubeconfig file |
| `--context <NAME>` | `-c` | Kubeconfig context to use |
| `--namespace <NS>` | `-n` | Initial namespace (default: all namespaces) |
| `--all-namespaces` | `-A` | Start in all-namespaces view |
| `--resource <KIND>` | `-r` | Initial resource (e.g. `pods`, `deploy`, `svc`, `no`, `ev`, `ks`, `crd`) |
| `--theme <NAME>` | `-t` | Theme family (see [Themes](#themes)) |
| `--appearance <MODE>` | | Appearance mode: `auto` (default), `dark`, or `light` (also `--light` / `--dark`) |
| `--config <PATH>` | | Path to config JSON (default: `~/.config/bloody-k8s/config.json`) |
| `--views <PATH>` | | Path to custom views/columns JSON (merged with config) |
| `--version` | `-V` | Print version and exit |
| `--help` | `-h` | Show CLI help text |

Subcommands:
- `bloody-k8s info` — Print runtime and config diagnostics.
- `bloody-k8s completion <zsh|bash|fish>` — Generate shell completions.

---

## Keybindings

Press `?` inside `bloody-k8s` to open the filterable keybinding overlay at any time.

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
| `X` | Incident diagnostics (root-cause analysis) |
| `!` | Cluster-wide incident triage (`Enter` diagnoses, `t` jumps to table) |
| `R` | Resource relations graph (`Enter` jumps to target) |
| `o` / `O` | Rollout restart (Deploy/Sts/Ds) / Deployment rollout history |
| `B` / `D` | Bookmark baseline snapshot / Open snapshot diff |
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

---

## Command Palette (`:`)

Type `:` followed by any Kubernetes resource name, short name, or CRD (e.g. `:pods`, `:deploy`, `:svc`, `:no`, `:ev`, `:ks`, `:hr`, `:app`), or a built-in command:

| Command | Description |
| --- | --- |
| `:ctx` / `:ns` / `:all` | Open context picker / namespace picker / switch to all namespaces |
| `:triage` (`:incidents`, `:inc`) | Open cluster-wide incident triage |
| `:rel` (`:relations`) | Open resource relations graph |
| `:restart` / `:rollout` | Trigger rollout restart / open Deployment revision history |
| `:bookmark [label]` / `:diff` | Capture baseline snapshot / open snapshot diff |
| `:pin [name]` / `:unpin <slot\|name>` / `:pins` | Save, remove, or list `1`–`9` view pins |
| `:reconcile` (`:rec`) / `:reconcile-source` (`:recs`) | Trigger Flux/Argo reconciliation (optionally with source) |
| `:wide` | Toggle wide columns |
| `:col add NAME PATH [type]` | Add a custom column to the active resource view |
| `:theme [name]` | Open theme picker or switch directly (e.g. `:theme catppuccin`) |
| `:light` / `:dark` / `:auto` | Switch appearance mode (or `:appearance <mode>`) |
| `:readonly` (`:ro`) | Toggle read-only guardrail |

---

## Themes

All **14** theme families include Dark and Light palettes (28 total) and persist automatically to `~/.config/bloody-k8s/config.json`:

`charm` · `catppuccin` · `tokyo-night` · `rose-pine` · `kanagawa` · `dracula` · `nord` · `gruvbox` · `everforest` · `one-dark` · `monokai-pro` · `ayu` · `solarized` · `vesper`

In `auto` mode (the default), `bloody-k8s` detects terminal/OS appearance via OSC 11 / DEC 2031 background events, `COLORFGBG`, and macOS `AppleInterfaceStyle`.

---

## Configuration

### `~/.config/bloody-k8s/config.json`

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

Custom views support RFC 6901 JSON Pointer paths (`/status/notAfter`), dot-separated paths (`.spec.nodeName`), condition extraction (`type: "condition"`), formatters (`image-tag`, `cpu`, `memory`), typed sorting (`text`, `number`, `quantity`, `time`, `condition`, `status`), and wide-only columns. Sibling `views.json` is merged automatically with `config.json`, or pass `--views <PATH>`.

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

## Security & Architecture Notes

- **Transport** — HTTP/2 multiplexed `libcurl` connection pool with gzip compression, server-side `Table` streaming, and stale-while-revalidate disk cache under `~/.cache/bloody-k8s/<ctx>/`.
- **Read-Only Guardrail** — `--readonly` (`-R`) or `:readonly` blocks every mutating action (`delete`, `scale`, `shell`, `edit`, `rollout restart`, GitOps `suspend` / `reconcile`).
- **In-Memory Secret Decoding** — `Secret` values stay masked by default. Pressing `x` decodes strictly in memory with a `DECODED (in-memory)` indicator and binary-safe rendering (`<binary N bytes>`).
- **Disk Cache Exclusions** — Local cold-start snapshots explicitly exclude `Secret` objects and Helm storage/releases.
- **In-Memory mTLS** — Client certificates, private keys, and CA bundles from kubeconfig are passed directly to `libcurl` as in-memory PEM blobs without creating temp files on disk.
