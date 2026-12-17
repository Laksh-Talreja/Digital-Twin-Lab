#include "LoginWindow.h"
#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGraphicsDropShadowEffect>
#include <QPropertyAnimation>
#include <QSequentialAnimationGroup>
#include <QPainter>
#include <QLinearGradient>

LoginWindow::LoginWindow(QWidget* parent) : QWidget(parent) {
    setupUi();
    applyStyles();
}

void LoginWindow::setupUi() {
    setFixedSize(420, 520);
    setWindowTitle("Digital Twin Laboratory");

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ── Card container ────────────────────────────────────────────────────
    QWidget* card = new QWidget(this);
    card->setObjectName("card");
    card->setFixedSize(380, 480);

    QVBoxLayout* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(44, 44, 44, 36);
    cardLayout->setSpacing(0);

    // Icon / badge
    QLabel* badge = new QLabel("DT", card);
    badge->setObjectName("badge");
    badge->setFixedSize(60, 60);
    badge->setAlignment(Qt::AlignCenter);

    // Title
    titleLabel = new QLabel("Digital Twin Lab", card);
    titleLabel->setObjectName("titleLabel");
    titleLabel->setAlignment(Qt::AlignCenter);

    subtitleLabel = new QLabel("Simulation Control System", card);
    subtitleLabel->setObjectName("subtitleLabel");
    subtitleLabel->setAlignment(Qt::AlignCenter);

    // Fields
    usernameField = new QLineEdit(card);
    usernameField->setObjectName("inputField");
    usernameField->setPlaceholderText("Username");
    usernameField->setFixedHeight(46);

    passwordField = new QLineEdit(card);
    passwordField->setObjectName("inputField");
    passwordField->setPlaceholderText("Password");
    passwordField->setFixedHeight(46);
    passwordField->setEchoMode(QLineEdit::Password);

    // Status label
    statusLabel = new QLabel("", card);
    statusLabel->setObjectName("statusLabel");
    statusLabel->setAlignment(Qt::AlignCenter);
    statusLabel->setFixedHeight(20);

    // Login button
    loginButton = new QPushButton("Sign In →", card);
    loginButton->setObjectName("loginButton");
    loginButton->setFixedHeight(50);
    loginButton->setCursor(Qt::PointingHandCursor);

    // Hint
    QLabel* hint = new QLabel("Use: admin / 1234", card);
    hint->setObjectName("hintLabel");
    hint->setAlignment(Qt::AlignCenter);

    // Assemble layout
    cardLayout->addWidget(badge, 0, Qt::AlignHCenter);
    cardLayout->addSpacing(18);
    cardLayout->addWidget(titleLabel);
    cardLayout->addSpacing(4);
    cardLayout->addWidget(subtitleLabel);
    cardLayout->addSpacing(32);
    cardLayout->addWidget(usernameField);
    cardLayout->addSpacing(12);
    cardLayout->addWidget(passwordField);
    cardLayout->addSpacing(10);
    cardLayout->addWidget(statusLabel);
    cardLayout->addSpacing(10);
    cardLayout->addWidget(loginButton);
    cardLayout->addSpacing(16);
    cardLayout->addWidget(hint);
    cardLayout->addStretch();

    // Centre the card on the window
    root->addWidget(card, 0, Qt::AlignCenter);

    // Drop shadow on card
    QGraphicsDropShadowEffect* shadow = new QGraphicsDropShadowEffect(card);
    shadow->setBlurRadius(40);
    shadow->setOffset(0, 6);
    shadow->setColor(QColor(0, 82, 204, 60));
    card->setGraphicsEffect(shadow);

    connect(loginButton, &QPushButton::clicked, this, &LoginWindow::handleLogin);
    connect(usernameField, &QLineEdit::returnPressed, this, &LoginWindow::handleLogin);
    connect(passwordField, &QLineEdit::returnPressed, this, &LoginWindow::handleLogin);
}

void LoginWindow::applyStyles() {
    setStyleSheet(R"(
        /* ── Window background ─────────────────────────────── */
        LoginWindow {
            background: qlineargradient(
                x1:0, y1:0, x2:1, y2:1,
                stop:0 #eef2ff,
                stop:0.5 #f0f9ff,
                stop:1 #faf5ff
            );
        }

        /* ── Card ───────────────────────────────────────────── */
        QWidget#card {
            background: #ffffff;
            border: 1px solid #e0e7ff;
            border-radius: 20px;
        }

        /* ── Badge ──────────────────────────────────────────── */
        QLabel#badge {
            background: qlineargradient(
                x1:0, y1:0, x2:1, y2:1,
                stop:0 #4f46e5, stop:1 #0ea5e9
            );
            color: #ffffff;
            font-size: 20px;
            font-weight: 700;
            border-radius: 16px;
        }

        /* ── Title / subtitle ───────────────────────────────── */
        QLabel#titleLabel {
            color: #1e1b4b;
            font-size: 22px;
            font-weight: 700;
        }
        QLabel#subtitleLabel {
            color: #6366f1;
            font-size: 12px;
            font-weight: 500;
        }

        /* ── Input fields ───────────────────────────────────── */
        QLineEdit#inputField {
            background: #f8fafc;
            border: 1.5px solid #e2e8f0;
            border-radius: 10px;
            color: #1e293b;
            font-size: 14px;
            padding-left: 14px;
            selection-background-color: #4f46e5;
        }
        QLineEdit#inputField:focus {
            border: 1.5px solid #4f46e5;
            background: #fafaff;
        }

        /* ── Status label ───────────────────────────────────── */
        QLabel#statusLabel {
            color: #ef4444;
            font-size: 12px;
        }

        /* ── Login button ───────────────────────────────────── */
        QPushButton#loginButton {
            background: qlineargradient(
                x1:0, y1:0, x2:1, y2:0,
                stop:0 #4f46e5, stop:1 #6366f1
            );
            color: #ffffff;
            border: none;
            border-radius: 10px;
            font-size: 15px;
            font-weight: 600;
        }
        QPushButton#loginButton:hover {
            background: qlineargradient(
                x1:0, y1:0, x2:1, y2:0,
                stop:0 #4338ca, stop:1 #4f46e5
            );
        }
        QPushButton#loginButton:pressed {
            background: #3730a3;
        }

        /* ── Hint label ─────────────────────────────────────── */
        QLabel#hintLabel {
            color: #94a3b8;
            font-size: 11px;
        }
    )");
}

void LoginWindow::shakeAnimation() {
    QPropertyAnimation* anim = new QPropertyAnimation(this, "pos");
    anim->setDuration(300);
    QPoint orig = pos();
    anim->setKeyValueAt(0.0,  orig);
    anim->setKeyValueAt(0.15, orig + QPoint(-10, 0));
    anim->setKeyValueAt(0.30, orig + QPoint(10, 0));
    anim->setKeyValueAt(0.45, orig + QPoint(-8, 0));
    anim->setKeyValueAt(0.60, orig + QPoint(8, 0));
    anim->setKeyValueAt(0.75, orig + QPoint(-4, 0));
    anim->setKeyValueAt(0.90, orig + QPoint(4, 0));
    anim->setKeyValueAt(1.0,  orig);
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

bool LoginWindow::validateCredentials(const QString& user, const QString& pass) const {
    return (user == "admin" && pass == "1234");
}

void LoginWindow::handleLogin() {
    QString user = usernameField->text().trimmed();
    QString pass = passwordField->text();

    if (user.isEmpty() || pass.isEmpty()) {
        statusLabel->setText("Please fill in all fields.");
        shakeAnimation();
        return;
    }

    if (validateCredentials(user, pass)) {
        statusLabel->setStyleSheet("color: #16a34a; font-size: 12px;");
        statusLabel->setText("Authenticated — launching dashboard...");
        loginButton->setEnabled(false);

        QTimer::singleShot(600, this, [this]() {
            emit loginSuccessful();
            MainWindow* dashboard = new MainWindow();
            dashboard->show();
            this->close();
        });
    } else {
        statusLabel->setStyleSheet("color: #ef4444; font-size: 12px;");
        statusLabel->setText("Invalid username or password.");
        passwordField->clear();
        shakeAnimation();
    }
}
