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
    local timeout="${DB_WAIT_TIMEOUT:-60}"
    local waited=0

    log_info "waiting for database to accept connections (timeout ${timeout}s)..."
    # -h 127.0.0.1 on purpose: during the first init postgres only listens on the
    # unix socket, so checking over TCP avoids reporting "ready" too early
    until docker exec "${DB_CONTAINER}" \
        pg_isready -h 127.0.0.1 -U "${POSTGRES_USER}" -d "${POSTGRES_DB}" -q; do
        if (( waited >= timeout )); then
            docker logs --tail 20 "${DB_CONTAINER}" >&2 || true
            die "database was not ready after ${timeout}s"
        fi
        sleep 1
        waited=$((waited + 1))
    done
    log_info "database is ready (${waited}s)"
}

build_app_image() {
    # always build, docker's layer cache makes it fast when nothing changed
    # and this way code changes end up in the image without extra steps
    # --provenance=false: docker desktop adds a provenance attestation with a
    # timestamp to every build, so the image id changed on every run even when
    # everything was cached and run_app recreated the container each time
    log_info "building app image '${APP_IMAGE_REF}'..."
    if ! docker build --quiet --provenance=false \
        --tag "${APP_IMAGE_REF}" "${REPO_ROOT}" >/dev/null; then
        die "docker build failed for '${APP_IMAGE_REF}'"
    fi
    log_info "app image '${APP_IMAGE_REF}' is up to date"
}

run_app() {
    local image_id current_id
    image_id="$(docker image inspect -f '{{.Id}}' "${APP_IMAGE_REF}")"

    if container_exists "${APP_CONTAINER}"; then
        current_id="$(docker container inspect -f '{{.Image}}' "${APP_CONTAINER}")"
        if [[ "${current_id}" == "${image_id}" ]]; then
            if container_running "${APP_CONTAINER}"; then
                log_info "app container '${APP_CONTAINER}' already running"
            else
                docker start "${APP_CONTAINER}" >/dev/null
                log_info "app container '${APP_CONTAINER}' started again"
            fi
            return
        fi
        # image was rebuilt with new code -> replace the old container
        docker rm -f "${APP_CONTAINER}" >/dev/null
        log_info "app image changed, old '${APP_CONTAINER}' container removed"
    fi

    # sis is a CLI and exits right after a command, so the container just
    # sleeps and commands are run inside it with docker exec (see ./sis).
    # PG* variables are read by libpq, so the app finds the db by container name
    docker run -d --init \
        --name "${APP_CONTAINER}" \
        --network "${NETWORK_NAME}" \
        --env PGHOST="${DB_CONTAINER}" \
        --env PGPORT=5432 \
        --env PGUSER="${POSTGRES_USER}" \
        --env PGPASSWORD="${POSTGRES_PASSWORD}" \
        --env PGDATABASE="${POSTGRES_DB}" \
        --restart unless-stopped \
        --entrypoint sleep \
        "${APP_IMAGE_REF}" infinity >/dev/null
    log_info "app container '${APP_CONTAINER}' created (${APP_IMAGE_REF})"
}

main() {
    require_docker
    load_env

    create_network
    create_volume
    start_database
    wait_for_database
    build_app_image
    run_app

    log_info "SIS environment is up, try: ./sis --help"
}

main "$@"
