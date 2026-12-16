#!/usr/bin/env bash
# Reset the SIS environment: removes the containers, the network AND the data
# volume, then starts everything again with an empty database.
# Usage: ./scripts/reset.sh [-y|--yes]
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=lib/common.sh
source "${SCRIPT_DIR}/lib/common.sh"

on_exit() {
    local status=$?
    if [[ ${status} -ne 0 ]]; then
        log_error "reset.sh failed (exit code ${status})"
    fi
}
trap on_exit EXIT

ASSUME_YES=false

usage() {
    echo "Usage: $0 [-y|--yes]"
    echo "  Deletes all student data and starts with an empty database."
    echo "  -y, --yes   do not ask for confirmation"
}

confirm() {
    if [[ "${ASSUME_YES}" == true ]]; then
        return 0
    fi
    # no terminal (pipe, CI) -> can't ask, so refuse instead of guessing
    [[ -t 0 ]] || die "not running in a terminal, use --yes to confirm the reset"

    local answer
    read -r -p "This deletes ALL data in volume '${VOLUME_NAME}'. Continue? [y/N] " answer
    [[ "${answer}" =~ ^[Yy]$ ]]
}

main() {
    case "${1:-}" in
        -y|--yes) ASSUME_YES=true ;;
        -h|--help) usage; exit 0 ;;
        "") ;;
        *) usage >&2; exit 1 ;;
    esac

    require_docker
    load_env

    if ! confirm; then
        log_info "reset cancelled, nothing was changed"
        exit 0
    fi

    "${SCRIPT_DIR}/stop.sh"
    if volume_exists "${VOLUME_NAME}"; then
        docker volume rm "${VOLUME_NAME}" >/dev/null
        log_info "volume '${VOLUME_NAME}' removed"
    else
        log_info "volume '${VOLUME_NAME}' not found, skipping"
    fi
    "${SCRIPT_DIR}/start.sh"

    log_info "reset done, database is empty"
}

main "$@"
