# Changelog

All notable changes to `bloody-k8s` will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [0.2.2] - 2026-12-30

### Changed
- **Blood `0.0.28` and `kube-blood` `v0.1.4`**: pinned toolchain `0.0.28` across `package.blood` and CI/Release workflows, updated `package.lock`, removed the unused `http.tls` grant, and migrated `tui.Color`, `terminal.ColorDepth`, and `tui.TextAlign` to `ui.tokens` / `std.sys`.
- **Simplified `libcurl` wrapper**: removed the legacy `/tmp/bk8s-tls-XXXXXX` temp-file fallback and redundant `bk8s_pool_free`/`read_c_buf_all` helpers, shared header parsing in `c/k8s_curl.c`, honored `req.timeout` in `mtls_client.blood`, and added `free_all_live` cleanup in `bench.blood`.
- **Blood stdlib replacements**: replaced hand-rolled Base64, ASCII case/repeat, and RFC3339 helpers with `std.enc`, `std.text`, and `std.time.parse_rfc3339`.

### Fixed
- **In-memory mTLS blob detection (`c/k8s_curl.c`)**: switched `#ifdef CURLOPT_*_BLOB` / `#ifdef CURLOPT_PROTOCOLS_STR` guards (always false for enum constants) to `CURL_AT_LEAST_VERSION(...)`, keeping mTLS credentials strictly in memory and removing the `CURLOPT_PROTOCOLS` deprecation warning.

## [0.2.1] - 2026-12-24

### Added
- **Mouse wheel scrolling**: the wheel moves the table selection and picker cursors one row per notch, and scrolls YAML / Describe / Logs / Diagnostics three lines per notch (scrolling up in Logs pauses follow mode, the same as `k`). Configurable via `mouse_scroll` in `config.json` (default `true`).

## [0.2.0] - 2026-12-23

### Added
- **Fault-Only Toggle (`Ctrl+Z` / `:faults`) & Structured Filter Grammar (`/`)**:
  - One-key toggle hiding healthy rows (`[FAULTS]` header pill) to focus instantly on crashing, degraded, or pending resources.
  - Structured `/` filter expressions supporting AND terms, `!negation` (`!Running`, `!kube-system`), `/pattern/` alternation/anchors, and typed column predicates (`restarts>3`, `age>1d`, `cpu>100m`, `mem>256Mi`, `ns=prod`, `status!=Running`).
- **Live CPU & Memory Metrics (`metrics.k8s.io/v1beta1`)**:
  - Background `PodMetrics` and `NodeMetrics` polling displaying sortable `CPU` and `MEM` columns with color-coded thresholds (and realistic metrics in `--demo` mode; gracefully hidden/dashed when `metrics-server` is absent).
- **Background Port-Forwards (`f` / `F` / `:pf`)**:
  - Press `f` on Pods, Services, Deployments, StatefulSets, DaemonSets, or ReplicaSets to pick from declared container/service ports and launch non-blocking background `kubectl port-forward` sessions (`[PF:N]` header pill), managed in `:pf` (`F`) with clean teardown on exit.
- **Interactive Pod Shell (`E` / `:shell`) & Live Manifest Edit (`e` / `:edit`)**:
  - Cleanly suspends raw/alt-screen mode to run `kubectl exec -it` (respecting `kubectl.kubernetes.io/default-container`) or `kubectl edit` in `$EDITOR`, restoring the TUI seamlessly on exit (blocked in read-only mode).
- **CRD Drill-Down (`Enter` on `CustomResourceDefinition`)**:
  - Pressing `Enter` on any CRD dynamically registers its preferred storage/served version and drills straight into listing its custom resources (`Backspace` jumps back).
- **Per-Context Read-Only Policies (`readonly_contexts`) & `--write` Override**:
  - Glob patterns in `config.json` (e.g. `"readonly_contexts": ["prod-*", "*eks-prod*"]`) automatically enforce read-only mode on matching contexts (including across live context switches), with `--write` / `-W` for explicit single-session override.
- **Headless CLI Commands & Filterable Help**:
  - Added `--check` (connectivity, discovery & metrics probe), `info` (runtime/config/cache diagnostics), `completion <zsh|bash|fish>`, `--version` / `-V`, and live `/` filtering inside the `?` Help modal.

## [0.1.1] - 2026-12-23

### Fixed
- **EKS / Kubernetes `/log` HTTP 406 Not Acceptable**: Override the `Accept` header on pod and multi-pod workload log requests to `application/json, */*` (matching `kubectl logs`) instead of strict `text/plain`, fixing log fetching on Amazon EKS and clusters enforcing serializer media-type negotiation.

## [0.1.0] - 2026-12-23

Initial public release of `bloody-k8s`, a native Kubernetes TUI written in [Blood](https://github.com/anomalyco/blood).

### Added
- **Core TUI & Navigation**:
  - Zero-GC native terminal UI with Vim-style navigation (`j`/`k`, `g`/`G`, `H`/`M`/`L`, `Ctrl+D`/`U`, `Ctrl+F`/`B`), live `/` filtering, fuzzy `:` command palette, context picker (`c`), namespace picker (`n`/`0`), multi-row bulk selection (`Space`/`v`), sorting (`s`/`S`), and wide columns (`w`).
  - Automatic navigation breadcrumb history (`Ctrl+O` / `Backspace` back, `Ctrl+I` / `>` forward) and persistent saved view pins (`1`–`9`, `:pin`, `:unpin`, `:pins`).
  - Built-in realistic `--demo` cluster mode requiring no live Kubernetes cluster.
- **Transport & Performance**:
  - Native `libcurl` HTTP/2 keep-alive connection pool with gzip compression and in-memory PEM mTLS (`c/k8s_curl.c`).
  - Server-side `Table` streaming and parallel multi-GET prewarming.
  - Stale-while-revalidate disk snapshot cache (`~/.cache/bloody-k8s/<ctx>/`) for instant cold-start rendering.
  - Built-in `--bench` latency profiler breaking down kubeconfig, network, JSON decode, row projection, and frame paint timings.
- **Incident Diagnostics & Cluster Triage**:
  - Deterministic Incident Diagnostics (`X`) surfacing root causes, severity, and remediation across workloads, pods, and GitOps resources.
  - Cluster-Wide Triage (`!` / `:triage`) ranking unhealthy resources (`Failing` → `Degraded` → `Progressing`) with one-key jump to diagnostics.
  - Multi-Hop Blast-Radius Relations (`R` / `:rel`) with live health badges and dependency traversal (e.g. `Ingress → Service → Pods → Node`, `GitRepository → Kustomization → Deployment → Pods`).
- **Logs, Rollouts & Time-Travel Diff**:
  - Single-pod and multi-pod workload logs (`l` on Pods, Deployments, StatefulSets, DaemonSets, ReplicaSets, and Services) with follow (`s`), container cycling (`c`), previous crash logs (`p`), structured JSON pretty-printing (`J`), regex/text filter (`/`), match stepping (`n`/`N`), and severity filters (`e`/`w`/`a`).
  - Rollout restart (`o` / `:restart`) for Deployments, StatefulSets, and DaemonSets, plus Deployment `ReplicaSet` revision history (`O` / `:rollout`).
  - Snapshot Time-Travel Diff (`B` / `:bookmark` and `D` / `:diff`) highlighting added (`+`), removed (`-`), and modified (`~`) resources with cell-level `before → after` diffs.
- **GitOps, Helm & Custom Views**:
  - Native Flux CD (`*.toolkit.fluxcd.io`) and Argo CD (`argoproj.io`) support including reconcile (`a`), reconcile with source (`A`), and suspend/resume (`t`).
  - Native Helm v3 release inspection.
  - Custom columns and views via `~/.config/bloody-k8s/views.json`, `--views`, and interactive `:col add NAME PATH [type]` supporting RFC 6901 JSON Pointer, dot paths, conditions, and typed sorting.
- **Themes & Appearance**:
  - 14 built-in theme families (28 Dark + Light palettes) with live OS/terminal `Auto` light/dark detection, interactive `T` theme picker, and persistent `~/.config/bloody-k8s/config.json`.
- **Security & Guardrails**:
  - `--readonly` / `-R` / `:readonly` guardrail blocking all mutating operations.
  - Safe in-memory Secret base64 decode toggle (`x`) in YAML/Describe views with binary-safe fallback; Secrets and Helm storage are strictly excluded from disk cache snapshots.
  - Quick clipboard copy for resource references (`C`) and equivalent `kubectl` commands (`K`).
