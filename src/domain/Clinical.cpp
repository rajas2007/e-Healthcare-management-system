#include "domain/Clinical.h"

#include "domain/Format.h"

namespace ehc {

std::string Medicine::describe() const {
    return "\nMedicine Name: " + name_ + "\nDosage       : " + dosage_ +
           "\nFrequency    : " + frequency_ +
           "\nDuration     : " + std::to_string(durationDays_) + " days\n";
}

std::string Appointment::describe() const {
    std::string hh = (hour_ < 10 ? "0" : "") + std::to_string(hour_);
    return "\nAppointment ID: " + std::to_string(id_) +
           "\nPatient ID    : " + std::to_string(patientId_) +
           "\nDoctor ID     : " + std::to_string(doctorId_) +
           "\nDate          : " + date_.toString() + "\nTime          : " + hh + ":00" +
           "\nReason        : " + reason_ +
           "\nStatus        : " + (isCancelled() ? "CANCELLED" : "BOOKED") + "\n";
}

std::string MedicalRecord::describe() const {
    return "\nRecord ID : " + std::to_string(id_) + "\nPatient ID: " + std::to_string(patientId_) +
           "\nDoctor ID : " + std::to_string(doctorId_) + "\nVisit Date: " + visitDate_.toString() +
           "\nDiagnosis : " + diagnosis_ + "\nTreatment : " + treatment_ +
           "\nTest Result: " + testResult_ + "\nNotes     : " + notes_ + "\n";
}

std::string Prescription::describe() const {
    return "\nPrescription ID: " + std::to_string(id_) +
           "\nPatient ID     : " + std::to_string(patientId_) +
           "\nDoctor ID      : " + std::to_string(doctorId_) +
           "\nDate           : " + date_.toString() + medicine_.describe() +
           "Instructions   : " + instructions_ + "\n";
}

Bill::Bill(int id, int patientId, double consultation, double medicineCharge, double testCharge,
           double roomCharge, double discount, double taxPercent)
    : id_(id), patientId_(patientId), consultation_(consultation), medicineCharge_(medicineCharge),
      testCharge_(testCharge), roomCharge_(roomCharge), discount_(discount), tax_(taxPercent) {
    calculate();
}

Bill Bill::restore(int id, int patientId, double consultation, double medicineCharge,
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

void Bill::calculate() {
    double subtotal = consultation_ + medicineCharge_ + testCharge_ + roomCharge_ - discount_;
    if (subtotal < 0) subtotal = 0;
    total_ = subtotal + (subtotal * tax_ / 100);
}

std::string Bill::describe() const {
    const std::string line(48, '=');
    return "\n" + line + "\n                  PATIENT BILL\n" + line +
           "\nBill ID          : " + std::to_string(id_) +
           "\nPatient ID       : " + std::to_string(patientId_) +
           "\nConsultation     : Rs. " + formatMoney(consultation_) +
           "\nMedicine         : Rs. " + formatMoney(medicineCharge_) +
           "\nTests            : Rs. " + formatMoney(testCharge_) +
           "\nRoom Charges     : Rs. " + formatMoney(roomCharge_) +
           "\nDiscount         : Rs. " + formatMoney(discount_) +
           "\nTax              : " + formatMoney(tax_) + "%\n" + std::string(48, '-') +
           "\nTOTAL            : Rs. " + formatMoney(total_) +
           "\nPAYMENT STATUS   : " + (status_ == PaymentStatus::Paid ? "PAID" : "UNPAID") + "\n" +
           line + "\n";
}

std::string billTotalViaFriend(const Bill& bill) {
    return "Friend Function Access -> Total: Rs. " + formatMoney(bill.total_);
}

}  // namespace ehc
