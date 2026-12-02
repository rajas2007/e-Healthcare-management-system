#ifndef EHC_SECURITY_CPP
#define EHC_SECURITY_CPP

#include <cctype>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>

#include "storage.cpp"
#include "validation.cpp"

using namespace std;

namespace ehc {

// ============================================================================
// 5. SECURITY (RBAC, PBKDF2-HMAC-SHA256, AUTHENTICATION)
// ============================================================================

enum Permission {
    PERM_VIEW_PATIENTS,
    PERM_SEARCH_PATIENTS,
    PERM_ADD_PATIENT,
    PERM_VIEW_DOCTORS,
    PERM_SEARCH_DOCTORS,
    PERM_ADD_DOCTOR,
    PERM_BOOK_APPOINTMENT,
    PERM_VIEW_APPOINTMENTS,
    PERM_CANCEL_APPOINTMENT,
    PERM_ADD_RECORD,
    PERM_VIEW_RECORDS,
    PERM_CREATE_PRESCRIPTION,
    PERM_VIEW_PRESCRIPTIONS,
    PERM_GENERATE_BILL,
    PERM_VIEW_BILLS,
    PERM_VIEW_REPORTS,
    PERM_MANAGE_USERS,
    PERM_MANAGE_DATA
};

struct Session {
    string username;
    Role role;
    int linkedPatientId;

    Session() : role(ROLE_PATIENT), linkedPatientId(0) {}
    bool isPatient() const { return role == ROLE_PATIENT; }
};

inline bool isAllowed(Role role, Permission p) {
    switch (role) {
        case ROLE_ADMIN:
            return true;
        case ROLE_DOCTOR:
            switch (p) {
                case PERM_VIEW_PATIENTS:
                case PERM_VIEW_APPOINTMENTS:
                case PERM_ADD_RECORD:
                case PERM_CREATE_PRESCRIPTION:
                case PERM_VIEW_RECORDS:
                case PERM_VIEW_PRESCRIPTIONS:
                    return true;
                default:
                    return false;
            }
        case ROLE_PATIENT:
            switch (p) {
                case PERM_BOOK_APPOINTMENT:
                case PERM_VIEW_APPOINTMENTS:
                case PERM_VIEW_RECORDS:
                case PERM_VIEW_PRESCRIPTIONS:
                case PERM_VIEW_BILLS:
                    return true;
                default:
                    return false;
            }
    }
    return false;
}

inline Status requirePermission(const Session& session, Permission p) {
    if (isAllowed(session.role, p)) return Status::success();
    return Status::failure("Access denied: your account is not allowed to do this.");
}

namespace crypto_detail {

const size_t kSaltBytes = 16;
const size_t kHashBytes = 32;
const int kMaxAcceptedIterations = 10000000;

inline unsigned int mask32(unsigned int x) { return x & 0xffffffffu; }

inline unsigned int rotr32(unsigned int x, unsigned int n) {
    x = mask32(x);
    return mask32((x >> n) | (x << (32 - n)));
}

inline vector<unsigned char> sha256(const unsigned char* data, size_t len) {
    static const unsigned int k[64] = {
        0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
        0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
        0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
        0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
        0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
        0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
        0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
        0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u};

    unsigned int h[8] = {0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
                         0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u};

    vector<unsigned char> msg(data, data + len);
    msg.push_back(0x80u);
    while (msg.size() % 64 != 56) msg.push_back(0x00u);

    unsigned int bitLenHi = static_cast<unsigned int>(len >> 29);
    unsigned int bitLenLo = mask32(static_cast<unsigned int>(len) << 3);
    for (int i = 3; i >= 0; --i)
        msg.push_back(static_cast<unsigned char>((bitLenHi >> (i * 8)) & 0xffu));
    for (int i = 3; i >= 0; --i)
        msg.push_back(static_cast<unsigned char>((bitLenLo >> (i * 8)) & 0xffu));

    unsigned int w[64];
    for (size_t off = 0; off < msg.size(); off += 64) {
        for (int i = 0; i < 16; ++i) {
            size_t j = off + static_cast<size_t>(i) * 4;
            w[i] = (static_cast<unsigned int>(msg[j]) << 24) |
                   (static_cast<unsigned int>(msg[j + 1]) << 16) |
                   (static_cast<unsigned int>(msg[j + 2]) << 8) |
                   static_cast<unsigned int>(msg[j + 3]);
        }
        for (int i = 16; i < 64; ++i) {
            unsigned int s0 = rotr32(w[i - 15], 7) ^ rotr32(w[i - 15], 18) ^ (w[i - 15] >> 3);
            unsigned int s1 = rotr32(w[i - 2], 17) ^ rotr32(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = mask32(w[i - 16] + s0 + w[i - 7] + s1);
        }
        unsigned int a = h[0], b = h[1], c = h[2], d = h[3];
        unsigned int e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; ++i) {
            unsigned int s1 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
            unsigned int ch = (e & f) ^ ((~e) & g);
            unsigned int t1 = mask32(hh + s1 + ch + k[i] + w[i]);
            unsigned int s0 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
            unsigned int maj = (a & b) ^ (a & c) ^ (b & c);
            unsigned int t2 = mask32(s0 + maj);
            hh = g; g = f; f = e; e = mask32(d + t1);
            d = c; c = b; b = a; a = mask32(t1 + t2);
        }
        h[0] = mask32(h[0] + a); h[1] = mask32(h[1] + b);
        h[2] = mask32(h[2] + c); h[3] = mask32(h[3] + d);
        h[4] = mask32(h[4] + e); h[5] = mask32(h[5] + f);
        h[6] = mask32(h[6] + g); h[7] = mask32(h[7] + hh);
    }

    vector<unsigned char> out(32);
    for (int i = 0; i < 8; ++i) {
        out[i * 4] = static_cast<unsigned char>((h[i] >> 24) & 0xffu);
        out[i * 4 + 1] = static_cast<unsigned char>((h[i] >> 16) & 0xffu);
        out[i * 4 + 2] = static_cast<unsigned char>((h[i] >> 8) & 0xffu);
        out[i * 4 + 3] = static_cast<unsigned char>(h[i] & 0xffu);
    }
    return out;
}

inline vector<unsigned char> hmacSha256(const vector<unsigned char>& key,
                                        const unsigned char* data, size_t len) {
    vector<unsigned char> k = key;
    if (k.size() > 64) k = sha256(&k[0], k.size());
    k.resize(64, 0x00u);

    vector<unsigned char> inner(64 + len);
    vector<unsigned char> outer(64 + 32);
    for (size_t i = 0; i < 64; ++i) {
        inner[i] = static_cast<unsigned char>(k[i] ^ 0x36u);
        outer[i] = static_cast<unsigned char>(k[i] ^ 0x5cu);
    }
    for (size_t i = 0; i < len; ++i) inner[64 + i] = data[i];

    vector<unsigned char> innerHash = sha256(&inner[0], inner.size());
    for (size_t i = 0; i < 32; ++i) outer[64 + i] = innerHash[i];
    return sha256(&outer[0], outer.size());
}

inline bool derivePbkdf2(const string& password, const vector<unsigned char>& salt,
                         int iterations, vector<unsigned char>& out) {
    if (iterations < 1 || out.empty()) return false;
    vector<unsigned char> key(password.begin(), password.end());
    vector<unsigned char> blockInput(salt.size() + 4);
    for (size_t i = 0; i < salt.size(); ++i) blockInput[i] = salt[i];

    size_t generated = 0;
    unsigned int blockIndex = 1;
    while (generated < out.size()) {
        blockInput[salt.size()] = static_cast<unsigned char>((blockIndex >> 24) & 0xffu);
        blockInput[salt.size() + 1] = static_cast<unsigned char>((blockIndex >> 16) & 0xffu);
        blockInput[salt.size() + 2] = static_cast<unsigned char>((blockIndex >> 8) & 0xffu);
        blockInput[salt.size() + 3] = static_cast<unsigned char>(blockIndex & 0xffu);

        vector<unsigned char> u = hmacSha256(key, &blockInput[0], blockInput.size());
        vector<unsigned char> t = u;
        for (int iter = 1; iter < iterations; ++iter) {
            u = hmacSha256(key, &u[0], u.size());
            for (size_t j = 0; j < t.size(); ++j) t[j] ^= u[j];
        }
        for (size_t j = 0; j < t.size() && generated < out.size(); ++j)
            out[generated++] = t[j];
        ++blockIndex;
    }
    return true;
}

inline string toHex(const vector<unsigned char>& bytes) {
    static const char* digits = "0123456789abcdef";
    string out;
    for (size_t i = 0; i < bytes.size(); ++i) {
        out += digits[bytes[i] >> 4];
        out += digits[bytes[i] & 15];
    }
    return out;
}

inline bool fromHex(const string& hex, vector<unsigned char>& out) {
    if (hex.empty() || hex.size() % 2 != 0) return false;
    out.clear();
    for (size_t i = 0; i < hex.size(); i += 2) {
        int vals[2] = {-1, -1};
        for (int k = 0; k < 2; ++k) {
            char c = hex[i + static_cast<size_t>(k)];
            if (c >= '0' && c <= '9') vals[k] = c - '0';
            else if (c >= 'a' && c <= 'f') vals[k] = c - 'a' + 10;
            else return false;
        }
        out.push_back(static_cast<unsigned char>(vals[0] * 16 + vals[1]));
    }
    return true;
}

inline vector<unsigned char> generateSalt() {
    static unsigned int callCounter = 0;
    ++callCounter;
    srand(static_cast<unsigned int>(time(NULL)) ^ (callCounter * 2654435761u));
    vector<unsigned char> salt(kSaltBytes);
    for (size_t i = 0; i < kSaltBytes; ++i)
        salt[i] = static_cast<unsigned char>(rand() % 256);
    return salt;
}

inline bool constantTimeEqual(const vector<unsigned char>& a,
                              const vector<unsigned char>& b) {
    if (a.size() != b.size()) return false;
    unsigned char diff = 0;
    for (size_t i = 0; i < a.size(); ++i)
        diff = static_cast<unsigned char>(diff | static_cast<unsigned char>(a[i] ^ b[i]));
    return diff == 0;
}

}  // namespace crypto_detail

class PasswordHasher {
public:
    static const int kDefaultIterations = 100000;

    explicit PasswordHasher(int iterations = kDefaultIterations) : iterations_(iterations) {}

    Result<PasswordHash> hash(const string& password) const {
        if (iterations_ < 1) return Result<PasswordHash>::failure("Invalid iteration count.");
        vector<unsigned char> salt = crypto_detail::generateSalt();
        vector<unsigned char> digest(crypto_detail::kHashBytes);
        if (!crypto_detail::derivePbkdf2(password, salt, iterations_, digest))
            return Result<PasswordHash>::failure("Password hashing failed.");
        PasswordHash h;
        h.iterations = iterations_;
        h.saltHex = crypto_detail::toHex(salt);
        h.hashHex = crypto_detail::toHex(digest);
        return Result<PasswordHash>::success(h);
    }

    bool verify(const string& password, const PasswordHash& stored) const {
        if (stored.iterations < 1 || stored.iterations > crypto_detail::kMaxAcceptedIterations)
            return false;
        vector<unsigned char> salt, expected;
        if (!crypto_detail::fromHex(stored.saltHex, salt) ||
            !crypto_detail::fromHex(stored.hashHex, expected))
            return false;
        if (salt.size() < 8 || expected.size() < 16 || expected.size() > 64) return false;
        vector<unsigned char> actual(expected.size());
        if (!crypto_detail::derivePbkdf2(password, salt, stored.iterations, actual)) return false;
        return crypto_detail::constantTimeEqual(actual, expected);
    }

private:
    int iterations_;
};

class AuthenticationService {
public:
    AuthenticationService(UserRepository& users, PatientRepository& patients, PasswordHasher hasher)
        : users_(users), patients_(patients), hasher_(hasher), hasDummyHash_(false) {
        Result<PasswordHash> h = hasher_.hash("not-a-real-password");
        if (h) {
            dummyHash_ = h.value();
            hasDummyHash_ = true;
        }
    }

    Result<bool> needsInitialSetup() const {
        Result<vector<UserAccount> > all = users_.getAll();
        if (!all) return Result<bool>::failure(all.error());
        return Result<bool>::success(all.value().empty());
    }

    Status createInitialAdmin(const string& username, const string& password) {
        Result<bool> needs = needsInitialSetup();
        if (!needs) return needs.status();
        if (!needs.value()) return Status::failure("An account already exists; setup is not allowed.");
        Status su = validateUsername(username);
        if (!su) return su;
        Status sp = validatePassword(password);
        if (!sp) return sp;
        Result<PasswordHash> h = hasher_.hash(password);
        if (!h) return h.status();

        UserAccount u;
        u.username = normalize(username);
        u.role = ROLE_ADMIN;
        u.password = h.value();
        return users_.add(u);
    }

    Result<Session> login(const string& username, const string& password) const {
        static const char* const kInvalid = "Invalid username or password.";
        Result<Found<UserAccount> > found = users_.findByUsername(normalize(username));
        if (!found) return Result<Session>::failure("Login is currently unavailable: " + found.error());

        if (!found.value()) {
            if (hasDummyHash_) hasher_.verify(password, dummyHash_);
            return Result<Session>::failure(kInvalid);
        }

        const UserAccount& u = found.value().item;
        if (!hasher_.verify(password, u.password)) return Result<Session>::failure(kInvalid);

        Session s;
        s.username = u.username;
        s.role = u.role;
        s.linkedPatientId = u.linkedPatientId;
        return Result<Session>::success(s);
    }

    Status addUser(const Session& actor, const string& username, const string& password,
                   Role role, int linkedPatientId) {
        Status sp0 = requirePermission(actor, PERM_MANAGE_USERS);
        if (!sp0) return sp0;
        Status su = validateUsername(username);
        if (!su) return su;
        Status sp = validatePassword(password);
        if (!sp) return sp;

        if (role == ROLE_PATIENT) {
            Status spe = requireExists(patients_, linkedPatientId, "Patient");
            if (!spe) return spe;
        } else {
            linkedPatientId = 0;
        }

        Result<Found<UserAccount> > existing = users_.findByUsername(normalize(username));
        if (!existing) return existing.status();
        if (existing.value()) return Status::failure("That username is already taken.");

        Result<PasswordHash> h = hasher_.hash(password);
        if (!h) return h.status();

        UserAccount u;
        u.username = normalize(username);
        u.role = role;
        u.linkedPatientId = linkedPatientId;
        u.password = h.value();
        return users_.add(u);
    }

    Status changeOwnPassword(const Session& session, const string& currentPassword,
                             const string& newPassword) {
        Result<Found<UserAccount> > found = users_.findByUsername(normalize(session.username));
        if (!found) return found.status();
        if (!found.value() || !hasher_.verify(currentPassword, found.value().item.password))
            return Status::failure("The current password is incorrect.");
        Status sp = validatePassword(newPassword);
        if (!sp) return sp;
        Result<PasswordHash> h = hasher_.hash(newPassword);
        if (!h) return h.status();

        UserAccount u = found.value().item;
        u.password = h.value();
        return users_.update(u);
    }

private:
    static string normalize(const string& username) {
        string u = username;
        for (size_t i = 0; i < u.size(); ++i)
            u[i] = static_cast<char>(tolower(static_cast<unsigned char>(u[i])));
        return u;
    }

    UserRepository& users_;
    PatientRepository& patients_;
    PasswordHasher hasher_;
    bool hasDummyHash_;
    PasswordHash dummyHash_;
};

}  // namespace ehc

#endif
