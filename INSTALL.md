# Installation

## Requirements

| Tool | Version | Notes |
|------|---------|-------|
| Docker | 24+ | Linux, or Docker Desktop with WSL 2 on Windows |
| Bash | 4+ | the scripts use `set -euo pipefail` |
| Git | any | to clone the repo |

Nothing else is needed on the host. The C++ code is compiled inside the
Docker image, PostgreSQL runs in its own container.

Only for building and testing without Docker: `g++` (C++17), `cmake` 3.16+,
`pkg-config` and `libpqxx-dev`.

## 1. Clone

```bash
git clone https://github.com/talayemree/ceng303-project.git
cd ceng303-project
```

## 2. Configure `.env`

```bash
cp .env.example .env
```

Change at least `POSTGRES_PASSWORD`. `.env` is ignored by git, never commit it.

| Variable | Default | Meaning |
|----------|---------|---------|
| `POSTGRES_USER` | `sis_user` | database user |
| `POSTGRES_PASSWORD` | `change_me` | database password (required) |
| `POSTGRES_DB` | `sis_db` | database name |
| `DB_WAIT_TIMEOUT` | `60` | seconds `start.sh` waits for `pg_isready` |
| `NETWORK_NAME` | `sis-net` | bridge network |
| `VOLUME_NAME` | `sis-db-data` | named volume for the database files |
| `DB_CONTAINER` / `APP_CONTAINER` | `sis-db` / `sis-app` | container names |
| `POSTGRES_IMAGE` | `postgres:latest` | database image |
| `DOCKERHUB_USER` | `talayemree` | used by `push.sh` |
| `APP_IMAGE` / `APP_TAG` | `sis-project-app` / `latest` | local app image name |

If there is no `.env` the scripts fall back to `.env.example` and print a warning.

## 3. Start

```bash
./scripts/start.sh
```

This creates the network and the volume, starts PostgreSQL, waits until
`pg_isready` says it accepts connections, builds the app image and starts the
app container. Running it again is safe, existing parts are reused.

Check that everything is up:

```bash
./scripts/status.sh     # exit code 0 = everything is up
./sis --version
```

Now see [MANUAL.md](MANUAL.md) for the commands.

## Scripts

| Script | What it does |
|--------|--------------|
| `./scripts/start.sh` | create/start network, volume, database and app container |
| `./scripts/stop.sh` | remove both containers and the network, **data is kept** in the volume |
| `./scripts/status.sh` | show network, volume, containers and database state |
| `./scripts/reset.sh` | stop, **delete the volume (all students)**, start again. Asks first, `-y` skips the question |
| `./scripts/push.sh [version]` | build and push the image to Docker Hub as `<version>` (default `v1.0`) and `latest`, needs `docker login` |

## Using the image from Docker Hub

The image is public: https://hub.docker.com/r/talayemree/sis-project-app

```bash
docker pull talayemree/sis-project-app:v1.0
docker run --rm talayemree/sis-project-app:v1.0 --help
```

It needs a PostgreSQL server for the real commands, so normally just use
`./scripts/start.sh`, which builds the same image locally.

## Running the tests (optional)

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

`db_tests` only run when `PGDATABASE` contains `test` (so they never touch the
real data), otherwise they are skipped. CI runs them against a throwaway
postgres, see `.github/workflows/ci.yml`.

## Troubleshooting

| Problem | Fix |
|---------|-----|
| `cannot reach the docker daemon` | start Docker Desktop / the docker service |
| `POSTGRES_PASSWORD is not set in .env` | set it in `.env` |
| `database was not ready after 60s` | check `docker logs sis-db`, raise `DB_WAIT_TIMEOUT` |
| `app container 'sis-app' is not running` | run `./scripts/start.sh` |
| changed the password in `.env` but login fails | the old password is stored in the volume, run `./scripts/reset.sh` (deletes data) |
