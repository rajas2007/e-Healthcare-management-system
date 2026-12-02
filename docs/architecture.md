# Architecture

```
ui (console)  ->  services  ->  repositories (interfaces)  ->  file storage (.dat)
                     |
                   domain (Person, Patient, Doctor, Appointment, Bill, ...)
```

- **domain** has no I/O and no dependency on the UI or storage. `describe()`
  returns text (it replaced the old `display()` that wrote to `cout`).
- **repositories**: services only know `Repository<T>` and friends. The file
  implementation (`FileTable`, `FileRepository<T>`, `RowCodec<T>`) is the only
  code that knows file names and the `|` format. It returns `Status`/`Result`
  values; failures are never ignored.
- **services** implement the use cases, validation (`Validation.cpp`) and the
  role rules (`Permissions.cpp`). Every service method takes the `Session` and
  checks the permission itself, so hiding a menu entry is never the only
  protection.
- **ui** (`ConsoleApp`) is the only place that reads from `cin` or prints.

## Mapping to SOFTWARE_MODERNIZATION.md

| Plan item | Status |
|---|---|
| C++17, CMake, layered design, repository interfaces | Done |
| Input validation, clear errors, safe file writes, backup | Done |
| Hashed passwords, no default credentials, roles enforced in services | Done (PBKDF2 via OpenSSL) |
| Tests for business rules and persistence | Done (`tests/tests.cpp`, 409 checks) |
| Preserve legacy `.dat` data without overwriting it | Done (read as-is, bad rows preserved) |
| **Qt Widgets GUI** (sections 3, 6, Milestone 4) | **Not done - excluded by decision** |
| **SQLite / SQL, importer, schema** (sections 3, 7 phases C-D) | **Not done - excluded by decision.** The file backend is the active storage, as the plan allows when file handling must stay |
| Per-screen GUI items (dashboard cards, tables, dialogs) | Not applicable; the console menus cover the same operations |
| Packaging / installer (Milestone 6) | Not done |

If SQLite is wanted later, add a second implementation of the repository
interfaces in `src/repositories/`; no service or UI code needs to change.

## Adding a stored entity

1. Add the class under `src/domain/`.
2. Add a `RowCodec<T>` specialisation (`FileRepository.h` / `FileRepositories.cpp`).
3. Add a validator, a service and tests; register the file in `FileStorage`.
