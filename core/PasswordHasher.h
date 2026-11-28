#pragma once
#include <string>

namespace pg {

// Strategy: core khong phu thuoc thu vien bam cu the.
// Tang ui/ cai dat bang QCryptographicHash (SHA-256 + salt).
class PasswordHasher {
public:
    virtual ~PasswordHasher() = default;
    virtual std::string hash(const std::string& password, const std::string& salt) const = 0;
    virtual std::string makeSalt() const = 0;
};

} // namespace pg
