#pragma once
#include <vector>

#include "repositories/Repositories.h"
#include "services/Permissions.h"

namespace ehc {

class BillingService {
public:
    BillingService(BillRepository& bills, PatientRepository& patients)
        : bills_(bills), patients_(patients) {}

    // The total is always recalculated here with the original formula; a total
    // supplied by the caller is never trusted.
    Result<Bill> generate(const Session& session, const Bill& bill) const;
    // patientId 0 = all bills. Patient accounts always get only their own.
    Result<std::vector<Bill>> list(const Session& session, int patientId) const;

private:
    BillRepository& bills_;
    PatientRepository& patients_;
};

}  // namespace ehc
