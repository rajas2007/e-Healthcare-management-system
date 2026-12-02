# Current behaviour: inventory, kept quirks and deliberate changes

Source of truth: `legacy/EHealthcare_Course_Project_TurboCPP.cpp` (read in full).
Not yet verified: the original could not be compiled here (Turbo C++ headers),
so its behaviour is taken from reading the code, not from running it.

## Feature inventory (all preserved)

| Role | Menu |
|---|---|
| Admin | Patients (add, view, search by ID/name, sort by ID) / Doctors (add, view, search by ID/name/specialization) / Appointments (book, view, cancel) / Medical records (add, view) / Prescriptions (create, view) / Billing (generate, view) / Reports / OOP demonstration |
| Doctor | View patients, view appointments, add record, create prescription, view records, view prescriptions |
| Patient | Book appointment, view appointments, medical records, prescriptions, bills |
| Everyone | Login, About |

New menu items (needed by the modernization plan): *User Accounts*, *Settings &
Data* (location, backup) for admins, and *Change My Password* for all roles.

## Data files (`|` delimited text, one record per line)

| File | Fields |
|---|---|
| patients.dat | id, name, age, gender, phone, email, bloodGroup, problem, emergencyContact |
| doctors.dat | id, name, age, gender, phone, email, specialization, fee |
| appointments.dat | id, patientId, doctorId, day, month, year, hour, reason, status (BOOKED/CANCELLED) |
| records.dat | id, patientId, doctorId, day, month, year, diagnosis, treatment, testResult, notes |
| prescriptions.dat | **legacy:** id, patientId, doctorId, day, month, year, instructions. **now:** the same 7 fields + medicineName, dosage, frequency, durationDays |
| bills.dat | id, patientId, consultation, medicine, tests, room, discount, tax, total, status (PAID/UNPAID) |
| users.dat (new) | username, ROLE, linkedPatientId, iterations, saltHex, hashHex |

Old files are read as they are; nothing is converted, deleted or rewritten on
start-up. Rows that cannot be read are **kept in the file and reported as a
warning** on the list/report screens, never silently dropped. Numbers written by
the new version use two decimals; the old program can still read the files
(it ignores the extra prescription fields).

## Original quirks that are kept on purpose

- A cancelled appointment still blocks the doctor's date/hour slot.
- Medical records and prescriptions require an existing **patient**, but the
  doctor ID is not verified (the original check used the wrong ID and was
  non-blocking). `RecordService`/`PrescriptionService` have an optional strict
  mode (`requireExistingDoctor`); it is off by default.
- Search is case-sensitive substring matching. Only admins can search/sort.
- Doctors can view patients but not search them; patients cannot list doctors.
- `Receptionist` exists as a class but has no menu or storage; `Bill::markPaid`
  exists but no screen calls it.
- Bill formula unchanged: `subtotal = consultation + medicine + tests + room -
  discount` (minimum 0); `total = subtotal + subtotal * tax / 100`.

## Defects found in the original and what changed

| # | Original behaviour | Now |
|---|---|---|
| 1 | The medicine of a prescription was never written to disk | Stored in 4 extra trailing fields; legacy rows still load (empty medicine) |
| 2 | Cancelling an appointment loaded at most 200 rows and rewrote the file, **deleting every appointment after the 200th** | No limit; only the matching row changes; unreadable rows are preserved; file replaced atomically |
| 3 | `strtok` skipped empty fields, so a record with an empty phone/email loaded with shifted fields | Empty fields are preserved |
| 4 | Fixed `char[]` buffers, `strcpy`, 800-char line limit (overflow risk) | `std::string`; same maximum field lengths are enforced by validation |
| 5 | A `|` or newline typed into a text field corrupted the file | Rejected with a clear message |
| 6 | Duplicate IDs checked only for patients and doctors | Checked for every entity (legacy duplicates are tolerated when reading) |
| 7 | Letters typed at a numeric prompt caused an endless loop | Prompt asks again; dates, hours, amounts, ages, tax are validated |
| 8 | Hard-coded plaintext logins | Removed; first-run admin setup, PBKDF2 hashes, same error for unknown user or wrong password |
| 9 | Any patient login could see **all** patients' records, prescriptions and bills | **New rule (please confirm):** a patient login is linked to one patient ID and sees/books only its own data |
| 10 | Cancelling changed every row with the same ID | Only the first matching row (duplicate IDs can only exist in legacy data) |
| 11 | `float` money, default stream formatting | `double`, written with two decimals (same formula) |
| 12 | Reports counted file lines (including blank/damaged ones) | Counts valid records; damaged rows are listed as warnings |
| 13 | Data lived in the current working directory | Per-user data folder by default; `--data-dir .` keeps the old behaviour |
| 14 | `clrscr/getch/delay` (Turbo C++ only) | Portable console code; "Press Enter to continue" |
