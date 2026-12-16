# Installation

You need Docker (24 or newer), Bash and Git. On Windows use Docker Desktop with
WSL 2. You don't have to install a compiler or PostgreSQL, both are in the
containers.

## Setup

Clone the repo and create the `.env` file:

```bash
git clone https://github.com/talayemree/ceng303-project.git
cd ceng303-project
cp .env.example .env
```

Open `.env` and change `POSTGRES_PASSWORD`. The other values can stay the same.
They are the database user and name, the container, network and volume names,
and the Docker Hub user. `.env` is in `.gitignore`, so the password does not go
to GitHub.

If you forget to create `.env`, the scripts use `.env.example` and print a
warning.

## Starting

```bash
./scripts/start.sh
```

This creates the network and the volume, starts PostgreSQL and waits until it is
ready. After that it builds the app image and starts the app container. You can
run it again, it does not create things twice.

To check if it works:

```bash
./scripts/status.sh
./sis --version
```

The commands of the program are in [MANUAL.md](MANUAL.md).

## Other scripts

- `./scripts/stop.sh` removes the containers and the network. The students stay
  in the volume.
- `./scripts/status.sh` shows the network, volume, containers and the database.
- `./scripts/reset.sh` deletes the volume with all students and starts again. It
  asks before deleting, with `-y` it doesn't ask.
- `./scripts/push.sh` builds the image and pushes it to Docker Hub as `v1.0` and
  `latest`. Run `docker login` first. You can also give another version, like
  `./scripts/push.sh v1.1`.

## Image on Docker Hub

https://hub.docker.com/r/talayemree/sis-project-app

```bash
docker pull talayemree/sis-project-app:v1.0
docker run --rm talayemree/sis-project-app:v1.0 --help
```

This only shows the help text. The other commands need the database, so use
`start.sh` for them.

## Tests

To run the tests without Docker you need `g++`, `cmake` (3.16+), `pkg-config` and
`libpqxx-dev`.

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

The database tests are skipped if the name in `PGDATABASE` doesn't have `test` in
it, because they should not change the real data. In GitHub Actions they run with
a temporary postgres.

## If something goes wrong

- `cannot reach the docker daemon`: Docker is not running, start Docker Desktop.
- `POSTGRES_PASSWORD is not set in .env`: write a password in `.env`.
- `database was not ready after 60s`: look at `docker logs sis-db`. If the
  computer is slow, make `DB_WAIT_TIMEOUT` bigger in `.env`.
- `app container 'sis-app' is not running`: run `./scripts/start.sh`.
- Login fails after changing the password in `.env`: the database still has the
  old password in the volume. Change it back, or run `./scripts/reset.sh` (this
  deletes the students).
