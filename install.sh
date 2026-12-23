#!/bin/sh
set -eu

REPO="samueltorres/bloody-k8s"
BIN_NAME="bloody-k8s"
INSTALL_DIR="${INSTALL_DIR:-$HOME/.local/bin}"
VERSION="${VERSION:-latest}"

say() {
  printf '%s\n' "$*" >&2
}

fail() {
  say "error: $*"
  exit 1
}

need_cmd() {
  command -v "$1" >/dev/null 2>&1 || fail "required command not found: $1"
}

detect_target() {
  os="$(uname -s)"
  arch="$(uname -m)"
  case "$os:$arch" in
    Darwin:arm64)  printf '%s' "darwin-arm64" ;;
    Linux:x86_64)  printf '%s' "linux-x86_64" ;;
    Linux:aarch64|Linux:arm64) printf '%s' "linux-arm64" ;;
    *)
      fail "unsupported platform: $os $arch (supported: macOS arm64, Linux x86_64, Linux arm64)"
      ;;
  esac
}

resolve_version() {
  if [ "$VERSION" != "latest" ]; then
    case "$VERSION" in
      v*) printf '%s' "$VERSION" ;;
      *)  printf 'v%s' "$VERSION" ;;
    esac
    return
  fi

  # Follow the GitHub Releases /latest redirect to extract the tag name without needing jq or API tokens.
  effective_url="$(curl -fsSL -o /dev/null -w '%{url_effective}' "https://github.com/$REPO/releases/latest")" \
    || fail "failed to resolve latest release from github.com/$REPO"
  tag="${effective_url##*/}"
  [ -n "$tag" ] && [ "$tag" != "latest" ] || fail "could not determine latest release tag from $effective_url"
  printf '%s' "$tag"
}

verify_sha256() {
  sums_file="$1"
  archive_name="$2"
  expected="$(grep "  $archive_name\$" "$sums_file" || true)"
  [ -n "$expected" ] || fail "checksum entry for $archive_name not found in SHA256SUMS.txt"
  printf '%s\n' "$expected" > "$tmp/archive.sha256"
  if command -v sha256sum >/dev/null 2>&1; then
    (cd "$tmp" && sha256sum -c archive.sha256 >/dev/null) || fail "SHA-256 verification failed for $archive_name"
  elif command -v shasum >/dev/null 2>&1; then
    (cd "$tmp" && shasum -a 256 -c archive.sha256 >/dev/null) || fail "SHA-256 verification failed for $archive_name"
  else
    fail "neither sha256sum nor shasum found to verify archive checksum"
  fi
}

main() {
  need_cmd curl
  need_cmd tar

  target="$(detect_target)"
  tag="$(resolve_version)"
  archive="${BIN_NAME}-${tag}-${target}.tar.gz"
  base_url="https://github.com/${REPO}/releases/download/${tag}"

  tmp="$(mktemp -d "${TMPDIR:-/tmp}/${BIN_NAME}.XXXXXX")"
  cleanup() {
    rc=$?
    rm -rf "$tmp"
    return "$rc"
  }
  trap cleanup EXIT INT TERM

  say "Downloading ${BIN_NAME} ${tag} (${target})..."
  curl -fsSL "${base_url}/${archive}" -o "${tmp}/${archive}" \
    || fail "failed to download ${base_url}/${archive}"
  curl -fsSL "${base_url}/SHA256SUMS.txt" -o "${tmp}/SHA256SUMS.txt" \
    || fail "failed to download ${base_url}/SHA256SUMS.txt"

  verify_sha256 "${tmp}/SHA256SUMS.txt" "${archive}"

  mkdir -p "${tmp}/unpack"
  tar -xzf "${tmp}/${archive}" -C "${tmp}/unpack"
  [ -f "${tmp}/unpack/${BIN_NAME}" ] || fail "archive did not contain ${BIN_NAME}"

  mkdir -p "${INSTALL_DIR}"
  chmod 0755 "${tmp}/unpack/${BIN_NAME}"
  mv "${tmp}/unpack/${BIN_NAME}" "${INSTALL_DIR}/${BIN_NAME}"

  say "Installed ${BIN_NAME} ${tag} -> ${INSTALL_DIR}/${BIN_NAME}"

  case ":${PATH}:" in
    *":${INSTALL_DIR}:"*) ;;
    *)
      say ""
      say "Add ${INSTALL_DIR} to your PATH:"
      say "  export PATH=\"${INSTALL_DIR}:\$PATH\""
      ;;
  esac
  say "Try it now without a cluster: ${BIN_NAME} --demo"
}

main "$@"
