#ifndef TESTUTIL_H
#define TESTUTIL_H

#include <QDebug>
#include <QString>

// Общий счётчик проваленных проверок всех наборов (определён в test_main.cpp).
extern int g_testFailures;

// Простая проверка без Qt6::Test: печатает результат и копит счётчик провалов.
inline void check(bool condition, const QString &description)
{
    if (condition) {
        qDebug().noquote() << "  ок:" << description;
    } else {
        qWarning().noquote() << "  ПРОВАЛ:" << description;
        ++g_testFailures;
    }
}

#endif // TESTUTIL_H
