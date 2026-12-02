# Local Software Modernization Plan — e-Healthcare Management System

> **Purpose:** This document is the implementation brief for turning the existing C++ OOP and file-handling project into a proper desktop application that runs locally on a computer.
>
> **Primary constraint:** Keep the existing application's business logic and healthcare modules. Use **C++ as the main programming language** and avoid rebuilding the project as a web application or introducing JavaScript, Python, PHP, or a separate web backend.
>
> **Audience:** Team members, future maintainers, instructors, and AI coding assistants working in this repository.

---

## 1. Project Goal

Modernize the current e-Healthcare Management System from a menu-driven C++ console program into a maintainable, locally installed desktop application.

The finished program should:

- Run on a user's computer without requiring internet access or a hosted server.
- Provide a graphical user interface (GUI) with windows, forms, tables, dialogs, and navigation.
- Preserve the existing healthcare workflows and core business rules.
- Keep application logic in C++ and use object-oriented programming.
- Store information locally and retain it after the application closes.
- Be buildable from source with documented steps.
- Separate the user interface, application/business logic, and data-storage code so that future changes are easier.
- Include validation, understandable error messages, and tests for important operations.

This is a **modernization of the existing project**, not a request to invent a different healthcare system.

## 2. Existing Project: Preserve Its Behaviour

The repository's existing implementation is a C++ console-based healthcare management project built around OOP and file handling. Before making substantial changes, inspect the current source code and verify the exact class names, menu options, file formats, and workflows.

The known design includes these concepts:

- `Person` as an abstract base class.
- `Patient`, `Doctor`, and `Receptionist` derived from `Person`.
- `Prescription` associated with `Medicine`.
- `Appointment` using a `Date` and connecting a patient with a doctor.
- Modules for patients, doctors, appointments, medical records, prescriptions, billing, and reports.
- File-based persistence using files such as `patients.dat`, `doctors.dat`, `appointments.dat`, `records.dat`, `prescriptions.dat`, and `bills.dat`.
- Existing records may be stored as text lines with `|` delimiters, despite the `.dat` extension. **Inspect the real files and code; do not assume `.dat` means binary.**

These are working assumptions based on the current project history. The repository source code is the authority. If the code differs from this description, document the difference and preserve the behaviour that is actually implemented.

### Compatibility rule

Before changing the implementation, make a feature inventory and record how each existing workflow works. Do not silently remove or rename a feature just to make the new UI easier to build.

The original `.dat` files should not be deleted, overwritten, or reinterpreted during the initial migration. Back up sample data and test any conversion on a copy.

## 3. Recommended Technology Stack

### Main application

| Layer | Recommended technology | Reason |
|---|---|---|
| Main language | Modern C++ (C++17 or the version supported by the selected toolchain) | Retains the OOP project and keeps application logic in C++. |
| Desktop GUI | **Qt Widgets** | Native desktop-style windows, forms, tables, dialogs, layouts, and navigation using C++. |
| Local database | **SQLite** | A single local database file; no separate database server is required. |
| Database access | Qt SQL module with SQLite driver (`QSqlDatabase`, `QSqlQuery`) | Provides C++ access to the local database. |
| Build system | CMake | Reproducible builds and easier IDE/toolchain support. |
| Testing | Qt Test or a small C++ test target | Tests business rules and persistence. |
| Version control | Git and GitHub | Tracks changes and supports team collaboration. |

**Language policy:** Keep the product's application code in C++. Qt's `.ui` files, if used by Qt Designer, are GUI layout definitions rather than a second application language. CMake is build configuration. SQL may be used for database queries/schema, but the business rules should remain in C++.

### Why not build a web app?

A browser interface usually brings HTML/CSS/JavaScript and often a backend service. That is not necessary for this assignment. A Qt Widgets desktop application can run locally and keep the UI and application logic in C++.

### SQLite versus the current text files

SQLite is recommended for the *target* version because it supports structured records, unique identifiers, relationships, queries, and safer updates. It is an embedded database: the application accesses a local database file, and the user does not need to install or run a database server.

However, do not replace file storage in one large rewrite. First isolate the existing storage operations behind a C++ interface, then implement and test SQLite storage. Keep a one-time importer or conversion utility for existing `.dat` data if that data needs to be retained.

If the team or instructor specifically requires file handling to remain the primary storage mechanism for assessment, keep the existing `.dat` implementation as the active storage backend for the submitted version and make SQLite a separately documented future option. Do not claim that file handling is still the primary storage mechanism if SQLite has replaced it.

## 4. Target Architecture

Use a simple layered architecture. Avoid unnecessary microservices, a web server, or a complicated plugin system.

```text
+---------------------------------------------------------+
|                 Qt Widgets Desktop UI                  |
| Login | Dashboard | Patients | Doctors | Appointments  |
| Records | Prescriptions | Billing | Reports | Settings |
+-----------------------------+---------------------------+
                              |
                              v
+---------------------------------------------------------+
|              Application / Use-Case Layer               |
| LoginService | PatientService | AppointmentService      |
| RecordService | PrescriptionService | BillingService    |
| ReportService | Validation and workflow rules           |
+-----------------------------+---------------------------+
                              |
                              v
+---------------------------------------------------------+
|                 Existing Domain / OOP                   |
| Person, Patient, Doctor, Receptionist, Date,             |
| Appointment, Medicine, Prescription, and related models  |
+-----------------------------+---------------------------+
                              |
                              v
+---------------------------------------------------------+
|                  Repository / Data Layer                |
| PatientRepository | DoctorRepository | ...              |
| Initial: legacy file adapter, if needed                 |
| Target: SQLite implementation                            |
+-----------------------------+---------------------------+
                              |
                              v
+---------------------------------------------------------+
|        Local application data directory / SQLite        |
| Database, backups, logs (no secrets in logs)             |
+---------------------------------------------------------+
```

### Layer responsibilities

**UI layer**
- Displays data and collects user input.
- Shows validation errors and operation results.
- Calls application services.
- Must not directly read or write `.dat` files or execute SQL.

**Application/service layer**
- Implements use cases such as registering a patient, booking an appointment, issuing a prescription, and generating a bill.
- Applies business rules and checks whether an operation is allowed.
- Coordinates domain objects and repositories.

**Domain layer**
- Contains the core C++ classes and healthcare rules.
- Should not depend on Qt widgets or database-specific code.
- Keep existing class behaviour unless a change is required to fix a verified defect.

**Repository/data layer**
- Loads and saves data.
- Hides whether data is stored in legacy text files or SQLite.
- Reports failures to the caller rather than silently ignoring them.

## 5. Proposed Repository Structure

Refactor incrementally. The structure below is the **target**, not a claim about the current files. Adapt it after inspecting the repository and identifying the actual entry point and source files.

```text
e-Healthcare-management-system/
├── README.md
├── SOFTWARE_MODERNIZATION.md
├── CMakeLists.txt
├── docs/
│   ├── current-behaviour.md
│   ├── architecture.md
│   └── data-migration.md
├── src/
│   ├── main.cpp
│   ├── app/
│   │   └── ApplicationController.cpp
│   ├── domain/
│   │   ├── Person.cpp
│   │   ├── Patient.cpp
│   │   ├── Doctor.cpp
│   │   ├── Receptionist.cpp
│   │   ├── Appointment.cpp
│   │   ├── Date.cpp
│   │   ├── Medicine.cpp
│   │   └── Prescription.cpp
│   ├── services/
│   │   ├── AuthenticationService.cpp
│   │   ├── PatientService.cpp
│   │   ├── DoctorService.cpp
│   │   ├── AppointmentService.cpp
│   │   ├── RecordService.cpp
│   │   ├── PrescriptionService.cpp
│   │   ├── BillingService.cpp
│   │   └── ReportService.cpp
│   ├── repositories/
│   │   ├── PatientRepository.h
│   │   ├── DoctorRepository.h
│   │   ├── AppointmentRepository.h
│   │   └── sqlite/
│   └── ui/
│       ├── LoginWindow.cpp
│       ├── MainWindow.cpp
│       ├── PatientWidget.cpp
│       ├── DoctorWidget.cpp
│       ├── AppointmentWidget.cpp
│       ├── RecordsWidget.cpp
│       ├── PrescriptionWidget.cpp
│       ├── BillingWidget.cpp
│       └── ReportsWidget.cpp
├── tests/
├── resources/
│   ├── icons/
│   └── styles/
├── data/                 # Runtime data; normally not committed
└── legacy-data/          # Optional, backed-up sample/import data only
```

Use `.h`/`.cpp` pairs where useful. Do not create dozens of empty files at the beginning. Move code into a new file only when its responsibilities are understood and the project still builds.

**Important:** Keep real patient data, generated database files, passwords, and local logs out of Git. Add appropriate runtime-data paths to `.gitignore`.

## 6. GUI Screens and Navigation

Create a clear, professional desktop interface. A left navigation sidebar and a main content area are suitable, but the UI must support the same operations as the existing program.

### 6.1 Login window
- Username and password fields.
- Clear login failure message without revealing whether a specific username exists.
- Role-appropriate access after successful authentication.
- Logout option.

Do not treat hard-coded demo credentials from the old source as secure production credentials. Remove default credentials from the final setup or clearly mark them as development-only and require a password change. Never store plaintext passwords in the database.

### 6.2 Dashboard
- Summary cards for relevant counts, such as patients, doctors, appointments, and outstanding bills, if those values can be computed reliably from stored data.
- Quick actions for common workflows.
- No invented analytics or placeholder values presented as real data.

### 6.3 Patient management
- List/search patients.
- View patient details.
- Add, edit, and delete patients where the current application permits those operations.
- Validate required fields and prevent duplicate identifiers.

### 6.4 Doctor management
- List/search doctors.
- View details and add/edit/delete according to existing permissions and behaviour.
- Validate identifiers and required fields.

### 6.5 Appointments
- Create and view appointments.
- Select an existing patient and doctor.
- Display date/time and status if supported by the existing model.
- Validate date input and any scheduling constraints that are already part of the current logic.
- Do not invent new scheduling rules without documenting and agreeing on them.

### 6.6 Medical records
- Search and display records for the selected patient.
- Add or update records according to the existing implementation and permissions.
- Keep patient-record associations intact.

### 6.7 Prescriptions and medicines
- View and manage prescriptions.
- Preserve the existing relationship between prescriptions and medicine details.
- Validate required medicine and prescription fields.

### 6.8 Billing
- Create and display bills using the existing calculation rules.
- Validate amounts and display totals clearly.
- Do not change billing calculations during UI migration without a separate, tested change.

### 6.9 Reports
- Reproduce reports already supported by the console program.
- Add export features only after core functionality works and the team agrees on the format.

### 6.10 Settings and data utilities
- Show the active local data/database location.
- Provide a safe backup option.
- Any data import, conversion, or reset action must explain its effect and request confirmation.

The final screen list must be reconciled with the actual menus in the repository. Existing features take precedence over this illustrative screen list.

## 7. Data Storage and Migration Plan

### Phase A — Understand the existing format
1. Find every file read or written by the current program.
2. Inspect the matching `load()`, `save()`, initialization, update, and delete functions.
3. Document each field, its type, its delimiter, and the record relationships.
4. Check how the code handles missing files, empty fields, delimiters inside text, malformed rows, and duplicate IDs.
5. Back up all current `.dat` files before testing changes.

Do not assume that every `.dat` file has the same format. The extension does not determine whether a file is text or binary.

### Phase B — Define a storage boundary
Create repository interfaces for the main entities, for example:

```cpp
class PatientRepository {
public:
    virtual ~PatientRepository() = default;

    virtual bool add(const Patient& patient) = 0;
    virtual bool update(const Patient& patient) = 0;
    virtual bool removeById(int patientId) = 0;
    virtual std::optional<Patient> findById(int patientId) = 0;
    virtual std::vector<Patient> getAll() = 0;
};
```

This is an architectural example, not drop-in code. Adjust the return types and entity constructors to match the real classes. Include `<optional>` and `<vector>` as needed and use the same C++ standard consistently. A repository interface should communicate errors clearly; if exceptions or a result type are already used, follow the project's convention.

Initially, a legacy-file implementation can preserve existing behaviour. The UI and service layers should depend on the repository interface, not on file names or delimiter logic.

### Phase C — Design SQLite schema
After the current model and file formats have been verified, design tables for the actual entities. Likely tables include patients, doctors, appointments, medical records, prescriptions, prescription medicines, and bills. Exact columns and foreign keys must be derived from the real code.

Use:
- Primary keys and appropriate unique constraints.
- Foreign keys for relationships.
- Prepared statements (`QSqlQuery`) rather than string-concatenated SQL.
- Transactions for multi-step operations that must succeed or fail together.
- Explicit handling of database errors.
- A schema version or migration mechanism if the schema may change.

Store the database in a predictable per-user application-data directory, not in a temporary build folder. Explain the chosen path in the README. Keep the database file out of version control unless a deliberately anonymized sample database is required.

### Phase D — Import legacy records
1. Write a one-time importer that reads copies of the legacy files.
2. Validate each row and report malformed records.
3. Preserve original IDs and relationships where possible.
4. Import related entities in a safe order.
5. Use a transaction and roll back on a failed import.
6. Produce a summary of imported, skipped, and invalid records.
7. Compare counts and representative records between the original data and the imported database.
8. Never silently discard records or overwrite the only copy of the source data.

### Phase E — Verify data integrity
Test add, read, update, and delete operations. Confirm that deleting or updating one entity does not leave unintended orphaned appointments, records, prescriptions, or bills. Decide and document the correct behaviour based on the existing application rules; do not cascade-delete healthcare history by default.

## 8. Authentication, Privacy, and Reliability

This is an educational local application, not a certified clinical system. Nevertheless, use safe software practices:

- Do not keep plaintext passwords in source code or persistent storage.
- Use a suitable password-hashing library or platform-supported secure authentication approach; never invent a custom hashing algorithm.
- Treat any old hard-coded credentials as insecure demo data.
- Enforce role-based permissions in the service layer, not only by hiding UI buttons.
- Validate all input before saving it.
- Use prepared database statements.
- Avoid printing patient details, passwords, or other sensitive data in logs.
- Handle file/database errors and show actionable messages.
- Create backups before migrations and destructive actions.
- Do not use real patient information in demo screenshots, test fixtures, or the public repository.
- Do not claim regulatory compliance, encryption at rest, or production-grade security unless it has been implemented and verified.

## 9. Build and Run Requirements

Use a supported C++ compiler and a matching Qt installation with the Widgets and SQL modules and SQLite driver.

A developer should be able to:

1. Install the required C++ toolchain, CMake, and Qt.
2. Clone the repository.
3. Configure the project with CMake.
4. Build the application.
5. Run the desktop executable.
6. Use the app without a network connection.
7. Find the local database and backup instructions in the README.

The exact commands depend on the final Qt version, compiler, and project configuration. Add verified commands to `README.md` after the first working build. Do not publish guessed commands as tested instructions.

## 10. Incremental Implementation Roadmap

### Milestone 1 — Audit and baseline
- Read the whole source and README.
- Identify the actual entry point, compiler assumptions, classes, menus, and persistence behaviour.
- Build and run the existing program if possible.
- Record known bugs and take a backup of sample data.
- Create a feature checklist and baseline test cases.

**Deliverable:** `docs/current-behaviour.md` and a working baseline or a list of reproducible build blockers.

### Milestone 2 — Modern C++ cleanup
- Replace obsolete compiler-specific constructs only where needed.
- Establish the chosen C++ standard.
- Separate declarations and implementations where useful.
- Remove duplicate code and fix build errors without changing business behaviour.
- Resolve undefined or unused functions after confirming intended behaviour.
- Add validation and error handling around persistence operations.

**Deliverable:** The existing console version builds with the selected modern toolchain and passes baseline tests.

### Milestone 3 — Separate business logic from UI
- Move workflows into C++ services.
- Move storage access behind repository interfaces.
- Keep domain classes independent of Qt UI widgets.
- Add unit tests for important business rules.

**Deliverable:** The core logic can be tested without clicking through the GUI.

### Milestone 4 — Build the desktop UI
- Create the Qt Widgets application and main window.
- Implement login and navigation.
- Add one module at a time, beginning with the simplest verified CRUD workflow.
- Connect UI events to services, not directly to file or SQL operations.
- Display loading, empty, success, and error states appropriately.

**Deliverable:** A locally runnable desktop UI with core workflows connected to the existing logic.

### Milestone 5 — Persistent storage
- Keep the file adapter while the UI is being verified, or migrate to SQLite if approved.
- If migrating, implement the schema, repository implementations, and legacy-data importer.
- Test transactions, invalid input, duplicate IDs, and failed writes.
- Document the database location and backup/restore process.

**Deliverable:** Reliable persistence across application restarts, with no unexplained loss of legacy data.

### Milestone 6 — Testing and packaging
- Test every role and module.
- Test empty data, malformed input, missing files/database, and failed operations.
- Test on a clean machine or a clean user profile.
- Document installation and build steps.
- Package the application and required runtime dependencies as appropriate for the target operating system.

**Deliverable:** A reproducible local build and a release candidate suitable for a classroom demonstration.

## 11. Definition of Done

Do not call the modernization complete until all applicable items below have been verified.

- [ ] The application opens as a desktop GUI.
- [ ] It runs locally without a hosted backend or internet connection.
- [ ] C++ remains the primary application language.
- [ ] Existing healthcare modules and important workflows are preserved.
- [ ] Role-specific actions are enforced by the application logic.
- [ ] Data persists after closing and reopening the application.
- [ ] Existing `.dat` data is either supported or imported with a documented, tested procedure.
- [ ] No migration deletes or overwrites the only copy of existing data.
- [ ] Invalid inputs and storage failures produce clear errors.
- [ ] Key CRUD and business rules have automated or documented repeatable tests.
- [ ] Build and run instructions have been tested on a clean setup.
- [ ] No real patient data, secrets, or local database files are accidentally committed.
- [ ] Known limitations and unimplemented features are documented honestly.

## 12. Instructions for AI Coding Assistants and Contributors

Anyone—human or AI—working on this repository must follow these rules:

1. **Inspect before editing.** Read the README, source files, build configuration, and actual data format before proposing changes.
2. **Establish the baseline.** Identify how the project currently builds and which workflows actually work.
3. **Do not replace the project wholesale.** Preserve its domain classes, business rules, and features unless a change is requested and justified.
4. **Use C++ for application logic.** Prefer Qt Widgets for the desktop UI and Qt SQL/SQLite for local database access if the team adopts the proposed stack. Do not introduce a JavaScript frontend, Python backend, PHP application, or web server.
5. **Make small, buildable changes.** After each meaningful refactor, compile and test before proceeding.
6. **Do not guess missing requirements.** If the source does not establish a rule, document the uncertainty and ask the team or preserve current behaviour.
7. **Avoid fake implementations.** Do not add buttons that do nothing, fabricated dashboard statistics, dummy persistence, or success messages when an operation fails.
8. **Preserve data.** Back up legacy files before changing formats. Never run destructive migrations on the only copy of user data.
9. **Keep UI and storage separate.** Widgets should call services; services should use repositories; domain classes should not depend on GUI widgets.
10. **Do not commit generated/private data.** Check `.gitignore` before adding database files, logs, credentials, or real healthcare information.
11. **Document changes.** Update README/build instructions and this document when the architecture, data format, or workflow changes.
12. **Report verification honestly.** State which build commands and tests were actually run, their results, and what remains unverified.

### Required response format when an AI makes a code change

After implementing a task, report:

- **Files changed**
- **What changed and why**
- **Build command used**
- **Tests run and results**
- **Manual verification still needed**
- **Known limitations or follow-up tasks**

Do not claim a feature works unless it was verified or clearly label it as untested.

## 13. Decisions to Confirm Before Full Implementation

The team should resolve these decisions before a large rewrite:

1. **Operating system:** Is the first release Windows-only, or must it also support Linux/macOS?
2. **Storage requirement:** Must the submitted version continue using `.dat` files to demonstrate file handling, or is SQLite acceptable for the final application?
3. **GUI choice:** Approve Qt Widgets as the C++ desktop framework.
4. **Compiler/toolchain:** Select a supported compiler and Qt version that all team members can install.
5. **Data migration:** Is preserving existing local data required, or can the team use fresh demonstration data?
6. **Scope:** Which existing features are mandatory for the first desktop release?

Unless the team decides otherwise, the recommended direction is **C++ + Qt Widgets + local SQLite**, with a staged migration that preserves the existing business logic and safely handles old `.dat` files.

---

## Final Principle

**Modernize the interface and architecture without changing the application's purpose.** First understand and preserve the current C++ healthcare workflows; then separate the logic, add the desktop UI, and improve persistence in small, tested steps.

---

## Recorded Decisions (added during implementation)

- **No GUI toolkit:** Qt Widgets is not used. The interface remains a C++17 console menu program.
- **No SQL / SQLite:** storage stays in the existing `.dat` text files behind repository interfaces; sections on SQLite, schema design and the importer are not implemented. Legacy files are read directly, without conversion.
- **Compiler/standard:** C++17, CMake, OpenSSL (for PBKDF2 only). Verified on Ubuntu 24.04 / GCC 13 only.
- **Authentication:** default demo logins removed; the first run creates an administrator. Patient logins are linked to one patient ID and see only their own data (a deliberate change from the original; to be confirmed by the team).
- Details of preserved behaviour and deliberate fixes: `docs/current-behaviour.md`; architecture: `docs/architecture.md`.
