#pragma once
#include <string>

namespace ehc {

// Abstract base class (abstraction + polymorphism).
// The old display() that wrote to cout is now describe(), which returns text,
// so the domain layer no longer depends on the console.
class Person {
public:
    Person() = default;
    Person(int id, std::string name, int age, std::string gender, std::string phone,
           std::string email)
        : id_(id), name_(std::move(name)), age_(age), gender_(std::move(gender)),
          phone_(std::move(phone)), email_(std::move(email)) {}
    virtual ~Person() = default;

    virtual std::string describe() const = 0;

    int id() const { return id_; }
    const std::string& name() const { return name_; }
    int age() const { return age_; }
    const std::string& gender() const { return gender_; }
    const std::string& phone() const { return phone_; }
    const std::string& email() const { return email_; }

protected:
    Person(const Person&) = default;
    Person(Person&&) = default;
    Person& operator=(const Person&) = default;
    Person& operator=(Person&&) = default;

    std::string describeCommon() const;

private:
    int id_ = 0;
    std::string name_;
    int age_ = 0;
    std::string gender_;
    std::string phone_;
    std::string email_;
};

class Patient : public Person {
public:
    Patient() = default;
    Patient(int id, std::string name, int age, std::string gender, std::string phone,
            std::string email, std::string bloodGroup, std::string problem,
            std::string emergencyContact)
        : Person(id, std::move(name), age, std::move(gender), std::move(phone), std::move(email)),
          bloodGroup_(std::move(bloodGroup)), problem_(std::move(problem)),
          emergencyContact_(std::move(emergencyContact)) {}

    std::string describe() const override;

    const std::string& bloodGroup() const { return bloodGroup_; }
    const std::string& problem() const { return problem_; }
    const std::string& emergencyContact() const { return emergencyContact_; }

private:
    std::string bloodGroup_;
    std::string problem_;
    std::string emergencyContact_;
};

class Doctor : public Person {
public:
    Doctor() = default;
    Doctor(int id, std::string name, int age, std::string gender, std::string phone,
           std::string email, std::string specialization, double consultationFee)
        : Person(id, std::move(name), age, std::move(gender), std::move(phone), std::move(email)),
          specialization_(std::move(specialization)), consultationFee_(consultationFee) {}

    std::string describe() const override;

    const std::string& specialization() const { return specialization_; }
    double consultationFee() const { return consultationFee_; }

private:
    std::string specialization_;
    double consultationFee_ = 0;
};

// Kept from the original as a hierarchical-inheritance example. The original
// menus never stored or listed receptionists, and that is unchanged.
class Receptionist : public Person {
public:
    Receptionist() = default;
    Receptionist(int id, std::string name, int age, std::string gender, std::string phone,
                 std::string email, std::string employeeCode)
        : Person(id, std::move(name), age, std::move(gender), std::move(phone), std::move(email)),
          employeeCode_(std::move(employeeCode)) {}

    std::string describe() const override;

    const std::string& employeeCode() const { return employeeCode_; }

private:
    std::string employeeCode_;
};

}  // namespace ehc
