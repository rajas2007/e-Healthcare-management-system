#pragma once
// Storage boundary. Services depend on these interfaces only; they know
// nothing about file names, delimiters or any particular storage technology.
#include <optional>
#include <string>
#include <vector>

#include "common/Result.h"
#include "domain/Clinical.h"
#include "domain/Person.h"
#include "domain/UserAccount.h"

namespace ehc {

template <class T>
class Repository {
public:
    virtual ~Repository() = default;
    virtual Status add(const T& item) = 0;
    // Malformed stored rows are skipped and reported through Result::warnings().
    virtual Result<std::vector<T>> getAll() const = 0;
    virtual Result<std::optional<T>> findById(int id) const = 0;
};

using PatientRepository = Repository<Patient>;
using DoctorRepository = Repository<Doctor>;
using RecordRepository = Repository<MedicalRecord>;
using PrescriptionRepository = Repository<Prescription>;
using BillRepository = Repository<Bill>;

class AppointmentRepository : public Repository<Appointment> {
public:
    // Replaces the stored appointment that has the same id (used to cancel).
    virtual Status update(const Appointment& appointment) = 0;
};

class UserRepository {
public:
    virtual ~UserRepository() = default;
    virtual Status add(const UserAccount& user) = 0;
    virtual Status update(const UserAccount& user) = 0;
    virtual Result<std::vector<UserAccount>> getAll() const = 0;
    virtual Result<std::optional<UserAccount>> findByUsername(const std::string& username) const = 0;
};

// Settings / data utilities that are specific to the storage technology.
class StorageAdmin {
public:
    virtual ~StorageAdmin() = default;
    virtual std::string location() const = 0;
    // Copies all data into a new time-stamped backup; returns the backup location.
    virtual Result<std::string> createBackup() = 0;
};

}  // namespace ehc
