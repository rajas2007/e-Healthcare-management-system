#ifndef EHC_RESULT_CPP
#define EHC_RESULT_CPP

#include <sstream>
#include <string>
#include <vector>

using namespace std;

namespace ehc {

// ============================================================================
// 1. STATUS & RESULT TYPES
// ============================================================================

inline string toStr(int v) {
    ostringstream out;
    out << v;
    return out.str();
}

inline string toStr(size_t v) {
    ostringstream out;
    out << v;
    return out.str();
}

struct Status {
    bool ok;
    string message;

    Status() : ok(true) {}

    static Status success() { return Status(); }
    static Status failure(const string& msg) {
        Status s;
        s.ok = false;
        s.message = msg;
        return s;
    }
    operator bool() const { return ok; }
};

template <class T>
struct Found {
    bool exists;
    T item;

    Found() : exists(false), item() {}
    operator bool() const { return exists; }
};

template <class T>
class Result {
public:
    Result() : ok_(false), value_() {}

    static Result success(const T& value, const vector<string>& warnings = vector<string>()) {
        Result r;
        r.ok_ = true;
        r.value_ = value;
        r.warnings_ = warnings;
        return r;
    }

    static Result failure(const string& error) {
        Result r;
        r.ok_ = false;
        r.error_ = error;
        return r;
    }

    bool ok() const { return ok_; }
    operator bool() const { return ok_; }
    const T& value() const { return value_; }
    T& value() { return value_; }
    const string& error() const { return error_; }
    const vector<string>& warnings() const { return warnings_; }
    Status status() const { return ok_ ? Status::success() : Status::failure(error_); }

private:
    bool ok_;
    T value_;
    string error_;
    vector<string> warnings_;
};

}  // namespace ehc

#endif
