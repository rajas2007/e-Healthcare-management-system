#pragma once
#include <string>

#include "domain/Date.h"

namespace ehc {

// Composition: a Prescription contains a Medicine.
class Medicine {
public:
    Medicine() = default;
    Medicine(std::string name, std::string dosage, std::string frequency, int durationDays)
        : name_(std::move(name)), dosage_(std::move(dosage)), frequency_(std::move(frequency)),
          durationDays_(durationDays) {}

    const std::string& name() const { return name_; }
    const std::string& dosage() const { return dosage_; }
    const std::string& frequency() const { return frequency_; }
    int durationDays() const { return durationDays_; }

    std::string describe() const;

private:
    std::string name_;
    std::string dosage_;
    std::string frequency_;
    int durationDays_ = 0;
};

enum class AppointmentStatus { Booked, Cancelled };

class Appointment {
public:
    Appointment() = default;
    Appointment(int id, int patientId, int doctorId, Date date, int hour, std::string reason,
                AppointmentStatus status = AppointmentStatus::Booked)
        : id_(id), patientId_(patientId), doctorId_(doctorId), date_(date), hour_(hour),
          reason_(std::move(reason)), status_(status) {}

    int id() const { return id_; }
    int patientId() const { return patientId_; }
    int doctorId() const { return doctorId_; }
    const Date& date() const { return date_; }
    int hour() const { return hour_; }
    const std::string& reason() const { return reason_; }
    AppointmentStatus status() const { return status_; }

    void cancel() { status_ = AppointmentStatus::Cancelled; }
    bool isCancelled() const { return status_ == AppointmentStatus::Cancelled; }
    bool sameSlot(const Appointment& other) const {
        return doctorId_ == other.doctorId_ && date_ == other.date_ && hour_ == other.hour_;
    }

    std::string describe() const;

private:
    int id_ = 0;
    int patientId_ = 0;
    int doctorId_ = 0;
    Date date_;
    int hour_ = 0;
    std::string reason_;
    AppointmentStatus status_ = AppointmentStatus::Booked;
};

class MedicalRecord {
public:
    MedicalRecord() = default;
    MedicalRecord(int id, int patientId, int doctorId, Date visitDate, std::string diagnosis,
                  std::string treatment, std::string testResult, std::string notes)
        : id_(id), patientId_(patientId), doctorId_(doctorId), visitDate_(visitDate),
          diagnosis_(std::move(diagnosis)), treatment_(std::move(treatment)),
          testResult_(std::move(testResult)), notes_(std::move(notes)) {}

    int id() const { return id_; }
    int patientId() const { return patientId_; }
    int doctorId() const { return doctorId_; }
    const Date& visitDate() const { return visitDate_; }
    const std::string& diagnosis() const { return diagnosis_; }
    const std::string& treatment() const { return treatment_; }
    const std::string& testResult() const { return testResult_; }
    const std::string& notes() const { return notes_; }

    std::string describe() const;

private:
    int id_ = 0;
    int patientId_ = 0;
    int doctorId_ = 0;
    Date visitDate_;
    std::string diagnosis_;
    std::string treatment_;
    std::string testResult_;
    std::string notes_;
};

class Prescription {
public:
    Prescription() = default;
    Prescription(int id, int patientId, int doctorId, Date date, Medicine medicine,
                 std::string instructions)
        : id_(id), patientId_(patientId), doctorId_(doctorId), date_(date),
          medicine_(std::move(medicine)), instructions_(std::move(instructions)) {}

    int id() const { return id_; }
    int patientId() const { return patientId_; }
    int doctorId() const { return doctorId_; }
    const Date& date() const { return date_; }
    const Medicine& medicine() const { return medicine_; }
    const std::string& instructions() const { return instructions_; }

    std::string describe() const;

private:
    int id_ = 0;
    int patientId_ = 0;
    int doctorId_ = 0;
    Date date_;
    Medicine medicine_;
    std::string instructions_;
};

enum class PaymentStatus { Unpaid, Paid };

class Bill {
public:
    Bill() = default;
    // Creates a new, unpaid bill and calculates its total.
    Bill(int id, int patientId, double consultation, double medicineCharge, double testCharge,
         double roomCharge, double discount, double taxPercent);
    // Rebuilds a bill exactly as stored (the stored total is kept as-is).
    static Bill restore(int id, int patientId, double consultation, double medicineCharge,
                        double testCharge, double roomCharge, double discount, double taxPercent,
                        double total, PaymentStatus status);

    // Same formula as the original program:
    //   subtotal = consultation + medicine + tests + room - discount (min 0)
    //   total    = subtotal + subtotal * tax / 100
    void calculate();
    void markPaid() { status_ = PaymentStatus::Paid; }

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

    std::string describe() const;

    // Operator overloading (kept from the original).
    bool operator>(const Bill& other) const { return total_ > other.total_; }

    // Friend function (kept from the original): reads the private total.
    friend std::string billTotalViaFriend(const Bill& bill);

private:
    int id_ = 0;
    int patientId_ = 0;
    double consultation_ = 0;
    double medicineCharge_ = 0;
    double testCharge_ = 0;
    double roomCharge_ = 0;
    double discount_ = 0;
    double tax_ = 0;
    double total_ = 0;
    PaymentStatus status_ = PaymentStatus::Unpaid;
};

std::string billTotalViaFriend(const Bill& bill);

}  // namespace ehc
