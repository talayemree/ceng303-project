#!/usr/bin/env bash
# Shared helpers for the orchestration scripts. Source this file, do not run it.

# Resolve the repository root (scripts/lib/ -> repo root)
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
export REPO_ROOT

log_info()  { printf '[INFO]  %s\n' "$*"; }
log_warn()  { printf '[WARN]  %s\n' "$*" >&2; }
log_error() { printf '[ERROR] %s\n' "$*" >&2; }

die() {
    log_error "$*"
    exit 1
}

require_command() {
    command -v "$1" >/dev/null 2>&1 || die "'$1' is required but not installed"
}

# docker CLI can exist while the daemon is down (e.g. Docker Desktop closed)
require_docker() {
    require_command docker
    docker info >/dev/null 2>&1 \
        || die "cannot reach the docker daemon - is Docker Desktop running?"
}

# Load variables from .env (falls back to .env.example with a warning)
load_env() {
    local env_file="${REPO_ROOT}/.env"

    if [[ ! -f "${env_file}" ]]; then
        log_warn ".env not found, using .env.example defaults"
        env_file="${REPO_ROOT}/.env.example"
    fi
    [[ -f "${env_file}" ]] || die "no environment file found"

    set -a
    # shellcheck source=/dev/null
    source "${env_file}"
    set +a

    : "${NETWORK_NAME:=sis-net}"
    : "${VOLUME_NAME:=sis-db-data}"
    : "${DB_CONTAINER:=sis-db}"
    : "${APP_CONTAINER:=sis-app}"
    : "${APP_IMAGE:=sis-project-app}"
    : "${APP_TAG:=latest}"
    # local name of the app image, push.sh adds the docker hub user later
    export APP_IMAGE_REF="${APP_IMAGE}:${APP_TAG}"
    : "${POSTGRES_IMAGE:=postgres:latest}"
    : "${POSTGRES_USER:=sis_user}"
    : "${POSTGRES_DB:=sis_db}"

    [[ -n "${POSTGRES_PASSWORD:-}" ]] || die "POSTGRES_PASSWORD is not set in .env"
}

container_exists() { docker container inspect "$1" >/dev/null 2>&1; }
container_running() {
    [[ "$(docker container inspect -f '{{.State.Running}}' "$1" 2>/dev/null)" == "true" ]]
}
network_exists()   { docker network inspect "$1" >/dev/null 2>&1; }
volume_exists()    { docker volume inspect "$1" >/dev/null 2>&1; }
