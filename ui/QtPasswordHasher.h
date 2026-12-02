#pragma once
// Cai dat PasswordHasher cua core/ bang QCryptographicHash (SHA-256 + salt).
// core/ khong phu thuoc Qt: AuthManager chi biet interface pg::PasswordHasher.
#include <QByteArray>
#include <QCryptographicHash>
#include <QString>
#include <QUuid>
#include "core/PasswordHasher.h"

class QtPasswordHasher : public pg::PasswordHasher {
public:
    std::string hash(const std::string& password, const std::string& salt) const override {
        const QByteArray data = QByteArray::fromStdString(salt + password);
        return QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex().toStdString();
    }
    std::string makeSalt() const override {   // 32 ky tu hex, khong co khoang trang
        return QUuid::createUuid().toString(QUuid::WithoutBraces).remove('-').toStdString();
    }
};
