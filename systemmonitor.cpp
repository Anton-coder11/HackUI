#include "systemmonitor.h"
#include <QtGlobal>
#include <QFile>
#include <QTextStream>
#include <QProcess>
#include <QDir>

#ifdef Q_OS_WIN
#define NOMINMAX
#include <windows.h>
#elif defined(Q_OS_LINUX)
#include <unistd.h>
#include <sys/types.h>
#include <sys/sysinfo.h>
#elif defined(Q_OS_MACOS)
#include <mach/mach.h>
#include <sys/sysctl.h>
#endif

SystemMonitor::SystemMonitor(QObject* parent) : QObject(parent) {
    m_timer.setInterval(1000);
    connect(&m_timer, &QTimer::timeout, this, &SystemMonitor::poll);
    m_timer.start();
}

void SystemMonitor::poll() {
    // CPU
#ifdef Q_OS_WIN
    quint64 idle, kernel, user;
    if (readWinCpuTimes(idle, kernel, user)) {
        quint64 idleDiff = idle - m_prevIdle;
        quint64 kernelDiff = kernel - m_prevKernel;
        quint64 userDiff = user - m_prevUser;
        quint64 total = kernelDiff + userDiff;
        double usage = total ? (100.0 * (total - idleDiff) / total) : 0.0;
        m_stats.cpuUsagePercent = qBound(0.0, usage, 100.0);
        m_prevIdle = idle; m_prevKernel = kernel; m_prevUser = user;
    }
#elif defined(Q_OS_LINUX)
    quint64 idle, total;
    if (readLinuxCpu(idle, total)) {
        quint64 idleDiff  = idle  - m_prevIdleLinux;
        quint64 totalDiff = total - m_prevTotal;
        double usage = totalDiff ? (100.0 * (totalDiff - idleDiff) / totalDiff) : 0.0;
        m_stats.cpuUsagePercent = qBound(0.0, usage, 100.0);
        m_prevIdleLinux = idle; m_prevTotal = total;
    }
#elif defined(Q_OS_MACOS)
    quint64 idle, total;
    if (readMacCpu(idle, total)) {
        quint64 idleDiff  = idle  - m_prevIdleMac;
        quint64 totalDiff = total - m_prevTotalMac;
        double usage = totalDiff ? (100.0 * (totalDiff - idleDiff) / totalDiff) : 0.0;
        m_stats.cpuUsagePercent = qBound(0.0, usage, 100.0);
        m_prevIdleMac = idle; m_prevTotalMac = total;
    }
#endif

    readMemory();
    readTemperature();
    readGpu();

    emit updated(m_stats);
}

// -------------------- CPU helpers --------------------

#ifdef Q_OS_WIN
bool SystemMonitor::readWinCpuTimes(quint64& idle, quint64& kernel, quint64& user) {
    FILETIME idleTime, kernelTime, userTime;
    if (!GetSystemTimes(&idleTime, &kernelTime, &userTime)) return false;
    auto to64 = [](const FILETIME& ft)->quint64 {
        ULARGE_INTEGER li; li.LowPart = ft.dwLowDateTime; li.HighPart = ft.dwHighDateTime; return li.QuadPart;
    };
    idle = to64(idleTime); kernel = to64(kernelTime); user = to64(userTime);
    return true;
}
#elif defined(Q_OS_LINUX)
bool SystemMonitor::readLinuxCpu(quint64& idle, quint64& total) {
    QFile f("/proc/stat");
    if (!f.open(QIODevice::ReadOnly)) return false;
    QByteArray line = f.readLine();
    QList<QByteArray> parts = line.split(' ');
    QList<quint64> nums;
    for (auto& p : parts) { bool ok=false; quint64 v = p.trimmed().toULongLong(&ok); if (ok) nums << v; }
    if (nums.size() < 4) return false;
    quint64 user = nums.value(0), nice = nums.value(1), system = nums.value(2);
    idle = nums.value(3);
    total = 0;
    for (auto n : nums) total += n;
    return true;
}
#elif defined(Q_OS_MACOS)
bool SystemMonitor::readMacCpu(quint64& idle, quint64& total) {
    host_cpu_load_info_data_t cpuinfo;
    mach_msg_type_number_t count = HOST_CPU_LOAD_INFO_COUNT;
    if (host_statistics(mach_host_self(), HOST_CPU_LOAD_INFO, (host_info_t)&cpuinfo, &count) != KERN_SUCCESS) return false;
    idle = cpuinfo.cpu_ticks[CPU_STATE_IDLE];
    total = cpuinfo.cpu_ticks[CPU_STATE_USER] + cpuinfo.cpu_ticks[CPU_STATE_SYSTEM] + cpuinfo.cpu_ticks[CPU_STATE_NICE] + cpuinfo.cpu_ticks[CPU_STATE_IDLE];
    return true;
}
#endif

// -------------------- Memory --------------------
void SystemMonitor::readMemory() {
#ifdef Q_OS_WIN
    MEMORYSTATUSEX st; st.dwLength = sizeof(st);
    if (GlobalMemoryStatusEx(&st)) {
        m_stats.totalMem = st.ullTotalPhys;
        m_stats.freeMem = st.ullAvailPhys;
    }
#elif defined(Q_OS_LINUX)
    struct sysinfo info;
    if (sysinfo(&info) == 0) {
        m_stats.totalMem = info.totalram * info.mem_unit;
        m_stats.freeMem  = info.freeram  * info.mem_unit;
    }
#elif defined(Q_OS_MACOS)
    int mib[2] = {CTL_HW, HW_MEMSIZE};
    uint64_t memsize=0; size_t len=sizeof(memsize);
    if (sysctl(mib, 2, &memsize, &len, NULL, 0)==0) m_stats.totalMem = memsize;
    mach_msg_type_number_t count = HOST_VM_INFO_COUNT;
    vm_statistics_data_t vmstat;
    if (host_statistics(mach_host_self(), HOST_VM_INFO, (host_info_t)&vmstat, &count) == KERN_SUCCESS) {
        uint64_t freep = (uint64_t)vmstat.free_count * sysconf(_SC_PAGESIZE);
        m_stats.freeMem = freep;
    }
#endif
}

// -------------------- Temperature --------------------
void SystemMonitor::readTemperature() {
    m_stats.temperatureC = std::numeric_limits<double>::quiet_NaN();

#ifdef Q_OS_LINUX
    QDir tdir("/sys/class/thermal");
    if (tdir.exists()) {
        auto entries = tdir.entryList(QStringList() << "thermal_zone*", QDir::Dirs | QDir::NoDotAndDotDot);
        for (const auto& e : entries) {
            QFile tf("/sys/class/thermal/" + e + "/temp");
            if (tf.open(QIODevice::ReadOnly)) {
                QByteArray val = tf.readAll().trimmed();
                bool ok=false; double milli = val.toDouble(&ok);
                if (ok) { m_stats.temperatureC = milli / 1000.0; break; }
            }
        }
    }
#endif
}

// -------------------- GPU --------------------
void SystemMonitor::readGpu() {
#ifdef Q_OS_WIN
    QProcess proc;
    proc.start("nvidia-smi", QStringList() << "--query-gpu=temperature.gpu,utilization.gpu" << "--format=csv,noheader,nounits");
    if(proc.waitForFinished(500)) {
        QString output = proc.readAllStandardOutput().trimmed();
        if(!output.isEmpty()) {
            QStringList parts = output.split(",");
            if(parts.size() >= 2) {
                m_stats.gpuTemperatureC = parts[0].toDouble();
                m_stats.gpuUsagePercent = parts[1].toDouble();
            }
        }
    }
#else
    m_stats.gpuTemperatureC = std::numeric_limits<double>::quiet_NaN();
    m_stats.gpuUsagePercent = 0.0;
#endif
}
