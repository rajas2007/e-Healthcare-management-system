# E-Healthcare Management System (modernized console version)

A locally running C++17 healthcare management program. It keeps the original
project's modules (patients, doctors, appointments, medical records,
prescriptions, billing, reports) and its OOP + file-handling design, but is
reorganised into layers, validated, tested and given real logins.

**Scope decision:** no GUI toolkit (no Qt Widgets) and no SQL/SQLite. The
interface stays a console menu program and storage stays in text `.dat` files.
See `docs/architecture.md` for what was done from `SOFTWARE_MODERNIZATION.md`
and what was deliberately left out.

## Build and run

Requirements: a C++17 compiler (GCC 8+, Clang 7+, MSVC 2019+), CMake 3.16+ and
OpenSSL development files (used only for PBKDF2 password hashing).

| OS | OpenSSL |
|---|---|
| Ubuntu/Debian | `sudo apt install build-essential cmake libssl-dev` |
| macOS | `brew install cmake openssl` (then add `-DOPENSSL_ROOT_DIR=$(brew --prefix openssl)`) |
| Windows | `vcpkg install openssl`, then pass `-DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake` |

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure   # run the automated tests
./build/ehealthcare                          # run the program
```

> Verified so far: Ubuntu 24.04, GCC 13.3, CMake 3.28, OpenSSL 3.0 (also under
> AddressSanitizer/UBSan). macOS, Windows and MSVC builds are **not yet tested**.

## First run and logins

There are **no built-in default logins** (the old `admin/admin123` style
credentials were removed). On the first start the program asks you to create the
administrator account. Afterwards the administrator adds Doctor and Patient
logins under *User Accounts*. A Patient login is linked to one existing patient
ID and only ever shows that patient's own appointments, records, prescriptions
and bills. Passwords are stored as salted PBKDF2-HMAC-SHA256 hashes
(600,000 iterations), never in plain text.

## Where the data is stored

Default folder (shown in *Settings & Data*):

- Linux: `$XDG_DATA_HOME/ehealthcare` or `~/.local/share/ehealthcare`
- macOS: `~/Library/Application Support/EHealthcare`
- Windows: `%APPDATA%\EHealthcare`

Choose another folder with `--data-dir <folder>` or `EHEALTHCARE_DATA_DIR`.
To keep using `.dat` files from the original program, copy them first, then run
`./build/ehealthcare --data-dir <folder-with-copies>`. The file layout is
described in `docs/current-behaviour.md`. *Settings & Data -> Create Backup*
copies all data files into `backups/<timestamp>/`.

Never commit real patient data: `.gitignore` already excludes `data/`,
`backups/` and `*.dat`.

## Project layout

```
src/domain/        Person, Patient, Doctor, Receptionist, Date, Medicine,
                   Appointment, MedicalRecord, Prescription, Bill (no I/O)
src/repositories/  storage interfaces + file implementation (.dat files)
src/services/      use cases, validation, permissions, authentication
src/ui/            console screens (the only place that prints/reads)
src/app/           data-folder lookup
tests/tests.cpp    automated tests (no external test framework)
legacy/            the original Turbo C++ source, kept unchanged for reference
docs/              current behaviour, architecture
```

## Known limitations

- Console only; no graphical interface and no database (by decision).
- Cancelling an appointment does not free the doctor's time slot (original
  behaviour, kept; see `docs/current-behaviour.md`).
- Patients cannot list doctors, so they must know a Doctor ID to book (original
  behaviour, kept).
- There is no "mark bill as paid" screen (the original had none).
- No concurrent-use protection: run one copy of the program per data folder.
- Not a certified clinical system; no encryption of the data files at rest.
