# Student Information System (SIS)

A command-line Student Information System written in modern C++. It stores
student records in PostgreSQL and runs entirely inside Docker containers that
are orchestrated with plain Bash scripts (no Docker Compose).

> **Status:** Week 1 – project skeleton. Features are being added step by step
> (see the [project board](../../projects) and [milestones](../../milestones)).

## Features (planned)

- Add, list, update and delete student records (ID, name, surname, department, email)
- PostgreSQL access through `libpqxx`
- Transaction management (commit / rollback)
- Input validation with meaningful error messages
- Operation and error logging
- Unit and integration tests
- CI pipeline with GitHub Actions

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

> Detailed steps will be documented in [INSTALL.md](INSTALL.md) and
> [MANUAL.md](MANUAL.md).

```bash
cp .env.example .env
./scripts/start.sh      # network, volume, postgres + app container
./sis --help            # runs the CLI inside the app container
./scripts/stop.sh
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
