#include "bootscreen.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTimer>
#include <QPalette>

BootScreen::BootScreen(const QString& maybeUserName, QWidget* parent)
    : QDialog(parent), m_finalName(maybeUserName)
{
    setWindowFlags(windowFlags() | Qt::FramelessWindowHint);
    setModal(true);
    resize(800, 480);
    QPalette pal; pal.setColor(QPalette::Window, QColor(10, 10, 14)); setAutoFillBackground(true); setPalette(pal);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(40,40,40,40);
    root->setSpacing(16);

    m_title = new QLabel(">> BOOTING CYBER INTERFACE...");
    m_title->setStyleSheet("color:#56f89a;font-size:28px;font-family:Consolas,monospace;");
    m_subtitle = new QLabel("");
    m_subtitle->setStyleSheet("color:#9ae3ff;font-size:16px;font-family:Consolas,monospace;");
    root->addWidget(m_title);
    root->addWidget(m_subtitle);
    root->addStretch();

    m_inputRow = new QWidget(this);
    auto* row = new QHBoxLayout(m_inputRow);
    row->setContentsMargins(0,0,0,0);
    row->setSpacing(8);
    auto* prompt = new QLabel("Введите имя оператора:");
    prompt->setStyleSheet("color:#fff;font-size:16px;font-family:Consolas,monospace;");
    m_nameEdit = new QLineEdit();
    m_nameEdit->setStyleSheet("color:#0f0;background:#111;border:1px solid #0f0;padding:6px;font-family:Consolas,monospace;");
    m_okBtn = new QPushButton("OK");
    m_okBtn->setStyleSheet("color:#000;background:#56f89a;border:0;padding:8px 16px;font-weight:bold;border-radius:6px;");
    row->addWidget(prompt);
    row->addWidget(m_nameEdit, 1);
    row->addWidget(m_okBtn);
    root->addWidget(m_inputRow);
    m_inputRow->hide();

    connect(m_okBtn, &QPushButton::clicked, this, [this]{
        auto name = m_nameEdit->text().trimmed();
        if (!name.isEmpty()) {
            m_finalName = name;
            accept();
            emit finishedWithName(m_finalName);
        }
    });

    m_needAskName = m_finalName.isEmpty();
    m_animText = m_needAskName
                     ? "\nИнициализация подсистем... ▓▓▓▓▓▓▓▓▓▓▓▓  OK\n\nПроверка модулей... ▓▓▓▓▓▓▓▓▓▓▓▓  OK\n\nЗагрузка интерфейса... ▓▓▓▓▓▓▓▓▓▓▓▓  OK\n\n ▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓\n\nДобро пожаловать, оператор.\n"
                     : QString("\nВосстановление сессии оператора %1 ... ▓▓▓▓▓▓▓▓▓▓▓▓ OK\n\nСинхронизация модулей ... ▓▓▓▓▓▓▓▓▓▓▓▓ OK\n\nПодготовка рабочего пространства ... ▓▓▓▓▓▓▓▓▓▓▓▓ OK\n").arg(m_finalName);

    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, &BootScreen::tickAnimation);
    m_timer->start(40);
}

void BootScreen::tickAnimation() {
    if (m_animIndex < m_animText.size()) {
        m_subtitle->setText(m_animText.left(++m_animIndex));
    } else {
        m_timer->stop();
        if (m_needAskName) {
            showNameInput();
        } else {
            // короткая пауза и закрываемся
            QTimer::singleShot(500, this, [this]{ accept(); });
        }
    }
}

void BootScreen::showNameInput() {
    m_inputRow->show();
    m_nameEdit->setFocus();
}
