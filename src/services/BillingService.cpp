#include "services/BillingService.h"

#include "services/Lookup.h"
#include "services/Validation.h"

namespace ehc {

Result<Bill> BillingService::generate(const Session& session, const Bill& input) const {
    if (Status s = requirePermission(session, Permission::GenerateBill); !s)
        return Result<Bill>::failure(s.message);
    if (Status s = validate(input); !s) return Result<Bill>::failure(s.message);
    if (Status s = requireNotExists(bills_, input.id(), "Bill"); !s)
        return Result<Bill>::failure(s.message);
    if (Status s = requireExists(patients_, input.patientId(), "Patient"); !s)
        return Result<Bill>::failure(s.message);

    // New bills always start unpaid with a freshly calculated total.
    Bill bill(input.id(), input.patientId(), input.consultation(), input.medicineCharge(),
              input.testCharge(), input.roomCharge(), input.discount(), input.tax());
    if (Status s = bills_.add(bill); !s) return Result<Bill>::failure(s.message);
    return Result<Bill>::success(bill);
}

Result<std::vector<Bill>> BillingService::list(const Session& session, int patientId) const {
    if (Status s = requirePermission(session, Permission::ViewBills); !s)
        return Result<std::vector<Bill>>::failure(s.message);
    auto all = bills_.getAll();
    if (!all) return all;
    int wanted = session.isPatient() ? session.linkedPatientId : patientId;
    if (wanted == 0) return all;
    std::vector<Bill> matches;
    for (const auto& b : all.value())
        if (b.patientId() == wanted) matches.push_back(b);
    return Result<std::vector<Bill>>::success(std::move(matches), all.warnings());
}

}  // namespace ehc
