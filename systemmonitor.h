#pragma once
#include <QObject>
#include <QTimer>
#include <limits>

struct SysStats {
    double cpuUsagePercent = 0.0;
    double totalMem = 0.0;
    double freeMem = 0.0;
    double temperatureC = std::numeric_limits<double>::quiet_NaN();

    double gpuUsagePercent = 0.0;
    double gpuTemperatureC = std::numeric_limits<double>::quiet_NaN();
};

class SystemMonitor : public QObject {
    Q_OBJECT
public:
    explicit SystemMonitor(QObject* parent=nullptr);
    SysStats stats() const { return m_stats; }

signals:
    void updated(const SysStats& stats);

private slots:
    void poll();

private:
    void readMemory();
    void readTemperature();
    void readGpu();

    QTimer m_timer;
    SysStats m_stats;

#ifdef Q_OS_WIN
    quint64 m_prevIdle=0, m_prevKernel=0, m_prevUser=0;
    bool readWinCpuTimes(quint64& idle, quint64& kernel, quint64& user);
#elif defined(Q_OS_LINUX)
    quint64 m_prevTotal=0, m_prevIdleLinux=0;
    bool readLinuxCpu(quint64& idle, quint64& total);
#elif defined(Q_OS_MACOS)
    quint64 m_prevTotalMac=0, m_prevIdleMac=0;
    bool readMacCpu(quint64& idle, quint64& total);
#endif
};
