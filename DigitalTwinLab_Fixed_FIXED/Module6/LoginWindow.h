#ifndef LOGINWINDOW_H
#define LOGINWINDOW_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QPropertyAnimation>
#include <QTimer>

class LoginWindow : public QWidget {
    Q_OBJECT

public:
    explicit LoginWindow(QWidget* parent = nullptr);

signals:
    void loginSuccessful();

private slots:
    void handleLogin();

private:
    QLineEdit*   usernameField;
    QLineEdit*   passwordField;
    QPushButton* loginButton;
    QLabel*      statusLabel;
    QLabel*      titleLabel;
    QLabel*      subtitleLabel;

    void setupUi();
    void applyStyles();
    void shakeAnimation();
    bool validateCredentials(const QString& user, const QString& pass) const;
};

#endif // LOGINWINDOW_H
