#include "mainwindow.h"
#include "terminalwidget.h"
#include "systemmonitor.h"
#include "weatherprovider.h"
#include "utils.h"

#include <QTabWidget>
#include <QSplitter>
#include <QLabel>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <QDateTime>
#include <QTabBar>
#include <QFont>

MainWindow::MainWindow(const QString& userName, QWidget* parent)
    : QMainWindow(parent), m_userName(userName)
{
    setWindowFlags(Qt::FramelessWindowHint);
    showFullScreen();

    setupUi();

    m_mon = new SystemMonitor(this);
    connect(m_mon, &SystemMonitor::updated, this, [this](const SysStats&){ updateStats(); });

    m_weather = new WeatherProvider(this);
    connect(m_weather, &WeatherProvider::updated, this, [this](const WeatherInfo&){ updateWeather(); });

    m_uiTimer = new QTimer(this);
    m_uiTimer->setInterval(1000);
    connect(m_uiTimer, &QTimer::timeout, this, &MainWindow::updateStats);
    m_uiTimer->start();

    // Главная вкладка терминала (первой)
    m_mainTerminal = new TerminalWidget(this);
    int idx = m_tabs->addTab(m_mainTerminal, "MAIN");
    m_tabs->setCurrentIndex(idx);

    // убираем кнопочку справа у первой вкладки (чтобы юзер не мог закрыть её)
    m_tabs->tabBar()->setTabButton(0, QTabBar::RightSide, nullptr);

    // exitRequested от главного терминала закрывает приложение
    connect(m_mainTerminal, &TerminalWidget::exitRequested, this, [this]{
        close();
    });
}

void MainWindow::setupUi()
{
    auto* splitter = new QSplitter(this);
    setCentralWidget(splitter);

    auto* termArea = buildTerminalArea();
    auto* side = buildSidePanel();

    splitter->addWidget(termArea);
    splitter->addWidget(side);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 1);

    auto* tb = addToolBar("Main");
    tb->setMovable(false);

    // Кнопка новой вкладки — большая и заметная
    QToolButton* btnNewTab = new QToolButton();
    btnNewTab->setText("+");
    btnNewTab->setFixedSize(50, 50);
    btnNewTab->setStyleSheet("color:#00ff00; background:#0d0f16; font-weight:bold; font-size:18px;");
    connect(btnNewTab, &QToolButton::clicked, this, &MainWindow::addTerminalTab);
    tb->addWidget(btnNewTab);

    tb->addSeparator();
    tb->addWidget(new QLabel("  "));
    auto* greet = new QLabel(QString("Оператор: %1").arg(m_userName));
    greet->setStyleSheet("color:#9ae3ff;font-family:Consolas,monospace;");
    tb->addWidget(greet);

    setStyleSheet(R"CSS(
        QMainWindow { background:#07070a; }
        QTabBar::tab { background:#0d0f16; color:#d9ffd9; padding:6px 10px; border:1px solid #133; }
        QTabBar::tab:selected { background:#122; }
        QSplitter::handle { background:#123; }
    )CSS");
}

QWidget* MainWindow::buildTerminalArea()
{
    auto* w = new QWidget(this);
    auto* lay = new QVBoxLayout(w);
    lay->setContentsMargins(8,8,8,8);
    lay->setSpacing(8);

    m_tabs = new QTabWidget(w);
    // отключаем встроенные крестики — будем использовать свои кнопки
    m_tabs->setTabsClosable(false);

    lay->addWidget(m_tabs, 1);
    return w;
}

QWidget* MainWindow::buildSidePanel()
{
    auto* side = new QWidget(this);
    auto* lay = new QVBoxLayout(side);
    lay->setContentsMargins(8,8,8,8);
    lay->setSpacing(12);

    auto mkLabel = [](const QString& title){
        auto* l = new QLabel(title);
        l->setStyleSheet("color:#56f89a;font-family:Consolas,monospace;font-size:14px;");
        return l;
    };

    lay->addWidget(mkLabel("== СИСТЕМА =="));

    m_cpuLabel = new QLabel("CPU: -- %");
    m_cpuLabel->setStyleSheet("color:#d9ffd9;font-family:Consolas,monospace;");
    lay->addWidget(m_cpuLabel);
    m_gpuLabel = new QLabel("GPU: -- %");
    m_gpuLabel->setStyleSheet("color:#d9ffd9;font-family:Consolas,monospace;");
    lay->addWidget(m_gpuLabel);
    m_memLabel = new QLabel("RAM: -- / --");
    m_memLabel->setStyleSheet("color:#d9ffd9;font-family:Consolas,monospace;");
    lay->addWidget(m_memLabel);

    m_tempLabel = new QLabel("CPU Temp: N/A");
    m_tempLabel->setStyleSheet("color:#d9ffd9;font-family:Consolas,monospace;");
    lay->addWidget(m_tempLabel);
    m_gpuTempLabel = new QLabel("GPU Temp: N/A");
    m_gpuTempLabel->setStyleSheet("color:#d9ffd9;font-family:Consolas,monospace;");
    lay->addWidget(m_gpuTempLabel);
    lay->addSpacing(16);
    lay->addWidget(mkLabel("== ПОГОДА =="));
    m_weatherLabel = new QLabel("Загрузка погоды...");
    m_weatherLabel->setWordWrap(true);
    m_weatherLabel->setStyleSheet("color:#d9ffd9;font-family:Consolas,monospace;");
    lay->addWidget(m_weatherLabel);

    lay->addStretch();

    auto* clock = new QLabel();
    clock->setStyleSheet("color:#9ae3ff;font-family:Consolas,monospace;");
    lay->addWidget(clock);

    auto* t = new QTimer(side);
    t->setInterval(1000);
    connect(t, &QTimer::timeout, side, [clock]{
        clock->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    });
    t->start();

    side->setStyleSheet("background:#0b0b0f;border-left:1px solid #133;");
    return side;
}

void MainWindow::addTerminalTab()
{
    auto* term = new TerminalWidget(this);
    int idx = m_tabs->addTab(term, "Терминал");
    m_tabs->setCurrentIndex(idx);

    // Для новой вкладки создаём собственную кнопку закрытия (не влияет на MAIN)
    QToolButton* closeBtn = new QToolButton();
    closeBtn->setText("×");
    closeBtn->setFixedSize(20, 20);
    closeBtn->setStyleSheet(
        "color:#ff6666; background:transparent; font-weight:bold; font-size:14px;"
        "margin-top:0px; margin-bottom:0px;"
        );
    m_tabs->tabBar()->setTabButton(idx, QTabBar::RightSide, closeBtn);


    // Закрытие по своей кнопке — только удаляем вкладку (и widget)
    connect(closeBtn, &QToolButton::clicked, this, [this, term]{
        if (term == m_mainTerminal) return; // на всякий случай: не закрываем главный
        int i = m_tabs->indexOf(term);
        if (i != -1) {
            m_tabs->removeTab(i);
        }
        term->deleteLater();
    });

    // exitRequested: если придёт из главного терминала — закрываем приложение;
    // если из дополнительной — удаляем только вкладку.
    connect(term, &TerminalWidget::exitRequested, this, [this, term]{
        if (term == m_mainTerminal) {
            close();
            return;
        }
        int i = m_tabs->indexOf(term);
        if (i != -1) m_tabs->removeTab(i);
        term->deleteLater();
    });
}

void MainWindow::updateStats()
{
    if (!m_mon) return;
    auto s = m_mon->stats();
    m_cpuLabel->setText(QString("CPU: %1 %").arg(QString::number(s.cpuUsagePercent, 'f', 1)));
    if (s.totalMem) {
        m_memLabel->setText(QString("RAM: %1 / %2")
                                .arg(humanBytes(s.totalMem - s.freeMem),
                                     humanBytes(s.totalMem)));
    }
    if (std::isnan(s.temperatureC)) {
        m_tempLabel->setText("CPU Temp: N/A");
    } else {
        m_tempLabel->setText(QString("Температура: %1 °C").arg(QString::number(s.temperatureC, 'f', 1)));
    }
    if (s.gpuUsagePercent >= 0) {
        m_gpuLabel->setText(QString("GPU: %1 %").arg(QString::number(s.gpuUsagePercent, 'f', 1)));
    } else {
        m_gpuLabel->setText("GPU: N/A");
    }

    if (!std::isnan(s.gpuTemperatureC)) {
        m_gpuTempLabel->setText(QString("GPU Temp: %1 °C").arg(QString::number(s.gpuTemperatureC, 'f', 1)));
    } else {
        m_gpuTempLabel->setText("GPU Temp: N/A");
    }

}

void MainWindow::updateWeather()
{
    if (!m_weather) return;
    auto w = m_weather->last();
    if (!w.ok) {
        m_weatherLabel->setText("Не удалось получить погоду.");
        return;
    }
    m_weatherLabel->setText(QString("%1\n%2, %3°C")
                                .arg(w.location.isEmpty() ? "" : w.location, w.desc,
                                     QString::number(w.tempC, 'f', 0)));
}
