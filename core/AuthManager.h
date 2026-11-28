#pragma once
#include <string>
#include "PasswordHasher.h"

namespace pg {

enum class AuthResult { Ok, UsernameTaken, UserNotFound, WrongPassword, InvalidInput };

// Tai khoan luu local: accounts/<username>.json (salt + hash, KHONG luu mat khau goc)
class AuthManager {
public:
    AuthManager(const PasswordHasher& hasher, std::string accountsDir)
        : hasher_(hasher), dir_(std::move(accountsDir)) {}

    AuthResult registerUser(const std::string& username, const std::string& password);
    AuthResult login(const std::string& username, const std::string& password) const;
    AuthResult changePassword(const std::string& username,
                              const std::string& oldPassword,
                              const std::string& newPassword);
    bool userExists(const std::string& username) const;

private:
    const PasswordHasher& hasher_;
    std::string dir_;
};

} // namespace pg
