#pragma once
#include <QMainWindow>

class QTabWidget;
class QLabel;
class QTimer;
class SystemMonitor;
class WeatherProvider;
class TerminalWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(const QString& userName, QWidget* parent=nullptr);

private slots:
    void updateStats();
    void updateWeather();
    void addTerminalTab();

private:
    QString m_userName;
    QTabWidget* m_tabs = nullptr;
    QLabel* m_cpuLabel = nullptr;
    QLabel* m_memLabel = nullptr;
    QLabel* m_tempLabel = nullptr;
    QLabel* m_weatherLabel = nullptr;
    SystemMonitor* m_mon = nullptr;
    WeatherProvider* m_weather = nullptr;
    QTimer* m_uiTimer = nullptr;
    TerminalWidget* m_mainTerminal = nullptr;
    QLabel* m_gpuLabel = nullptr;
    QLabel* m_gpuTempLabel = nullptr;


    void setupUi();
    QWidget* buildSidePanel();
    QWidget* buildTerminalArea();
};
