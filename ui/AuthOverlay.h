#pragma once
// Lop phu "Welcome!" phu len man hinh choi: Log in / Sign up (chon hat khoi dau luc dang ky).
// Chi lo giao dien + kiem tra o trong; viec xac thuc that do MainWindow / AuthManager lam.
#include <QMouseEvent>
#include <QWidget>

class QLabel;
class QLineEdit;
class QStackedWidget;
class QButtonGroup;

namespace ui {

class AuthOverlay : public QWidget {
    Q_OBJECT
public:
    explicit AuthOverlay(QWidget* parent = nullptr);

    void reset();                          // ve trang Welcome, xoa o nhap
    void showError(const QString& message); // hien loi o trang dang mo

signals:
    void loginSubmitted(const QString& username, const QString& password);
    void signupSubmitted(const QString& username, const QString& password,
                         const QString& starterSpeciesId);   // "radish" hoac "tomato"

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override { e->accept(); }   // chan click xuong man hinh duoi

private:
    QWidget* buildWelcomePage();
    QWidget* buildLoginPage();
    QWidget* buildSignupPage();
    void submitLogin();
    void submitSignup();

    QStackedWidget* m_pages = nullptr;
    QLineEdit *m_loginUser = nullptr, *m_loginPass = nullptr;
    QLineEdit *m_signUser = nullptr, *m_signPass = nullptr, *m_signPass2 = nullptr;
    QLabel *m_loginError = nullptr, *m_signError = nullptr;
    QButtonGroup* m_starterGroup = nullptr;
};

} // namespace ui
