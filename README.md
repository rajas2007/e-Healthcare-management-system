# E-Healthcare Management System

Desktop C++ healthcare management application with a native Windows (Win32) GUI
(no terminal window), a console frontend, layered OOP backend, PBKDF2-HMAC-SHA256
authentication, and persistent `.dat` file storage. Compiles directly with 32-bit
MinGW (`C:/MinGW/bin/g++.exe`) with zero external libraries.

## Build and run

### Build & launch desktop GUI

```powershell
C:/MinGW/bin/g++.exe -Wall -Wextra -Wpedantic -mwindows -static-libgcc -static-libstdc++ `
  src/main.cpp -o build/ehealthcare.exe -lcomctl32 -lgdi32

.\build\ehealthcare.exe
```

### Build & run console version

```powershell
C:/MinGW/bin/g++.exe -Wall -Wextra -Wpedantic src/cli_main.cpp -o build/ehealthcare_cli.exe
.\build\ehealthcare_cli.exe
```

### Build & run backend tests

```powershell
C:/MinGW/bin/g++.exe -Wall -Wextra -Wpedantic tests/tests.cpp -o build/ehc_tests.exe
.\build\ehc_tests.exe
```

### VS Code

- **Build (`Ctrl+Shift+B`)**: `Build eHealthcare`
- **Launch GUI**: `Run eHealthcare` (or double-click `build/ehealthcare.exe`)
- **Test**: `Run Tests`

## Layout

- `src/result.cpp` — `Status`, `Found<T>`, `Result<T>`
- `src/domain.cpp` — `Date`, `Person`, `Patient`, `Doctor`, `Medicine`, `Appointment`, `MedicalRecord`, `Prescription`, `Bill`, `UserAccount`
- `src/storage.cpp` — repository interfaces and `FileStorage` (`.dat` handling)
- `src/validation.cpp` — entity, username, and password validators
- `src/security.cpp` — RBAC permissions, pure C++ PBKDF2-HMAC-SHA256, `AuthenticationService`
- `src/services.cpp` — `PatientService`, `DoctorService`, `AppointmentService`, `RecordService`, `PrescriptionService`, `BillingService`, `ReportService`, `DataService`
- `src/main.cpp` — native Win32 desktop GUI entry point
- `src/cli_main.cpp` — console entry point
- `tests/tests.cpp` — automated backend unit & integration tests
- `data/` — `.dat` data files (default data folder)
- `.vscode/` — VS Code IntelliSense and build/test/run tasks
