#pragma once
#include <QWidget>
#include <QProcess>

class QTextEdit;
class QLineEdit;

/**
 * Простой терминал + кастомная анимация выхода (по команде "exit"):
 * 1) мгновенно чёрный экран
 * 2) из центра вырастает узкая зелёная полоса (до ~100px)
 * 3) внутри полосы текст "Bye, <username>" появляется глитч-миганием
 * 4) пара быстрых мерцаний и резкий уход, приложение завершается
 *
 * ВАЖНО: сигнал exitRequested оставлен для совместимости с MainWindow,
 * но при вводе "exit" мы не эмитим его, а завершаем всё приложение эффектом.
 */
class TerminalWidget : public QWidget {
    Q_OBJECT
public:
    explicit TerminalWidget(QWidget* parent=nullptr);
    ~TerminalWidget() override;

    void sendCommand(const QString& cmd);

signals:
    // оставляем для совместимости (если где-то подключено)
    void exitRequested();

private slots:
    void onReturnPressed();
    void onReadyRead();
    void onErrorOccurred(QProcess::ProcessError);

private:
    void startShell();
    void exitWithEffect(const QString& username);

    QProcess*  m_proc = nullptr;
    QTextEdit* m_output = nullptr;
    QLineEdit* m_input  = nullptr;
    QString    m_shellPath;
};
