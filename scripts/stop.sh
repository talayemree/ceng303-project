#!/usr/bin/env bash
# Stop and remove the SIS containers and network. The data volume is kept.
set -euo pipefail

# shellcheck source=lib/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/lib/common.sh"

on_exit() {
    local status=$?
    if [[ ${status} -ne 0 ]]; then
        log_error "stop.sh failed (exit code ${status})"
    fi
}
trap on_exit EXIT

remove_container() {
    local name="$1"
    if container_exists "${name}"; then
        docker rm -f "${name}" >/dev/null
        log_info "container '${name}' removed"
    else
        log_info "container '${name}' not found, skipping"
    fi
}

remove_network() {
    if network_exists "${NETWORK_NAME}"; then
        docker network rm "${NETWORK_NAME}" >/dev/null
        log_info "network '${NETWORK_NAME}' removed"
    else
        log_info "network '${NETWORK_NAME}' not found, skipping"
    fi
}

main() {
    require_command docker
    load_env

    remove_container "${APP_CONTAINER}"
    remove_container "${DB_CONTAINER}"
    remove_network

    log_info "SIS environment stopped (volume '${VOLUME_NAME}' kept)"
}

main "$@"
