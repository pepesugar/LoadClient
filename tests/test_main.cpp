#include <QCoreApplication>
#include "testutil.h"

// Наборы тестов (реализованы в отдельных .cpp).
int runSchemaTests();
int runMigrationTests();
int runBundleTests();
int runLoadPartTests();
#include "test_load_rows_builder.h"

int g_testFailures = 0;

// Консольный прогон всех наборов тестов; nonzero return = есть провалы.
int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    runSchemaTests();
    runMigrationTests();
    runBundleTests();
    runLoadPartTests();
    runLoadRowsBuilderTests();

    if (g_testFailures > 0) {
        qWarning().noquote() << "Провалено проверок:" << g_testFailures;
        return 1;
    }

    qDebug().noquote() << "Все тесты пройдены.";
    return 0;
}
