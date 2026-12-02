#include "domain/Person.h"

#include "domain/Format.h"

namespace ehc {

std::string Person::describeCommon() const {
    return "ID           : " + std::to_string(id_) + "\n" +
           "Name         : " + name_ + "\n" +
           "Age          : " + std::to_string(age_) + "\n" +
           "Gender       : " + gender_ + "\n" +
           "Phone        : " + phone_ + "\n" +
           "Email        : " + email_ + "\n";
}

std::string Patient::describe() const {
    return "\nPATIENT DETAILS\n" + divider() + "\n" + describeCommon() +
           "Blood Group  : " + bloodGroup_ + "\n" +
           "Health Issue : " + problem_ + "\n" +
           "Emergency No.: " + emergencyContact_ + "\n";
}

std::string Doctor::describe() const {
    return "\nDOCTOR DETAILS\n" + divider() + "\n" + describeCommon() +
           "Specialization: " + specialization_ + "\n" +
           "Consultation Fee: Rs. " + formatMoney(consultationFee_) + "\n";
}

std::string Receptionist::describe() const {
    return "\nRECEPTIONIST DETAILS\n" + divider() + "\n" + describeCommon() +
           "Employee Code: " + employeeCode_ + "\n";
}

}  // namespace ehc
