#include "services/Validation.h"

#include <cmath>

#include "domain/Limits.h"

namespace ehc {

namespace {

constexpr int kMinYear = 1900;
constexpr int kMaxYear = 2100;
constexpr double kMaxMoney = 1e9;

Status checkText(const char* label, const std::string& v, std::size_t maxLen, bool required) {
    if (required && v.find_first_not_of(" \t") == std::string::npos)
        return Status::failure(std::string(label) + " is required.");
    if (v.size() > maxLen)
        return Status::failure(std::string(label) + " must be at most " + std::to_string(maxLen) +
                               " characters.");
    for (unsigned char c : v) {
        // '|' is the field separator of the data files; control characters
        // (newlines, ...) would break the one-record-per-line format.
        if (c == '|')
            return Status::failure(std::string(label) + " must not contain the '|' character.");
        if (c < 0x20 || c == 0x7f)
            return Status::failure(std::string(label) + " contains an invalid control character.");
    }
    return Status::success();
}

Status checkId(const char* label, int id) {
    if (id <= 0) return Status::failure(std::string(label) + " must be a positive number.");
    return Status::success();
}

Status checkDate(const char* label, const Date& d) {
    if (!d.isValid() || d.year() < kMinYear || d.year() > kMaxYear)
        return Status::failure(std::string(label) + " is not a valid date (DD MM YYYY, years " +
                               std::to_string(kMinYear) + "-" + std::to_string(kMaxYear) + ").");
    return Status::success();
}

Status checkMoney(const char* label, double v) {
    if (!std::isfinite(v) || v < 0 || v > kMaxMoney)
        return Status::failure(std::string(label) + " must be an amount between 0 and 1,000,000,000.");
    return Status::success();
}

Status checkPhone(const char* label, const std::string& v) {
    for (char c : v)
        if (!((c >= '0' && c <= '9') || c == '+' || c == '-' || c == ' ' || c == '(' || c == ')'))
            return Status::failure(std::string(label) +
                                   " may only contain digits, spaces and + - ( ).");
    return Status::success();
}

Status checkEmail(const std::string& v) {
    if (v.empty()) return Status::success();
    auto at = v.find('@');
    if (at == std::string::npos || at == 0 || v.find('@', at + 1) != std::string::npos ||
        v.find('.', at) == std::string::npos || v.back() == '.' || v.find(' ') != std::string::npos)
        return Status::failure("Email address is not valid.");
    return Status::success();
}

#define EHC_CHECK(expr)                  \
    do {                                 \
        Status ehc_s = (expr);           \
        if (!ehc_s.ok) return ehc_s;     \
    } while (0)

Status validatePerson(const Person& p) {
    EHC_CHECK(checkId("ID", p.id()));
    EHC_CHECK(checkText("Name", p.name(), limits::kName, true));
    if (p.age() < 0 || p.age() > 150) return Status::failure("Age must be between 0 and 150.");
    EHC_CHECK(checkText("Gender", p.gender(), limits::kGender, false));
    EHC_CHECK(checkText("Phone", p.phone(), limits::kPhone, false));
    EHC_CHECK(checkPhone("Phone", p.phone()));
    EHC_CHECK(checkText("Email", p.email(), limits::kEmail, false));
    EHC_CHECK(checkEmail(p.email()));
    return Status::success();
}

}  // namespace

Status validate(const Patient& p) {
    EHC_CHECK(validatePerson(p));
    EHC_CHECK(checkText("Blood group", p.bloodGroup(), limits::kBloodGroup, false));
    EHC_CHECK(checkText("Health issue", p.problem(), limits::kProblem, false));
    EHC_CHECK(checkText("Emergency number", p.emergencyContact(), limits::kEmergency, false));
    EHC_CHECK(checkPhone("Emergency number", p.emergencyContact()));
    return Status::success();
}

Status validate(const Doctor& d) {
    EHC_CHECK(validatePerson(d));
    EHC_CHECK(checkText("Specialization", d.specialization(), limits::kSpecialization, true));
    EHC_CHECK(checkMoney("Consultation fee", d.consultationFee()));
    return Status::success();
}

Status validate(const Appointment& a) {
    EHC_CHECK(checkId("Appointment ID", a.id()));
    EHC_CHECK(checkId("Patient ID", a.patientId()));
    EHC_CHECK(checkId("Doctor ID", a.doctorId()));
    EHC_CHECK(checkDate("Appointment date", a.date()));
    if (a.hour() < 0 || a.hour() > 23) return Status::failure("Time hour must be between 0 and 23.");
    EHC_CHECK(checkText("Reason", a.reason(), limits::kReason, false));
    return Status::success();
}

Status validate(const MedicalRecord& r) {
    EHC_CHECK(checkId("Record ID", r.id()));
    EHC_CHECK(checkId("Patient ID", r.patientId()));
    EHC_CHECK(checkId("Doctor ID", r.doctorId()));
    EHC_CHECK(checkDate("Visit date", r.visitDate()));
    EHC_CHECK(checkText("Diagnosis", r.diagnosis(), limits::kDiagnosis, true));
    EHC_CHECK(checkText("Treatment", r.treatment(), limits::kTreatment, false));
    EHC_CHECK(checkText("Test result", r.testResult(), limits::kTestResult, false));
    EHC_CHECK(checkText("Doctor notes", r.notes(), limits::kNotes, false));
    return Status::success();
}

Status validate(const Prescription& p) {
    EHC_CHECK(checkId("Prescription ID", p.id()));
    EHC_CHECK(checkId("Patient ID", p.patientId()));
    EHC_CHECK(checkId("Doctor ID", p.doctorId()));
    EHC_CHECK(checkDate("Prescription date", p.date()));
    EHC_CHECK(checkText("Medicine name", p.medicine().name(), limits::kMedicineName, true));
    EHC_CHECK(checkText("Dosage", p.medicine().dosage(), limits::kDosage, false));
    EHC_CHECK(checkText("Frequency", p.medicine().frequency(), limits::kFrequency, false));
    if (p.medicine().durationDays() < 1 || p.medicine().durationDays() > 3650)
        return Status::failure("Duration must be between 1 and 3650 days.");
    EHC_CHECK(checkText("Instructions", p.instructions(), limits::kInstructions, false));
    return Status::success();
}

Status validate(const Bill& b) {
    EHC_CHECK(checkId("Bill ID", b.id()));
    EHC_CHECK(checkId("Patient ID", b.patientId()));
    EHC_CHECK(checkMoney("Consultation charge", b.consultation()));
    EHC_CHECK(checkMoney("Medicine charge", b.medicineCharge()));
    EHC_CHECK(checkMoney("Test charge", b.testCharge()));
    EHC_CHECK(checkMoney("Room charge", b.roomCharge()));
    EHC_CHECK(checkMoney("Discount", b.discount()));
    if (!std::isfinite(b.tax()) || b.tax() < 0 || b.tax() > 100)
        return Status::failure("Tax must be a percentage between 0 and 100.");
    return Status::success();
}

Status validateUsername(const std::string& u) {
    if (u.size() < 3 || u.size() > 30)
        return Status::failure("Username must be 3-30 characters long.");
    for (char c : u) {
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                  c == '_' || c == '.' || c == '-';
        if (!ok)
            return Status::failure("Username may only contain letters, digits, '_', '.' and '-'.");
    }
    return Status::success();
}

Status validatePassword(const std::string& p) {
    if (p.size() < 8) return Status::failure("Password must be at least 8 characters long.");
    if (p.size() > 128) return Status::failure("Password must be at most 128 characters long.");
    return Status::success();
}

}  // namespace ehc
