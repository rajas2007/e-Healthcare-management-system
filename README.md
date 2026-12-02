# E-Healthcare Management System

Desktop C++ healthcare management application with a Qt 6 Widgets GUI
(no terminal window), layered OOP backend, PBKDF2-HMAC-SHA256 authentication,
and persistent `.dat` file storage.

## Build and run

### Build & launch desktop GUI

```powershell
C:/msys64/mingw64/bin/g++.exe -std=c++17 -Wall -Wextra -Wpedantic -mwindows `
  -IC:/msys64/mingw64/include/qt6 `
  -IC:/msys64/mingw64/include/qt6/QtWidgets `
  -IC:/msys64/mingw64/include/qt6/QtGui `
  -IC:/msys64/mingw64/include/qt6/QtCore `
  src/main.cpp -o build/ehealthcare.exe -lQt6Widgets -lQt6Gui -lQt6Core

.\build\ehealthcare.exe
```

### Build & run backend tests

```powershell
C:/msys64/mingw64/bin/g++.exe -std=c++98 -Wall -Wextra -Wpedantic tests/tests.cpp -o build/ehc_tests.exe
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
- `src/ui.cpp` — Qt 6 Widgets desktop interface (`HealthcareWindow`)
- `src/main.cpp` — desktop GUI entry point
- `tests/tests.cpp` — automated backend unit & integration tests
- `data/` — `.dat` data files (default data folder)
- `.vscode/` — VS Code IntelliSense and build/test/run tasks
