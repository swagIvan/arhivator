/*
 * ПРАКТИЧЕСКАЯ РАБОТА №2
 * Тема: «Использование библиотек в программе»
 * Задание: Простой архиватор (RLE-сжатие) на C++
 * Студент: ________________________
 * Группа: ЛПМО-1
 */

#include <iostream>      // ввод-вывод в консоль
#include <fstream>       // работа с файлами
#include <vector>        // динамический массив
#include <string>        // работа со строками
#include <cstdint>       // uint8_t, uint32_t
#include <sys/stat.h>    // для stat() — определение размера файла

using namespace std;

// ============================================================
//  ФУНКЦИЯ ПОЛУЧЕНИЯ РАЗМЕРА ФАЙЛА (без std::filesystem)
// ============================================================
uintmax_t getFileSize(const string& path) {
    struct stat fileStat;
    if (stat(path.c_str(), &fileStat) == 0) {
        return fileStat.st_size;
    }
    return 0;
}

// ============================================================
//  ФУНКЦИЯ СЖАТИЯ (RLE)
// ============================================================
bool compressFile(const string& inputPath, const string& outputPath) {
    // Открываем входной файл как бинарный
    ifstream inFile(inputPath, ios::binary);
    if (!inFile) {
        cerr << "[ОШИБКА] Не удалось открыть файл: " << inputPath << endl;
        return false;
    }

    // Читаем всё содержимое в вектор байтов
    vector<uint8_t> buffer((istreambuf_iterator<char>(inFile)),
        istreambuf_iterator<char>());
    inFile.close();

    if (buffer.empty()) {
        cerr << "[ОШИБКА] Файл пуст." << endl;
        return false;
    }

    // Сжатие методом RLE
    vector<uint8_t> compressed;
    size_t i = 0;
    while (i < buffer.size()) {
        uint8_t byte = buffer[i];
        size_t count = 1;
        // Считаем, сколько раз подряд встретился байт
        while (i + count < buffer.size() && buffer[i + count] == byte && count < 255) {
            ++count;
        }
        compressed.push_back(static_cast<uint8_t>(count)); // счётчик
        compressed.push_back(byte);                         // сам байт
        i += count;
    }

    // Записываем сжатые данные в выходной файл
    ofstream outFile(outputPath, ios::binary);
    if (!outFile) {
        cerr << "[ОШИБКА] Не удалось создать архив: " << outputPath << endl;
        return false;
    }

    // Заголовок: сигнатура "RLE" + исходный размер (4 байта)
    const char signature[] = { 'R', 'L', 'E', 0x01 };
    outFile.write(signature, 4);
    uint32_t originalSize = static_cast<uint32_t>(buffer.size());
    outFile.write(reinterpret_cast<const char*>(&originalSize), sizeof(originalSize));
    // Сжатые данные
    outFile.write(reinterpret_cast<const char*>(compressed.data()), compressed.size());
    outFile.close();

    return true;
}

// ============================================================
//  ФУНКЦИЯ РАСПАКОВКИ (RLE)
// ============================================================
bool decompressFile(const string& inputPath, const string& outputPath) {
    ifstream inFile(inputPath, ios::binary);
    if (!inFile) {
        cerr << "[ОШИБКА] Не удалось открыть архив: " << inputPath << endl;
        return false;
    }

    // Читаем заголовок
    char signature[4];
    inFile.read(signature, 4);
    if (signature[0] != 'R' || signature[1] != 'L' || signature[2] != 'E') {
        cerr << "[ОШИБКА] Неверный формат файла (нет сигнатуры RLE)." << endl;
        return false;
    }

    uint32_t originalSize = 0;
    inFile.read(reinterpret_cast<char*>(&originalSize), sizeof(originalSize));

    // Читаем сжатые данные
    vector<uint8_t> compressed((istreambuf_iterator<char>(inFile)),
        istreambuf_iterator<char>());
    inFile.close();

    // Распаковка
    vector<uint8_t> decompressed;
    decompressed.reserve(originalSize);

    for (size_t i = 0; i < compressed.size(); i += 2) {
        if (i + 1 >= compressed.size()) break;
        uint8_t count = compressed[i];
        uint8_t byte = compressed[i + 1];
        for (uint8_t j = 0; j < count; ++j) {
            decompressed.push_back(byte);
        }
    }

    // Запись распакованных данных
    ofstream outFile(outputPath, ios::binary);
    if (!outFile) {
        cerr << "[ОШИБКА] Не удалось создать распакованный файл: " << outputPath << endl;
        return false;
    }
    outFile.write(reinterpret_cast<const char*>(decompressed.data()), decompressed.size());
    outFile.close();

    return true;
}

// ============================================================
//  ГЛАВНАЯ ФУНКЦИЯ (МЕНЮ)
// ============================================================
int main() {
    setlocale(LC_ALL, "Russian");

    cout << "========================================" << endl;
    cout << "  ПРОСТОЙ АРХИВАТОР (RLE-сжатие)" << endl;
    cout << "  Практическая работа №2" << endl;
    cout << "========================================" << endl;
    cout << endl;

    int choice = 0;
    do {
        cout << "Выберите действие:" << endl;
        cout << "  1 - Сжать файл" << endl;
        cout << "  2 - Распаковать архив" << endl;
        cout << "  0 - Выход" << endl;
        cout << ">>> ";
        cin >> choice;
        cin.ignore();  // очистка буфера после числа

        if (choice == 1) {
            string inputFile;
            string outputFile;
            cout << "Введите имя исходного файла: ";
            getline(cin, inputFile);
            cout << "Введите имя архива (например, archive.rle): ";
            getline(cin, outputFile);

            uintmax_t sizeBefore = getFileSize(inputFile);
            if (compressFile(inputFile, outputFile)) {
                uintmax_t sizeAfter = getFileSize(outputFile);
                cout << endl << "[ГОТОВО] Файл сжат!" << endl;
                cout << "Исходный размер: " << sizeBefore << " байт" << endl;
                cout << "Размер архива:   " << sizeAfter << " байт" << endl;
                if (sizeBefore > 0) {
                    double ratio = 100.0 * (1.0 - (double)sizeAfter / sizeBefore);
                    cout << "Степень сжатия:  " << ratio << "%" << endl;
                }
                cout << endl;
            }
            else {
                cout << "Сжатие не выполнено. Проверьте путь к файлу." << endl << endl;
            }
        }
        else if (choice == 2) {
            string archiveFile;
            string outputFile;
            cout << "Введите имя архива (.rle): ";
            getline(cin, archiveFile);
            cout << "Введите имя для распакованного файла: ";
            getline(cin, outputFile);

            if (decompressFile(archiveFile, outputFile)) {
                cout << endl << "[ГОТОВО] Архив успешно распакован в файл: "
                    << outputFile << endl << endl;
            }
            else {
                cout << "Распаковка не выполнена. Проверьте файл архива." << endl << endl;
            }
        }
        else if (choice != 0) {
            cout << "Неверный выбор. Повторите." << endl << endl;
        }

    } while (choice != 0);

    cout << "Программа завершена." << endl;

    return 0;
}