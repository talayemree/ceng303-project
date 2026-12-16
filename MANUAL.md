# User Manual

Start the containers first with `./scripts/start.sh` (see
[INSTALL.md](INSTALL.md)). Then run the commands with `./sis` from the repo
folder.

```
./sis add    --id <id> --name <name> --surname <surname> --dept <dept> --email <email>
./sis list
./sis update --id <id> [--name ..] [--surname ..] [--dept ..] [--email ..]
./sis delete --id <id>
./sis --help
./sis --version
```

The order of the options is not important. If a value has a space, write it in
quotes like `--name "Ayşe Gül"`.

## Adding a student

All five options are required.

```bash
$ ./sis add --id 220201001 --name "Ayşe Gül" --surname Yılmaz --dept ceng --email Ayse.Yilmaz@stu.fbu.edu.tr
student 220201001 added
```

The department is saved in upper case and the email in lower case.

Rules for the values:

- id: only digits, at most 12, two students can't have the same id
- name and surname: letters (Turkish letters too), space, `-` and `'`, at most 50
  characters
- dept: 2-10 letters
- email: a valid address, at most 100 characters, two students can't have the
  same email

If something is wrong you get an error and nothing is saved:

```bash
$ ./sis add --id 22a01 --name Ali --surname Can --dept CE --email ali@x.com
sis: student id must contain only digits
```

## Listing

Students are sorted by id. If there are none it prints `no students yet`.

```bash
$ ./sis list
ID           NAME                SURNAME             DEPT   EMAIL
220201001    Ayşe Gül            Yılmaz              CENG   ayse.yilmaz@stu.fbu.edu.tr
220201002    Mehmet              Kaya                EEE    mehmet.kaya@stu.fbu.edu.tr
2 student(s)
```

## Updating

Write the id and only the things you want to change. The id itself can't be
changed.

```bash
$ ./sis update --id 220201002 --dept ceng --email m.kaya@stu.fbu.edu.tr
student 220201002 updated

$ ./sis update --id 999
sis: update needs at least one of --name --surname --dept --email
```

## Deleting

```bash
$ ./sis delete --id 220201002
student 220201002 deleted

$ ./sis delete --id 220201002
sis: no student with id 220201002
```

## Errors

The program returns 0 if the command worked. Other exit codes:

- 1: wrong command or invalid value
- 2: student not found, or the id or email is already used
- 3: database problem, for example the database container is not running

Add, update and delete run in a transaction. If there is an error the change is
rolled back and the old data stays.

## Log file

Every command is written to a log file with the time (UTC) and the result.
Passwords are not written.

```bash
$ docker exec sis-app tail -3 /var/log/sis/sis.log
2026-12-12T14:59:12Z INFO  add --id 220201099 --name "Ayşe Gül" --surname Test --dept ce --email Ayse@Test.com -> ok
2026-12-12T14:59:12Z ERROR update --id 999 --name X -> exit 2: no student with id 999
2026-12-12T14:59:14Z INFO  list -> ok
```

If you use Git Bash on Windows, write `MSYS_NO_PATHCONV=1` before the command,
otherwise the path is changed and it doesn't work.

The log file is inside the app container, so it is empty again after `stop.sh`
and `start.sh`. The path can be changed with the `SIS_LOG_FILE` variable.
