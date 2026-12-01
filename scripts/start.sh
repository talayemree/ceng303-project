#!/usr/bin/env bash
# Start the SIS environment: network, volume, database and application.
# Safe to run multiple times (idempotent).
set -euo pipefail

# shellcheck source=lib/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/lib/common.sh"

on_exit() {
    local status=$?
    if [[ ${status} -ne 0 ]]; then
        log_error "start.sh failed (exit code ${status})"
    fi
}
trap on_exit EXIT

create_network() {
    if network_exists "${NETWORK_NAME}"; then
        log_info "network '${NETWORK_NAME}' already exists"
    else
        docker network create --driver bridge "${NETWORK_NAME}" >/dev/null
        log_info "network '${NETWORK_NAME}' created"
    fi
}

create_volume() {
    if volume_exists "${VOLUME_NAME}"; then
        log_info "volume '${VOLUME_NAME}' already exists"
    else
        docker volume create "${VOLUME_NAME}" >/dev/null
        log_info "volume '${VOLUME_NAME}' created"
    fi
}

start_database() {
    if container_running "${DB_CONTAINER}"; then
        log_info "database container '${DB_CONTAINER}' already running"
        return
    fi

    if container_exists "${DB_CONTAINER}"; then
        docker start "${DB_CONTAINER}" >/dev/null
        log_info "database container '${DB_CONTAINER}' started again"
        return
    fi

    # volume is mounted on /var/lib/postgresql so it works for postgres 18+
    # (new PGDATA layout) and older images as well
    docker run -d \
        --name "${DB_CONTAINER}" \
        --network "${NETWORK_NAME}" \
        --volume "${VOLUME_NAME}:/var/lib/postgresql" \
        --env POSTGRES_USER="${POSTGRES_USER}" \
        --env POSTGRES_PASSWORD="${POSTGRES_PASSWORD}" \
        --env POSTGRES_DB="${POSTGRES_DB}" \
        --restart unless-stopped \
        "${POSTGRES_IMAGE}" >/dev/null
    log_info "database container '${DB_CONTAINER}' created (${POSTGRES_IMAGE})"
}

wait_for_database() {
    # TODO (week 2): poll pg_isready until the database accepts connections
    log_warn "wait_for_database: not implemented yet"
}

build_app_image() {
    # TODO (week 2): docker build the application image
    log_warn "build_app_image: not implemented yet"
}

run_app() {
    # TODO (week 2): run the application container on the same network
    log_warn "run_app: not implemented yet"
}

main() {
    require_command docker
    load_env

    create_network
    create_volume
    start_database
    wait_for_database
    build_app_image
    run_app

    log_info "SIS environment is up"
}

main "$@"
