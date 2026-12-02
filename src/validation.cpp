#ifndef EHC_VALIDATION_CPP
#define EHC_VALIDATION_CPP

#include <cstddef>
#include <string>

#include "domain.cpp"

using namespace std;

namespace ehc {

// ============================================================================
// 4. VALIDATION
// ============================================================================

namespace validation_detail {

const int kMinYear = 1900;
const int kMaxYear = 2100;
const double kMaxMoney = 1e9;

inline bool isFiniteNum(double v) { return (v == v) && ((v - v) == 0.0); }

inline Status checkText(const char* label, const string& v, size_t maxLen, bool required) {
    if (required && v.find_first_not_of(" \t") == string::npos)
        return Status::failure(string(label) + " is required.");
    if (v.size() > maxLen)
        return Status::failure(string(label) + " must be at most " + toStr(maxLen) +
                               " characters.");
    for (size_t i = 0; i < v.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(v[i]);
        if (c == '|')
            return Status::failure(string(label) + " must not contain the '|' character.");
        if (c < 0x20 || c == 0x7f)
            return Status::failure(string(label) + " contains an invalid control character.");
    }
    return Status::success();
}

inline Status checkId(const char* label, int id) {
    if (id <= 0) return Status::failure(string(label) + " must be a positive number.");
    return Status::success();
}

inline Status checkDate(const char* label, const Date& d) {
    if (!d.isValid() || d.year() < kMinYear || d.year() > kMaxYear)
        return Status::failure(string(label) + " is not a valid date (DD MM YYYY, years " +
                               toStr(kMinYear) + "-" + toStr(kMaxYear) + ").");
    return Status::success();
}

inline Status checkMoney(const char* label, double v) {
    if (!isFiniteNum(v) || v < 0 || v > kMaxMoney)
        return Status::failure(string(label) +
                               " must be an amount between 0 and 1,000,000,000.");
    return Status::success();
}

inline Status checkPhone(const char* label, const string& v) {
    for (size_t i = 0; i < v.size(); ++i) {
        char c = v[i];
        if (!((c >= '0' && c <= '9') || c == '+' || c == '-' || c == ' ' || c == '(' || c == ')'))
            return Status::failure(string(label) +
                                   " may only contain digits, spaces and + - ( ).");
    }
    return Status::success();
}

inline Status checkEmail(const string& v) {
    if (v.empty()) return Status::success();
    size_t at = v.find('@');
    if (at == string::npos || at == 0 || v.find('@', at + 1) != string::npos ||
        v.find('.', at) == string::npos || v[v.size() - 1] == '.' || v.find(' ') != string::npos)
        return Status::failure("Email address is not valid.");
    return Status::success();
}

#define EHC_CHECK(expr)              \
    do {                             \
        Status ehc_s = (expr);       \
        if (!ehc_s.ok) return ehc_s; \
    } while (0)

inline Status validatePerson(const Person& p) {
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

}  // namespace validation_detail

inline Status validate(const Patient& p) {
    EHC_CHECK(validation_detail::validatePerson(p));
    EHC_CHECK(validation_detail::checkText("Blood group", p.bloodGroup(), limits::kBloodGroup, false));
    EHC_CHECK(validation_detail::checkText("Health issue", p.problem(), limits::kProblem, false));
    EHC_CHECK(validation_detail::checkText("Emergency number", p.emergencyContact(),
                                           limits::kEmergency, false));
    EHC_CHECK(validation_detail::checkPhone("Emergency number", p.emergencyContact()));
    return Status::success();
}

inline Status validate(const Doctor& d) {
    EHC_CHECK(validation_detail::validatePerson(d));
    EHC_CHECK(validation_detail::checkText("Specialization", d.specialization(),
                                           limits::kSpecialization, true));
    EHC_CHECK(validation_detail::checkMoney("Consultation fee", d.consultationFee()));
    return Status::success();
}

inline Status validate(const Appointment& a) {
    EHC_CHECK(validation_detail::checkId("Appointment ID", a.id()));
    EHC_CHECK(validation_detail::checkId("Patient ID", a.patientId()));
    EHC_CHECK(validation_detail::checkId("Doctor ID", a.doctorId()));
    EHC_CHECK(validation_detail::checkDate("Appointment date", a.date()));
    if (a.hour() < 0 || a.hour() > 23) return Status::failure("Time hour must be between 0 and 23.");
    EHC_CHECK(validation_detail::checkText("Reason", a.reason(), limits::kReason, false));
    return Status::success();
}

inline Status validate(const MedicalRecord& r) {
    EHC_CHECK(validation_detail::checkId("Record ID", r.id()));
    EHC_CHECK(validation_detail::checkId("Patient ID", r.patientId()));
    EHC_CHECK(validation_detail::checkId("Doctor ID", r.doctorId()));
    EHC_CHECK(validation_detail::checkDate("Visit date", r.visitDate()));
    EHC_CHECK(validation_detail::checkText("Diagnosis", r.diagnosis(), limits::kDiagnosis, true));
    EHC_CHECK(validation_detail::checkText("Treatment", r.treatment(), limits::kTreatment, false));
    EHC_CHECK(validation_detail::checkText("Test result", r.testResult(), limits::kTestResult, false));
    EHC_CHECK(validation_detail::checkText("Doctor notes", r.notes(), limits::kNotes, false));
    return Status::success();
}

inline Status validate(const Prescription& p) {
    EHC_CHECK(validation_detail::checkId("Prescription ID", p.id()));
    EHC_CHECK(validation_detail::checkId("Patient ID", p.patientId()));
    EHC_CHECK(validation_detail::checkId("Doctor ID", p.doctorId()));
    EHC_CHECK(validation_detail::checkDate("Prescription date", p.date()));
    EHC_CHECK(validation_detail::checkText("Medicine name", p.medicine().name(),
                                           limits::kMedicineName, true));
    EHC_CHECK(validation_detail::checkText("Dosage", p.medicine().dosage(), limits::kDosage, false));
    EHC_CHECK(validation_detail::checkText("Frequency", p.medicine().frequency(),
                                           limits::kFrequency, false));
    if (p.medicine().durationDays() < 1 || p.medicine().durationDays() > 3650)
        return Status::failure("Duration must be between 1 and 3650 days.");
    EHC_CHECK(validation_detail::checkText("Instructions", p.instructions(),
                                           limits::kInstructions, false));
    return Status::success();
}

inline Status validate(const Bill& b) {
    EHC_CHECK(validation_detail::checkId("Bill ID", b.id()));
    EHC_CHECK(validation_detail::checkId("Patient ID", b.patientId()));
    EHC_CHECK(validation_detail::checkMoney("Consultation charge", b.consultation()));
    EHC_CHECK(validation_detail::checkMoney("Medicine charge", b.medicineCharge()));
    EHC_CHECK(validation_detail::checkMoney("Test charge", b.testCharge()));
    EHC_CHECK(validation_detail::checkMoney("Room charge", b.roomCharge()));
    EHC_CHECK(validation_detail::checkMoney("Discount", b.discount()));
    if (!validation_detail::isFiniteNum(b.tax()) || b.tax() < 0 || b.tax() > 100)
        return Status::failure("Tax must be a percentage between 0 and 100.");
    return Status::success();
}

#undef EHC_CHECK

inline Status validateUsername(const string& u) {
    if (u.size() < 3 || u.size() > 30)
        return Status::failure("Username must be 3-30 characters long.");
    for (size_t i = 0; i < u.size(); ++i) {
        char c = u[i];
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                  c == '_' || c == '.' || c == '-';
        if (!ok)
            return Status::failure("Username may only contain letters, digits, '_', '.' and '-'.");
    }
    return Status::success();
}

inline Status validatePassword(const string& p) {
    if (p.size() < 8) return Status::failure("Password must be at least 8 characters long.");
    if (p.size() > 128) return Status::failure("Password must be at most 128 characters long.");
    return Status::success();
}

}  // namespace ehc

#endif
