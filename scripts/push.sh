#!/usr/bin/env bash
# Build the app image and push it to Docker Hub as
# <DOCKERHUB_USER>/sis-project-app:<version> and :latest
# Usage: ./scripts/push.sh [version]   (default: v1.0)
# Run `docker login` once before using this script.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=lib/common.sh
source "${SCRIPT_DIR}/lib/common.sh"

on_exit() {
    local status=$?
    if [[ ${status} -ne 0 ]]; then
        log_error "push.sh failed (exit code ${status})"
    fi
}
trap on_exit EXIT

usage() {
    echo "Usage: $0 [version]"
    echo "  Pushes the app image to Docker Hub with the given tag (default v1.0) and latest."
    echo "  DOCKERHUB_USER must be set in .env and you must be logged in (docker login)."
}

push_tag() {
    local target="$1"
    docker tag "${APP_IMAGE_REF}" "${target}"
    log_info "pushing ${target}"
    docker push --quiet "${target}" >/dev/null \
        || die "push of ${target} failed - did you run 'docker login'?"
}

main() {
    local version="${1:-v1.0}"

    if [[ "${version}" == "-h" || "${version}" == "--help" ]]; then
        usage
        exit 0
    fi
    [[ $# -le 1 ]] || { usage >&2; exit 1; }
    [[ "${version}" =~ ^v[0-9]+\.[0-9]+(\.[0-9]+)?$ ]] \
        || die "version must look like v1.0 or v1.0.1, got '${version}'"

    require_docker
    load_env

    if [[ -z "${DOCKERHUB_USER:-}" || "${DOCKERHUB_USER}" == "your-dockerhub-username" ]]; then
        die "DOCKERHUB_USER is not set in .env"
    fi

    local repo="${DOCKERHUB_USER}/${APP_IMAGE}"

    # same build as start.sh so the cached layers are reused
    log_info "building image ${APP_IMAGE_REF}"
    docker build --quiet --provenance=false --tag "${APP_IMAGE_REF}" "${REPO_ROOT}" >/dev/null

    push_tag "${repo}:${version}"
    push_tag "${repo}:latest"

    log_info "done: https://hub.docker.com/r/${repo}"
}

main "$@"
