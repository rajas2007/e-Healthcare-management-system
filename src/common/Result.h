#pragma once
// Small success/failure types used by every layer instead of silent failures.
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace ehc {

struct Status {
    bool ok = true;
    std::string message;

    static Status success() { return {}; }
    static Status failure(std::string msg) {
        Status s;
        s.ok = false;
        s.message = std::move(msg);
        return s;
    }
    explicit operator bool() const { return ok; }
};

template <class T>
class Result {
public:
    static Result success(T value, std::vector<std::string> warnings = {}) {
        Result r;
        r.value_ = std::move(value);
        r.warnings_ = std::move(warnings);
        return r;
    }
    static Result failure(std::string error) {
        Result r;
        r.error_ = std::move(error);
        return r;
    }

    bool ok() const { return value_.has_value(); }
    explicit operator bool() const { return ok(); }
    const T& value() const { return *value_; }
    T& value() { return *value_; }
    const std::string& error() const { return error_; }
    // Non-fatal problems (for example malformed rows that were skipped).
    const std::vector<std::string>& warnings() const { return warnings_; }
    Status status() const { return ok() ? Status::success() : Status::failure(error_); }

private:
    std::optional<T> value_;
    std::string error_;
    std::vector<std::string> warnings_;
};

}  // namespace ehc
