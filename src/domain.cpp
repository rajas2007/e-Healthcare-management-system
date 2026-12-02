#ifndef EHC_DOMAIN_CPP
#define EHC_DOMAIN_CPP

#include <iomanip>
#include <sstream>
#include <string>

#include "result.cpp"

using namespace std;

namespace ehc {

// ============================================================================
// 2. DOMAIN MODELS & FORMATTING
// ============================================================================

namespace limits {
const size_t kName = 49;
const size_t kGender = 14;
const size_t kPhone = 19;
const size_t kEmail = 59;
const size_t kBloodGroup = 9;
const size_t kProblem = 99;
const size_t kEmergency = 49;
const size_t kSpecialization = 59;
const size_t kMedicineName = 49;
const size_t kDosage = 29;
const size_t kFrequency = 29;
const size_t kReason = 99;
const size_t kDiagnosis = 119;
const size_t kTreatment = 119;
const size_t kTestResult = 119;
const size_t kNotes = 149;
const size_t kInstructions = 119;
}  // namespace limits

inline const string& divider() {
    static const string d(62, '-');
    return d;
}

inline string formatMoney(double amount) {
    ostringstream out;
    out << fixed << setprecision(2) << amount;
    return out.str();
}

class Date {
public:
    Date(int day = 1, int month = 1, int year = 2026)
        : day_(day), month_(month), year_(year) {}

    int day() const { return day_; }
    int month() const { return month_; }
    int year() const { return year_; }

    static bool isLeapYear(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

    static int daysInMonth(int m, int y) {
        static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        if (m < 1 || m > 12) return 0;
        return (m == 2 && isLeapYear(y)) ? 29 : days[m - 1];
    }

    bool isValid() const {
        return month_ >= 1 && month_ <= 12 && day_ >= 1 && day_ <= daysInMonth(month_, year_);
    }

    string toString() const {
        return toStr(day_) + "/" + toStr(month_) + "/" + toStr(year_);
    }

    bool operator==(const Date& other) const {
        return day_ == other.day_ && month_ == other.month_ && year_ == other.year_;
    }
    bool operator!=(const Date& other) const { return !(*this == other); }

private:
    int day_;
    int month_;
    int year_;
};

class Person {
public:
    Person() : id_(0), age_(0) {}
    Person(int id, const string& name, int age, const string& gender, const string& phone,
           const string& email)
        : id_(id), name_(name), age_(age), gender_(gender), phone_(phone), email_(email) {}
    virtual ~Person() {}

    virtual string describe() const = 0;

    int id() const { return id_; }
    const string& name() const { return name_; }
    int age() const { return age_; }
    const string& gender() const { return gender_; }
    const string& phone() const { return phone_; }
    const string& email() const { return email_; }

protected:
    string describeCommon() const {
        return "ID           : " + toStr(id_) + "\n" +
               "Name         : " + name_ + "\n" +
               "Age          : " + toStr(age_) + "\n" +
               "Gender       : " + gender_ + "\n" +
               "Phone        : " + phone_ + "\n" +
               "Email        : " + email_ + "\n";
    }

private:
    int id_;
    string name_;
    int age_;
    string gender_;
    string phone_;
    string email_;
};

class Patient : public Person {
public:
    Patient() {}
    Patient(int id, const string& name, int age, const string& gender, const string& phone,
            const string& email, const string& bloodGroup, const string& problem,
            const string& emergencyContact)
        : Person(id, name, age, gender, phone, email),
          bloodGroup_(bloodGroup), problem_(problem), emergencyContact_(emergencyContact) {}

    string describe() const {
        return "\nPATIENT DETAILS\n" + divider() + "\n" + describeCommon() +
               "Blood Group  : " + bloodGroup_ + "\n" +
               "Health Issue : " + problem_ + "\n" +
               "Emergency No.: " + emergencyContact_ + "\n";
    }

    const string& bloodGroup() const { return bloodGroup_; }
    const string& problem() const { return problem_; }
    const string& emergencyContact() const { return emergencyContact_; }

private:
    string bloodGroup_;
    string problem_;
    string emergencyContact_;
};

class Doctor : public Person {
public:
    Doctor() : consultationFee_(0) {}
    Doctor(int id, const string& name, int age, const string& gender, const string& phone,
           const string& email, const string& specialization, double consultationFee)
        : Person(id, name, age, gender, phone, email),
          specialization_(specialization), consultationFee_(consultationFee) {}

    string describe() const {
        return "\nDOCTOR DETAILS\n" + divider() + "\n" + describeCommon() +
               "Specialization: " + specialization_ + "\n" +
               "Consultation Fee: Rs. " + formatMoney(consultationFee_) + "\n";
    }

    const string& specialization() const { return specialization_; }
    double consultationFee() const { return consultationFee_; }

private:
    string specialization_;
    double consultationFee_;
};

class Medicine {
public:
    Medicine() : durationDays_(0) {}
    Medicine(const string& name, const string& dosage, const string& frequency, int durationDays)
        : name_(name), dosage_(dosage), frequency_(frequency), durationDays_(durationDays) {}

    const string& name() const { return name_; }
    const string& dosage() const { return dosage_; }
    const string& frequency() const { return frequency_; }
    int durationDays() const { return durationDays_; }

    string describe() const {
        return "\nMedicine Name: " + name_ + "\nDosage       : " + dosage_ +
               "\nFrequency    : " + frequency_ +
               "\nDuration     : " + toStr(durationDays_) + " days\n";
    }

private:
    string name_;
    string dosage_;
    string frequency_;
    int durationDays_;
};

enum AppointmentStatus { APPT_BOOKED, APPT_CANCELLED };

class Appointment {
public:
    Appointment()
        : id_(0), patientId_(0), doctorId_(0), hour_(0), status_(APPT_BOOKED) {}
    Appointment(int id, int patientId, int doctorId, const Date& date, int hour,
                const string& reason, AppointmentStatus status = APPT_BOOKED)
        : id_(id), patientId_(patientId), doctorId_(doctorId), date_(date), hour_(hour),
          reason_(reason), status_(status) {}

    int id() const { return id_; }
    int patientId() const { return patientId_; }
    int doctorId() const { return doctorId_; }
    const Date& date() const { return date_; }
    int hour() const { return hour_; }
    const string& reason() const { return reason_; }
    AppointmentStatus status() const { return status_; }

    void cancel() { status_ = APPT_CANCELLED; }
    bool isCancelled() const { return status_ == APPT_CANCELLED; }
    bool sameSlot(const Appointment& other) const {
        return doctorId_ == other.doctorId_ && date_ == other.date_ && hour_ == other.hour_;
    }

    string describe() const {
        string hh = (hour_ < 10 ? "0" : "") + toStr(hour_);
        return "\nAppointment ID: " + toStr(id_) +
               "\nPatient ID    : " + toStr(patientId_) +
               "\nDoctor ID     : " + toStr(doctorId_) +
               "\nDate          : " + date_.toString() + "\nTime          : " + hh + ":00" +
               "\nReason        : " + reason_ +
               "\nStatus        : " + (isCancelled() ? "CANCELLED" : "BOOKED") + "\n";
    }

private:
    int id_;
    int patientId_;
    int doctorId_;
    Date date_;
    int hour_;
    string reason_;
    AppointmentStatus status_;
};

class MedicalRecord {
public:
    MedicalRecord() : id_(0), patientId_(0), doctorId_(0) {}
    MedicalRecord(int id, int patientId, int doctorId, const Date& visitDate,
                  const string& diagnosis, const string& treatment, const string& testResult,
                  const string& notes)
        : id_(id), patientId_(patientId), doctorId_(doctorId), visitDate_(visitDate),
          diagnosis_(diagnosis), treatment_(treatment), testResult_(testResult), notes_(notes) {}

    int id() const { return id_; }
    int patientId() const { return patientId_; }
    int doctorId() const { return doctorId_; }
    const Date& visitDate() const { return visitDate_; }
    const string& diagnosis() const { return diagnosis_; }
    const string& treatment() const { return treatment_; }
    const string& testResult() const { return testResult_; }
    const string& notes() const { return notes_; }

    string describe() const {
        return "\nRecord ID : " + toStr(id_) + "\nPatient ID: " + toStr(patientId_) +
               "\nDoctor ID : " + toStr(doctorId_) + "\nVisit Date: " + visitDate_.toString() +
               "\nDiagnosis : " + diagnosis_ + "\nTreatment : " + treatment_ +
               "\nTest Result: " + testResult_ + "\nNotes     : " + notes_ + "\n";
    }

private:
    int id_;
    int patientId_;
    int doctorId_;
    Date visitDate_;
    string diagnosis_;
    string treatment_;
    string testResult_;
    string notes_;
};

class Prescription {
public:
    Prescription() : id_(0), patientId_(0), doctorId_(0) {}
    Prescription(int id, int patientId, int doctorId, const Date& date, const Medicine& medicine,
                 const string& instructions)
        : id_(id), patientId_(patientId), doctorId_(doctorId), date_(date),
          medicine_(medicine), instructions_(instructions) {}

    int id() const { return id_; }
    int patientId() const { return patientId_; }
    int doctorId() const { return doctorId_; }
    const Date& date() const { return date_; }
    const Medicine& medicine() const { return medicine_; }
    const string& instructions() const { return instructions_; }

    string describe() const {
        return "\nPrescription ID: " + toStr(id_) +
               "\nPatient ID     : " + toStr(patientId_) +
               "\nDoctor ID      : " + toStr(doctorId_) +
               "\nDate           : " + date_.toString() + medicine_.describe() +
               "Instructions   : " + instructions_ + "\n";
    }

private:
    int id_;
    int patientId_;
    int doctorId_;
    Date date_;
    Medicine medicine_;
    string instructions_;
};

enum PaymentStatus { BILL_UNPAID, BILL_PAID };

class Bill {
public:
    Bill()
        : id_(0), patientId_(0), consultation_(0), medicineCharge_(0), testCharge_(0),
          roomCharge_(0), discount_(0), tax_(0), total_(0), status_(BILL_UNPAID) {}
    Bill(int id, int patientId, double consultation, double medicineCharge, double testCharge,
         double roomCharge, double discount, double taxPercent)
        : id_(id), patientId_(patientId), consultation_(consultation),
          medicineCharge_(medicineCharge), testCharge_(testCharge), roomCharge_(roomCharge),
          discount_(discount), tax_(taxPercent), total_(0), status_(BILL_UNPAID) {
        calculate();
    }

    static Bill restore(int id, int patientId, double consultation, double medicineCharge,
                        double testCharge, double roomCharge, double discount, double taxPercent,
                        double total, PaymentStatus status) {
        Bill b;
        b.id_ = id;
        b.patientId_ = patientId;
        b.consultation_ = consultation;
        b.medicineCharge_ = medicineCharge;
        b.testCharge_ = testCharge;
        b.roomCharge_ = roomCharge;
        b.discount_ = discount;
        b.tax_ = taxPercent;
        b.total_ = total;
        b.status_ = status;
        return b;
    }

    void calculate() {
        double subtotal = consultation_ + medicineCharge_ + testCharge_ + roomCharge_ - discount_;
        if (subtotal < 0) subtotal = 0;
        total_ = subtotal + (subtotal * tax_ / 100);
    }

    int id() const { return id_; }
    int patientId() const { return patientId_; }
    double consultation() const { return consultation_; }
    double medicineCharge() const { return medicineCharge_; }
    double testCharge() const { return testCharge_; }
    double roomCharge() const { return roomCharge_; }
    double discount() const { return discount_; }
    double tax() const { return tax_; }
    double total() const { return total_; }
    PaymentStatus status() const { return status_; }

    string describe() const {
        const string line(48, '=');
        return "\n" + line + "\n                  PATIENT BILL\n" + line +
               "\nBill ID          : " + toStr(id_) +
               "\nPatient ID       : " + toStr(patientId_) +
               "\nConsultation     : Rs. " + formatMoney(consultation_) +
               "\nMedicine         : Rs. " + formatMoney(medicineCharge_) +
               "\nTests            : Rs. " + formatMoney(testCharge_) +
               "\nRoom Charges     : Rs. " + formatMoney(roomCharge_) +
               "\nDiscount         : Rs. " + formatMoney(discount_) +
               "\nTax              : " + formatMoney(tax_) + "%\n" + string(48, '-') +
               "\nTOTAL            : Rs. " + formatMoney(total_) +
               "\nPAYMENT STATUS   : " + (status_ == BILL_PAID ? "PAID" : "UNPAID") + "\n" +
               line + "\n";
    }

    bool operator>(const Bill& other) const { return total_ > other.total_; }

private:
    int id_;
    int patientId_;
    double consultation_;
    double medicineCharge_;
    double testCharge_;
    double roomCharge_;
    double discount_;
    double tax_;
    double total_;
    PaymentStatus status_;
};

enum Role { ROLE_ADMIN, ROLE_DOCTOR, ROLE_PATIENT };

inline const char* roleToString(Role r) {
    switch (r) {
        case ROLE_ADMIN: return "ADMIN";
        case ROLE_DOCTOR: return "DOCTOR";
        case ROLE_PATIENT: return "PATIENT";
    }
    return "PATIENT";
}

inline bool roleFromString(const string& s, Role& out) {
    if (s == "ADMIN") { out = ROLE_ADMIN; return true; }
    if (s == "DOCTOR") { out = ROLE_DOCTOR; return true; }
    if (s == "PATIENT") { out = ROLE_PATIENT; return true; }
    return false;
}

struct PasswordHash {
    int iterations;
    string saltHex;
    string hashHex;

    PasswordHash() : iterations(0) {}
};

struct UserAccount {
    string username;
    Role role;
    int linkedPatientId;
    PasswordHash password;

    UserAccount() : role(ROLE_PATIENT), linkedPatientId(0) {}
};

}  // namespace ehc

#endif
