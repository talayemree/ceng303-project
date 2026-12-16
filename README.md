# Student Information System (SIS)

A command-line Student Information System written in modern C++. It stores
student records in PostgreSQL and runs entirely inside Docker containers that
are orchestrated with plain Bash scripts (no Docker Compose).

Progress is tracked on the [project board](../../projects) and in the
[milestones](../../milestones), weekly notes are in the [wiki](../../wiki).

## Features

- Add, list, update and delete student records (ID, name, surname, department, email)
- PostgreSQL access through `libpqxx`, every change in its own transaction
- Input validation with clear error messages and exit codes
- Log file for every command and error
- Unit tests and database tests (ctest), CI with GitHub Actions
- Public image on Docker Hub

## Documentation

- [INSTALL.md](INSTALL.md) – requirements, `.env`, scripts, troubleshooting
- [MANUAL.md](MANUAL.md) – all commands with examples, input rules, exit codes, log file

## Architecture

```
            sis-net (private bridge network)
 ┌───────────────────────────┐      ┌───────────────────────────┐
 │  sis-app                  │      │  sis-db                   │
 │  C++ CLI (custom image)   │ ───► │  postgres (official)      │
 │                           │ 5432 │  volume: sis-db-data      │
 └───────────────────────────┘      └───────────────────────────┘
```

| Component | Description |
|-----------|-------------|
| `sis-db`  | Official `postgres` image, data persisted in the named volume `sis-db-data` |
| `sis-app` | C++ application built from this repository's `Dockerfile` |
| `sis-net` | Private bridge network shared by both containers |

## Repository Layout

```
.
├── include/            # Public headers
├── src/                # Application sources
├── tests/              # Unit and integration tests
├── scripts/            # Bash orchestration scripts (start, stop, reset, status, push)
├── Dockerfile          # Application image
├── CMakeLists.txt      # Build configuration
└── .github/            # CI workflow, PR and issue templates
```

## Quick Start

```bash
cp .env.example .env    # then set POSTGRES_PASSWORD
./scripts/start.sh      # network, volume, postgres + app container
./scripts/status.sh     # check that everything is up
./sis add --id 220201001 --name Ali --surname Kaya --dept CENG --email ali@stu.fbu.edu.tr
./sis list
./scripts/stop.sh       # data stays in the volume
./scripts/reset.sh      # deletes all data and starts again
```

## Docker Hub

Application image: https://hub.docker.com/r/talayemree/sis-project-app

```bash
docker login                # once
./scripts/push.sh           # pushes :v1.0 and :latest
```

## Branch Strategy

- `main` – stable releases only
- `develop` – integration branch
- `feature/*` – one branch per task, merged into `develop` through a pull request

Direct pushes to `main` and `develop` are not allowed.

## License

This project is licensed under the MIT License – see [LICENSE](LICENSE).
