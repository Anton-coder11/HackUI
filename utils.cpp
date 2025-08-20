#include "utils.h"

QString humanBytes(qulonglong bytes) {
    static const char* units[] = {"B","KB","MB","GB","TB"};
    int i = 0;
    double sz = static_cast<double>(bytes);
    while (sz >= 1024.0 && i < 4) { sz /= 1024.0; ++i; }
    return QString::number(sz, 'f', (i==0?0:1)) + " " + units[i];
}
