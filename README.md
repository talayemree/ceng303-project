# Student Information System

This is my term project for the System Programming course (CENG303). It is a
C++ program that you use from the terminal to add, list, update and delete
students. The students are kept in a PostgreSQL database.

The program and the database run in two separate Docker containers. I start and
stop them with Bash scripts because docker compose was not allowed.

## How to run

You need Docker and Bash. On Windows I used Docker Desktop with WSL.

```bash
cp .env.example .env
# change POSTGRES_PASSWORD in .env
./scripts/start.sh
```

The first start takes a few minutes because it builds the image. Then you can
try it:

```bash
./sis add --id 220201001 --name Ali --surname Kaya --dept CENG --email ali@stu.fbu.edu.tr
./sis list
./sis update --id 220201001 --dept EEE
./sis delete --id 220201001
```

To stop it run `./scripts/stop.sh`, the students are not deleted. If you want to
delete everything and start with an empty database use `./scripts/reset.sh`.
`./scripts/status.sh` shows what is running.

More details are in [INSTALL.md](INSTALL.md) and [MANUAL.md](MANUAL.md).

## How it works

`start.sh` creates a network (`sis-net`) and a volume (`sis-db-data`), then
starts these containers:

- `sis-db`: the official postgres image, the data is in the volume
- `sis-app`: my C++ program, built with the Dockerfile in this repo

`./sis` runs the program inside `sis-app` with `docker exec`. The program
connects to the database with libpqxx. It checks the input first, and every
add, update and delete is done in a transaction. Commands and errors are also
written to a log file.

The C++ code is in `src` and `include`, the tests are in `tests`. GitHub Actions
runs shellcheck and the tests on every pull request.

## Docker Hub

https://hub.docker.com/r/talayemree/sis-project-app

`./scripts/push.sh` builds the image and pushes it (you have to run
`docker login` before).

## Branches

I worked on `feature/...` branches and merged them into `develop` with pull
requests. `main` has the released version. My weekly notes are in the
[wiki](https://github.com/talayemree/ceng303-project/wiki).

## References

Docs I used while writing the project:

- libpqxx: https://libpqxx.readthedocs.io/
- PostgreSQL (SQL, pg_isready): https://www.postgresql.org/docs/
- postgres image, env variables and data folder: https://hub.docker.com/_/postgres
- Docker (multi-stage builds, networks, volumes): https://docs.docker.com/
- Bash manual: https://www.gnu.org/software/bash/manual/
- ShellCheck wiki: https://www.shellcheck.net/wiki/
- GitHub Actions: https://docs.github.com/en/actions
- C++ reference: https://en.cppreference.com/

License: [MIT](LICENSE)
