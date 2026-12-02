#include "services/ReportService.h"

namespace ehc {

namespace {
template <class T>
Status collect(const Result<std::vector<T>>& r, std::size_t& count, SystemReport& report) {
    if (!r) return r.status();
    count = r.value().size();
    report.warnings.insert(report.warnings.end(), r.warnings().begin(), r.warnings().end());
    return Status::success();
}
}  // namespace

Result<SystemReport> ReportService::generate(const Session& session) const {
    if (Status s = requirePermission(session, Permission::ViewReports); !s)
        return Result<SystemReport>::failure(s.message);

    SystemReport report;
    if (Status s = collect(patients_.getAll(), report.patients, report); !s)
        return Result<SystemReport>::failure(s.message);
    if (Status s = collect(doctors_.getAll(), report.doctors, report); !s)
        return Result<SystemReport>::failure(s.message);
    if (Status s = collect(appointments_.getAll(), report.appointments, report); !s)
        return Result<SystemReport>::failure(s.message);
    if (Status s = collect(records_.getAll(), report.records, report); !s)
        return Result<SystemReport>::failure(s.message);
    if (Status s = collect(prescriptions_.getAll(), report.prescriptions, report); !s)
        return Result<SystemReport>::failure(s.message);

    auto bills = bills_.getAll();
    if (Status s = collect(bills, report.bills, report); !s)
        return Result<SystemReport>::failure(s.message);
    for (const auto& b : bills.value()) report.totalBillValue += b.total();

    return Result<SystemReport>::success(std::move(report));
}

Result<std::string> DataService::location(const Session& session) const {
    if (Status s = requirePermission(session, Permission::ManageData); !s)
        return Result<std::string>::failure(s.message);
    return Result<std::string>::success(storage_.location());
}

Result<std::string> DataService::createBackup(const Session& session) const {
    if (Status s = requirePermission(session, Permission::ManageData); !s)
        return Result<std::string>::failure(s.message);
    return storage_.createBackup();
}

}  // namespace ehc
