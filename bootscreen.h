#ifndef BOOTSCREEN_H
#define BOOTSCREEN_H

#endif // BOOTSCREEN_H
#pragma once
#include <QDialog>

class QLabel;
class QLineEdit;
class QPushButton;
class QTimer;

class BootScreen : public QDialog {
    Q_OBJECT
public:
    explicit BootScreen(const QString& maybeUserName, QWidget* parent=nullptr);
    QString enteredName() const { return m_finalName; }
signals:
    void finishedWithName(const QString& name);
private slots:
    void tickAnimation();

private:
    QString m_finalName;
    QLabel* m_title;
    QLabel* m_subtitle;
    QWidget* m_inputRow;
    QLineEdit* m_nameEdit;
    QPushButton* m_okBtn;
    QTimer* m_timer;
    QString m_animText;
    int m_animIndex = 0;
    bool m_needAskName = false;
    void showNameInput();
};
