#include "terminalwidget.h"
#include "mainwindow.h"
#include <QTextEdit>
#include <QLineEdit>
#include <QVBoxLayout>
#include <QScrollBar>
#include <QFont>
#include <QTextCursor>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QParallelAnimationGroup>
#include <QSequentialAnimationGroup>
#include <QVariantAnimation>
#include <QEasingCurve>
#include <QPainter>
#include <QPainterPath>
#include <QFontMetricsF>
#include <QTimer>
#include <QApplication>
#include <QRandomGenerator>

#ifdef Q_OS_WIN
#include <windows.h>
#include <string>
#endif

// ----------------- Вспомогательный оверлей (без Q_OBJECT и без Q_PROPERTY) -----------------
// Рисует:
//  - чёрный фон
//  - горизонтальную зелёную полосу из центра (высота = bandHeight, анимируемая)
//  - внутри полосы — зелёный моноширинный текст, который "собирается" из глитч-блоков
// Управление через сеттеры: setBandHeight(), setGlitchLevel(), setTextFlickerOpacity()
class ExitOverlay : public QWidget {
public:
    explicit ExitOverlay(QWidget* parent, const QString& text)
        : QWidget(parent), m_text(text) {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_NoSystemBackground);
        setAttribute(Qt::WA_TranslucentBackground);
        setAutoFillBackground(false);
        // таймер для смены глитч-маски
        m_timer = new QTimer(this);
        m_timer->setInterval(30); // ~33 FPS
        connect(m_timer, &QTimer::timeout, this, [this]{
            if (m_glitchLevel > 0.0) {
                regenGlitch();
                update();
            }
        });
        m_timer->start();
    }

    void setBandHeight(qreal h) {
        m_bandHeight = h;
        update();
    }
    void setGlitchLevel(qreal g) {  // 1.0 = максимум глитча (почти ничего не видно), 0.0 = чисто
        m_glitchLevel = qBound<qreal>(0.0, g, 1.0);
        update();
    }
    void setTextFlickerOpacity(qreal a) {
        m_textOpacity = qBound<qreal>(0.0, a, 1.0);
        update();
    }
    void setCaption(const QString& t) { m_text = t; update(); }

protected:
    void paintEvent(QPaintEvent* ev) override {
        Q_UNUSED(ev);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, false);

        // 1) ГЛУБОКО ЧЁРНЫЙ ФОН
        p.fillRect(rect(), QColor(0, 0, 0));

        // 2) "сканлайны" — лёгкая ретро-текстура
        const int step = 3;
        QColor lineColor(0, 0, 0, 60);
        for (int y = 0; y < height(); y += step) {
            p.fillRect(0, y, width(), 1, lineColor);
        }

        // 3) Зелёная полоса из центра
        const int H = height();
        qreal half = m_bandHeight * 0.5;
        QRectF bandRect(0, H*0.5 - half, width(), m_bandHeight);

        QColor bandColor(10, 50, 10, 255);
        p.fillRect(bandRect, bandColor);

        // Немного свечения по краям полосы
        QColor glow(40, 160, 60, 70);
        p.fillRect(bandRect.adjusted(0, -6, 0, 6), glow);

        // 4) Текст "Bye, USER" внутри полосы
        if (!m_text.isEmpty() && m_bandHeight > 2) {
            QColor green(120, 255, 130);

            QFont f("Consolas");
            f.setStyleHint(QFont::Monospace);
            // высота текста ≈ 55% от высоты полосы
            f.setPointSizeF(qMax<qreal>(1.0, (m_bandHeight * 0.55)));
            f.setBold(true);

            QFontMetricsF fm(f);
            QRectF textRect = bandRect;

            // Мигание/прозрачность текста
            p.setOpacity(m_textOpacity);

            // Глоу вокруг текста
            p.setPen(QColor(60, 220, 120, 80));
            for (int dx = -2; dx <= 2; ++dx) {
                for (int dy = -2; dy <= 2; ++dy) {
                    if (qAbs(dx) + qAbs(dy) < 3) {
                        p.setFont(f);
                        p.drawText(textRect.translated(dx, dy), Qt::AlignCenter, m_text);
                    }
                }
            }

            // Сам текст
            p.setPen(green);
            p.setFont(f);
            p.drawText(textRect, Qt::AlignCenter, m_text);

            // 5) Глитч-маска: на старте "закрывает" текст (глитчLevel≈1),
            // по мере уменьшения g — маска исчезает и текст проявляется.
            if (m_glitchLevel > 0.02 && !m_blocks.isEmpty()) {
                // чем больше глитч — тем выше непрозрачность маски
                int alpha = int(200 * m_glitchLevel);
                p.setOpacity(1.0); // поверх текста
                p.setBrush(QColor(0, 0, 0, alpha));
                p.setPen(Qt::NoPen);

                // Рисуем блоки только ВНУТРИ полосы
                for (const QRect& r : m_blocks) {
                    QRect rr = r.intersected(bandRect.toRect());
                    if (rr.isValid() && !rr.isEmpty()) {
                        p.drawRect(rr);
                    }
                }
            }

            // вернём непрозрачность кисти
            p.setOpacity(1.0);
        }
    }

private:
    void regenGlitch() {
        // генерим набор прямоугольных блоков разного размера
        m_blocks.clear();
        int W = width();
        int H = height();
        int n = 60; // базовое число блоков
        // при меньшем глитче — меньше блоков
        n = qMax(0, int(n * m_glitchLevel));

        for (int i = 0; i < n; ++i) {
            int bw = QRandomGenerator::global()->bounded(20, W / 3 + 20);
            int bh = QRandomGenerator::global()->bounded(6, 25);
            int bx = QRandomGenerator::global()->bounded(0, qMax(1, W - bw));
            // блоки вокруг центральной полосы, чтобы "перешумлять" текст
            int byCenter = height() / 2 + QRandomGenerator::global()->bounded(-120, 120);
            int by = qBound(0, byCenter, H - bh);
            m_blocks.append(QRect(bx, by, bw, bh));
        }
    }

    QString m_text;
    qreal   m_bandHeight = 0.0;     // px — анимируем из 0 до ~100
    qreal   m_glitchLevel = 1.0;    // 1.0 -> 0.0
    qreal   m_textOpacity = 0.0;    // мигание текста
    QVector<QRect> m_blocks;
    QTimer* m_timer = nullptr;
};

// ----------------- TerminalWidget -----------------

TerminalWidget::TerminalWidget(QWidget* parent)
    : QWidget(parent), m_proc(new QProcess(this))
{
    auto* lay = new QVBoxLayout(this);
    lay->setContentsMargins(0,0,0,0);
    lay->setSpacing(2);

    // Output
    m_output = new QTextEdit(this);
    m_output->setReadOnly(true);
    m_output->setFont(QFont("Consolas", 11));
    m_output->setStyleSheet("background:#0b0b0f; color:#d9ffd9; selection-background-color:#555555;");
    m_proc->setProcessChannelMode(QProcess::MergedChannels);
    lay->addWidget(m_output, 1);

    // Input
    m_input = new QLineEdit(this);
    m_input->setFont(QFont("Consolas", 11));
    m_input->setStyleSheet("background:#0b0b0f; color:#9ae3ff; selection-background-color:#555555;");
    lay->addWidget(m_input);

    // Signals
    connect(m_input, &QLineEdit::returnPressed, this, &TerminalWidget::onReturnPressed);
    connect(m_proc, &QProcess::readyReadStandardOutput, this, &TerminalWidget::onReadyRead);
    connect(m_proc, &QProcess::readyReadStandardError, this, &TerminalWidget::onReadyRead);
    connect(m_proc, &QProcess::errorOccurred, this, &TerminalWidget::onErrorOccurred);

    startShell();
}

TerminalWidget::~TerminalWidget()
{
    if (m_proc) {
        if (m_proc->state() != QProcess::NotRunning) {
            m_proc->kill();
            m_proc->waitForFinished(200);
        }
    }
}

void TerminalWidget::startShell()
{
#ifdef Q_OS_WIN
    m_shellPath = "cmd.exe";
#else
    m_shellPath = "/bin/bash";
#endif
    m_proc->start(m_shellPath);
}

void TerminalWidget::onReturnPressed()
{
    QString cmd = m_input->text().trimmed();
    if (cmd.isEmpty()) return;

    // команда "exit" — запускаем эффект и выходим из приложения
    if (cmd.compare("exit", Qt::CaseInsensitive) == 0) {
        // имя пользователя
        QString username = qEnvironmentVariable("USERNAME");
        if (username.isEmpty()) username = qEnvironmentVariable("USER");
        if (username.isEmpty()) username = "Operator";

        // отключаем ввод
        m_input->setDisabled(true);

        // мягко закрываем shell (не критично)
        if (m_proc && m_proc->state() == QProcess::Running) {
            m_proc->write("exit\n");
            m_proc->closeWriteChannel();
        }

        exitWithEffect(username);
        return;
    }

    // обычная команда
    m_proc->write((cmd + "\n").toUtf8());
    m_input->clear();
}

void TerminalWidget::onReadyRead()
{
    QByteArray out = m_proc->readAllStandardOutput() + m_proc->readAllStandardError();
    if (out.isEmpty()) return;

#ifdef Q_OS_WIN
    // Перекодируем из OEM (консоль Windows) в Unicode
    int inLen = static_cast<int>(out.size());
    if (inLen > 0) {
        int wlen = MultiByteToWideChar(CP_OEMCP, 0, out.constData(), inLen, nullptr, 0);
        if (wlen > 0) {
            std::wstring wstr;
            wstr.resize(wlen);
            MultiByteToWideChar(CP_OEMCP, 0, out.constData(), inLen, &wstr[0], wlen);
            QString text = QString::fromWCharArray(wstr.data(), wlen);
            m_output->moveCursor(QTextCursor::End);
            m_output->insertPlainText(text);
            m_output->verticalScrollBar()->setValue(m_output->verticalScrollBar()->maximum());
            return;
        }
    }
    QString fallback = QString::fromLocal8Bit(out);
    m_output->moveCursor(QTextCursor::End);
    m_output->insertPlainText(fallback);
#else
    QString text = QString::fromUtf8(out);
    m_output->moveCursor(QTextCursor::End);
    m_output->insertPlainText(text);
#endif

    m_output->verticalScrollBar()->setValue(m_output->verticalScrollBar()->maximum());
}

void TerminalWidget::onErrorOccurred(QProcess::ProcessError err)
{
    Q_UNUSED(err);
    m_output->append("[ERROR] Процесс завершился с ошибкой.");
}

void TerminalWidget::sendCommand(const QString& cmd)
{
    if (m_proc && m_proc->state() == QProcess::Running) {
        m_proc->write((cmd + "\n").toUtf8());
    }
}

// === Анимация выхода (инверсия твоего видео): появление через глитч + полоска из центра ===
void TerminalWidget::exitWithEffect(const QString& username)
{
    static bool s_running = false;
    if (s_running) return;
    s_running = true;

    QString caption = QString("Bye, %1").arg(username);

    QWidget* top = window();
    if (!top) top = this;

    // Оверлей на всё окно
    auto* overlay = new ExitOverlay(top, caption);
    overlay->setGeometry(top->rect());
    overlay->setBandHeight(0.0);
    overlay->setGlitchLevel(1.0);
    overlay->setTextFlickerOpacity(0.0);
    overlay->show();
    overlay->raise();

    // Общая прозрачность оверлея
    auto* eff = new QGraphicsOpacityEffect(overlay);
    overlay->setGraphicsEffect(eff);
    eff->setOpacity(0.0);

    // 1) Быстрый fade-in чёрного экрана
    auto* fadeIn = new QPropertyAnimation(eff, "opacity");
    fadeIn->setDuration(120);
    fadeIn->setStartValue(0.0);
    fadeIn->setEndValue(1.0);
    fadeIn->setEasingCurve(QEasingCurve::OutCubic);

    // 2) Рост полосы из центра: 0 -> 100 px
    auto* bandUp = new QVariantAnimation();
    bandUp->setDuration(380);
    bandUp->setStartValue(0.0);
    bandUp->setEndValue(100.0);
    bandUp->setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(bandUp, &QVariantAnimation::valueChanged, [overlay](const QVariant& v){
        overlay->setBandHeight(v.toReal());
    });

    // 3) Текст собирается глитчем: glitch 1.0 -> 0.0, параллельно лёгкое мигание 0.85..1.0
    auto* glitchDown = new QVariantAnimation();
    glitchDown->setDuration(650);
    glitchDown->setStartValue(1.0);
    glitchDown->setEndValue(0.0);
    glitchDown->setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(glitchDown, &QVariantAnimation::valueChanged, [overlay](const QVariant& v){
        overlay->setGlitchLevel(v.toReal());
    });

    auto* flickerIn = new QVariantAnimation();
    flickerIn->setDuration(650);
    flickerIn->setStartValue(0.85);
    flickerIn->setEndValue(1.0);
    flickerIn->setEasingCurve(QEasingCurve::Linear);
    QObject::connect(flickerIn, &QVariantAnimation::valueChanged, [overlay](const QVariant& v){
        overlay->setTextFlickerOpacity(v.toReal());
    });

    // 4) Короткое «рандомное» мигание текста перед уходом (2 цикла)
    auto* flickerPulse = new QVariantAnimation();
    flickerPulse->setDuration(220);
    flickerPulse->setLoopCount(2);
    flickerPulse->setStartValue(0.88);
    flickerPulse->setEndValue(1.0);
    QObject::connect(flickerPulse, &QVariantAnimation::valueChanged, [overlay](const QVariant& v){
        overlay->setTextFlickerOpacity(v.toReal());
    });

    // 5) Резкое исчезновение: сделаем быстрый fade-out окна + лёгкое сжатие полосы
    auto* winFade = new QPropertyAnimation(top, "windowOpacity");
    winFade->setDuration(160);
    winFade->setStartValue(1.0);
    winFade->setEndValue(0.0);
    winFade->setEasingCurve(QEasingCurve::InQuad);

    auto* bandDown = new QVariantAnimation();
    bandDown->setDuration(160);
    bandDown->setStartValue(100.0);
    bandDown->setEndValue(0.0);
    bandDown->setEasingCurve(QEasingCurve::InQuad);
    QObject::connect(bandDown, &QVariantAnimation::valueChanged, [overlay](const QVariant& v){
        overlay->setBandHeight(v.toReal());
    });

    // Группируем анимации
    auto* seq = new QSequentialAnimationGroup(overlay);
    seq->addAnimation(fadeIn);

    auto* step2 = new QParallelAnimationGroup(overlay);
    step2->addAnimation(bandUp);
    seq->addAnimation(step2);

    auto* step3 = new QParallelAnimationGroup(overlay);
    step3->addAnimation(glitchDown);
    step3->addAnimation(flickerIn);
    seq->addAnimation(step3);

    seq->addPause(180);
    seq->addAnimation(flickerPulse);

    auto* last = new QParallelAnimationGroup(overlay);
    last->addAnimation(winFade);
    last->addAnimation(bandDown);
    seq->addAnimation(last);

    QObject::connect(seq, &QAbstractAnimation::finished, [overlay, top](){
        if (top) top->setWindowOpacity(1.0);
        overlay->deleteLater();
        QTimer::singleShot(30, qApp, &QApplication::quit);
    });

    seq->start(QAbstractAnimation::DeleteWhenStopped);
}
