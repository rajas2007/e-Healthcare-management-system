#pragma once
// Input validation for every entity. Each function returns the first problem
// found, with a message that can be shown to the user as-is.
#include <string>

#include "common/Result.h"
#include "domain/Clinical.h"
#include "domain/Person.h"

namespace ehc {

Status validate(const Patient& p);
Status validate(const Doctor& d);
Status validate(const Appointment& a);
Status validate(const MedicalRecord& r);
Status validate(const Prescription& p);
Status validate(const Bill& b);

Status validateUsername(const std::string& username);
Status validatePassword(const std::string& password);

}  // namespace ehc
