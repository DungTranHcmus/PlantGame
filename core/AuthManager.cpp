#include "AuthManager.h"
#include <cctype>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

namespace pg {
namespace {

bool validUsername(const std::string& u) {
    if (u.size() < 3 || u.size() > 20) return false;
    for (unsigned char c : u)
        if (!std::isalnum(c) && c != '_') return false;
    return true;
}

bool validPassword(const std::string& p) { return p.size() >= 6 && p.size() <= 64; }

} // namespace

static std::string accountPath(const std::string& dir, const std::string& user) {
    return (fs::path(dir) / (user + ".acc")).string();
}

bool AuthManager::userExists(const std::string& username) const {
    return validUsername(username) && fs::exists(accountPath(dir_, username));
}

AuthResult AuthManager::registerUser(const std::string& username, const std::string& password) {
    if (!validUsername(username) || !validPassword(password)) return AuthResult::InvalidInput;
    if (userExists(username)) return AuthResult::UsernameTaken;
    std::error_code ec;
    fs::create_directories(dir_, ec);
    const std::string salt = hasher_.makeSalt();
    std::ofstream f(accountPath(dir_, username), std::ios::trunc);
    if (!f) return AuthResult::InvalidInput;
    f << salt << ' ' << hasher_.hash(password, salt) << "\n";
    return AuthResult::Ok;
}

AuthResult AuthManager::login(const std::string& username, const std::string& password) const {
    if (!validUsername(username)) return AuthResult::InvalidInput;
    std::ifstream f(accountPath(dir_, username));
    if (!f) return AuthResult::UserNotFound;
    std::string salt, stored;
    if (!(f >> salt >> stored)) return AuthResult::UserNotFound;
    return hasher_.hash(password, salt) == stored ? AuthResult::Ok : AuthResult::WrongPassword;
}

AuthResult AuthManager::changePassword(const std::string& username,
                                       const std::string& oldPassword,
                                       const std::string& newPassword) {
    if (!validPassword(newPassword)) return AuthResult::InvalidInput;
    const AuthResult r = login(username, oldPassword);
    if (r != AuthResult::Ok) return r;
    const std::string salt = hasher_.makeSalt();
    std::ofstream f(accountPath(dir_, username), std::ios::trunc);
    if (!f) return AuthResult::InvalidInput;
    f << salt << ' ' << hasher_.hash(newPassword, salt) << "\n";
    return AuthResult::Ok;
}

AuthResult AuthManager::changeUsername(const std::string& oldName,
                                       const std::string& newName,
                                       const std::string& password) {
    if (!validUsername(newName)) return AuthResult::InvalidInput;
    const AuthResult r = login(oldName, password);
    if (r != AuthResult::Ok) return r;
    if (newName == oldName) return AuthResult::Ok;           // khong co gi de doi
    if (userExists(newName)) return AuthResult::UsernameTaken;
    std::error_code ec;
    fs::rename(accountPath(dir_, oldName), accountPath(dir_, newName), ec);
    return ec ? AuthResult::InvalidInput : AuthResult::Ok;
}

} // namespace pg