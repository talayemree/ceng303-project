#!/usr/bin/env bash
# Show the state of the SIS environment: network, volume, containers and db.
# Exit code: 0 = everything is up, 1 = something is missing or not running
set -Eeuo pipefail

# shellcheck source=lib/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/lib/common.sh"

# status.sh exits with 1 on purpose when something is down, so only report
# real script errors here (not the normal "not running" result)
trap 'log_error "status.sh: unexpected error on line ${LINENO}"' ERR

problems=0

# green/red only when printing to a terminal
if [[ -t 1 ]]; then
    GREEN=$'\e[32m'; RED=$'\e[31m'; RESET=$'\e[0m'
else
    GREEN=""; RED=""; RESET=""
fi

ok()   { printf '  %-10s %-16s %s%s%s\n' "$1" "$2" "${GREEN}" "$3" "${RESET}"; }
fail() {
    printf '  %-10s %-16s %s%s%s\n' "$1" "$2" "${RED}" "$3" "${RESET}"
    problems=$((problems + 1))
}

check_network() {
    if network_exists "${NETWORK_NAME}"; then
        ok network "${NETWORK_NAME}" "ok"
    else
        fail network "${NETWORK_NAME}" "missing"
    fi
}

check_volume() {
    if volume_exists "${VOLUME_NAME}"; then
        ok volume "${VOLUME_NAME}" "ok"
    else
        fail volume "${VOLUME_NAME}" "missing (no data yet)"
    fi
}

check_container() {
    local label="$1" name="$2"
    local state image started

    if ! container_exists "${name}"; then
        fail "${label}" "${name}" "not created"
        return
    fi

    state="$(docker container inspect -f '{{.State.Status}}' "${name}")"
    image="$(docker container inspect -f '{{.Config.Image}}' "${name}")"
    if [[ "${state}" != "running" ]]; then
        fail "${label}" "${name}" "${state} (${image})"
        return
    fi

    # 2026-12-01T15:12:54.28Z -> 2026-12-01 15:12:54
    started="$(docker container inspect -f '{{.State.StartedAt}}' "${name}")"
    started="${started%%.*}"
    ok "${label}" "${name}" "running since ${started/T/ } UTC (${image})"
}

check_database() {
    local version

    if ! container_running "${DB_CONTAINER}"; then
        fail postgres "${POSTGRES_DB}" "container not running"
        return
    fi
    if ! docker exec "${DB_CONTAINER}" \
        pg_isready -h 127.0.0.1 -U "${POSTGRES_USER}" -d "${POSTGRES_DB}" -q; then
        fail postgres "${POSTGRES_DB}" "not accepting connections"
        return
    fi

    version="$(docker exec "${DB_CONTAINER}" \
        psql -U "${POSTGRES_USER}" -d "${POSTGRES_DB}" -tAc 'show server_version' || echo '?')"
    # "19.0 (Debian 19.0-2.pgdg13+1)" -> "19.0"
    ok postgres "${POSTGRES_DB}" "accepting connections (PostgreSQL ${version%% *})"
}

main() {
    require_docker
    load_env

    echo "SIS environment status"
    check_network
    check_volume
    check_container db "${DB_CONTAINER}"
    check_container app "${APP_CONTAINER}"
    check_database

    if (( problems == 0 )); then
        log_info "everything is up"
        exit 0
    fi
    log_warn "${problems} problem(s) found, run ./scripts/start.sh to fix"
    exit 1
}

main "$@"
