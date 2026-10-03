#include <QCoreApplication>
#include "plxparser.h"
#include <iostream>

// Консольная точка входа: принимает путь к PLX, запускает импорт и сообщает результат.
int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    if (argc < 2) {
        std::cout << "Usage: plx-parser <path_to_plx_file>" << std::endl;
        return 1;
    }

    QString filePath = argv[1];
    PlxParser parser;

    std::cout << "Parsing file: " << filePath.toStdString() << std::endl;
    if (parser.parse(filePath)) {
        std::cout << "Parsing successful." << std::endl;
        if (parser.saveToDatabase()) {
            std::cout << "Data saved successfully to database." << std::endl;
        } else {
            std::cerr << "Failed to save data to database." << std::endl;
        }
    } else {
        std::cerr << "Failed to parse XML." << std::endl;
        return 1;
    }

    return 0;
}
