# User Manual

All commands run through the `./sis` wrapper in the repo root. It forwards the
arguments to the `sis` program inside the `sis-app` container
(`docker exec sis-app sis ...`), so start the environment first:

```bash
./scripts/start.sh
```

See [INSTALL.md](INSTALL.md) for the setup.

## Commands

```
sis add    --id <id> --name <name> --surname <surname> --dept <dept> --email <email>
sis list
sis update --id <id> [--name ..] [--surname ..] [--dept ..] [--email ..]
sis delete --id <id>
sis --help | --version
```

Options can be given in any order. Values with spaces need quotes:
`--name "Ayşe Gül"`.

### add

Adds a new student. All five options are required.

```bash
$ ./sis add --id 220201001 --name "Ayşe Gül" --surname Yılmaz --dept ceng --email Ayse.Yilmaz@stu.fbu.edu.tr
student 220201001 added
```

`dept` is saved in upper case (`CENG`), `email` in lower case.

### list

Lists all students ordered by id.

```bash
$ ./sis list
ID           NAME                SURNAME             DEPT   EMAIL
220201001    Ayşe Gül            Yılmaz              CENG   ayse.yilmaz@stu.fbu.edu.tr
220201002    Mehmet              Kaya                EEE    mehmet.kaya@stu.fbu.edu.tr
2 student(s)
```

With an empty database it prints `no students yet`.

### update

Changes only the given fields of a student, `--id` selects the student and
can not be changed.

```bash
$ ./sis update --id 220201002 --dept ceng --email m.kaya@stu.fbu.edu.tr
student 220201002 updated

$ ./sis update --id 999
sis: update needs at least one of --name --surname --dept --email
```

### delete

```bash
$ ./sis delete --id 220201002
student 220201002 deleted

$ ./sis delete --id 220201002
sis: no student with id 220201002
```

### --help, --version

```bash
$ ./sis --help
$ ./sis --version
sis 1.0.0
```

## Input rules

Values are trimmed before they are checked.

| Field | Rule | Example |
|-------|------|---------|
| `id` | 1-12 digits, unique | `220201001` |
| `name`, `surname` | not empty, max 50 characters, letters (Turkish letters too), space, `-` and `'` | `Ayşe Gül`, `Öztürk-Kaya` |
| `dept` | 2-10 letters, saved upper case | `CENG` |
| `email` | valid address, max 100 characters, unique, saved lower case | `ali@stu.fbu.edu.tr` |

Invalid input is rejected before anything is written to the database:

```bash
$ ./sis add --id 22a01 --name Ali --surname Can --dept CE --email ali@x.com
sis: student id must contain only digits
```

## Exit codes

| Code | Meaning | Examples |
|------|---------|----------|
| `0` | success | |
| `1` | wrong usage or invalid input | unknown command or option, missing `--id`, invalid email |
| `2` | not found or duplicate | `no student with id ...`, `a student with this id already exists`, `this email is already used by another student` |
| `3` | database error | `can not connect to the database, is it running? (./scripts/status.sh)` |

So the CLI can be used in scripts:

```bash
./sis delete --id 220201001 || echo "delete failed with code $?"
```

## Transactions

Every `add`, `update` and `delete` runs in its own transaction. If something
fails in the middle (for example a duplicate email in an update) the
transaction is rolled back and the student stays as it was.

## Log file

Every command (not `--help` / `--version`) is written to a log file with the
time (UTC), the result and the error message if there was one. Passwords are
never written to it.

```bash
$ docker exec sis-app tail -3 /var/log/sis/sis.log
2026-12-12T14:59:12Z INFO  add --id 220201099 --name "Ayşe Gül" --surname Test --dept ce --email Ayse@Test.com -> ok
2026-12-12T14:59:12Z ERROR update --id 999 --name X -> exit 2: no student with id 999
2026-12-12T14:59:14Z INFO  list -> ok
```

The location comes from the `SIS_LOG_FILE` environment variable
(`/var/log/sis/sis.log` in the image, `~/sis.log` if it is not set).
The log is inside the app container, so it starts empty again when the
container is recreated.

> On Git Bash (Windows) use `MSYS_NO_PATHCONV=1 docker exec ...`, otherwise
> the path gets converted to a Windows path.
