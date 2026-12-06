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
    // Doi ten dang nhap: can mat khau de xac nhan; doi ten file tai khoan (<user>.acc)
    AuthResult changeUsername(const std::string& oldName,
                              const std::string& newName,
                              const std::string& password);
    bool userExists(const std::string& username) const;

private:
    const PasswordHasher& hasher_;
    std::string dir_;
};

} // namespace pg