#pragma once
// Maximum text lengths. They match the fixed char[] buffers of the original
// Turbo C++ program (buffer size - 1), so legacy data always fits.
#include <cstddef>

namespace ehc::limits {
constexpr std::size_t kName = 49;
constexpr std::size_t kGender = 14;
constexpr std::size_t kPhone = 19;
constexpr std::size_t kEmail = 59;
constexpr std::size_t kBloodGroup = 9;
constexpr std::size_t kProblem = 99;
constexpr std::size_t kEmergency = 49;
constexpr std::size_t kSpecialization = 59;
constexpr std::size_t kEmployeeCode = 19;
constexpr std::size_t kMedicineName = 49;
constexpr std::size_t kDosage = 29;
constexpr std::size_t kFrequency = 29;
constexpr std::size_t kReason = 99;
constexpr std::size_t kDiagnosis = 119;
constexpr std::size_t kTreatment = 119;
constexpr std::size_t kTestResult = 119;
constexpr std::size_t kNotes = 149;
constexpr std::size_t kInstructions = 119;
}  // namespace ehc::limits
