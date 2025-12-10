#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <fstream>
#include <string>
#include <sstream>
#include <limits>
#include <cstdlib>
#include <ctime>

using namespace std;

//структура для хранения времени
struct Time {
    int hours;
    int minutes;
    int seconds;
};

//глобальные переменные для многопоточности
mutex mtx;
vector<string> invalidTimes;  //список неправильных форматов
int invalidCount = 0;         //счетчик неправильных форматов

//проверка корректности времени
bool isValidTime(const Time& t) {
    return (t.hours >= 0 && t.hours < 24) &&
           (t.minutes >= 0 && t.minutes < 60) &&
           (t.seconds >= 0 && t.seconds < 60);
}

//форматирование времени в строку HH:MM:SS
string formatTime(const Time& t) {
    stringstream ss;
    ss << setw(2) << setfill('0') << t.hours << ":"
       << setw(2) << setfill('0') << t.minutes << ":"
       << setw(2) << setfill('0') << t.seconds;
    return ss.str();
}

//обработка части массива в потоке
void processChunk(const vector<Time>& times, int start, int end) {
    int localCount = 0;
    vector<string> localInvalidTimes;
    
    //проверка элементов в назначенном диапазоне
    for (int i = start; i < end; i++) {
        if (!isValidTime(times[i])) {
            localCount++;
            localInvalidTimes.push_back(formatTime(times[i]));
        }
    }
    
    //синхронизация доступа к общим данным
    lock_guard<mutex> lock(mtx);
    invalidCount += localCount;
    invalidTimes.insert(invalidTimes.end(), localInvalidTimes.begin(), localInvalidTimes.end());
}

//чтение данных из файла
vector<Time> readDataFromFile(const string& filename, int& linesProcessed) {
    vector<Time> times;
    ifstream file(filename);
    linesProcessed = 0;
    
    if (!file.is_open()) {
        cout << "Файл " << filename << " не существует." << endl;
        return times;
    }
    
    cout << "Чтение данных из файла " << filename << "..." << endl;
    
    string line;
    int validCount = 0;
    
    //построчное чтение файла
    while (getline(file, line)) {
        linesProcessed++;
        Time t;
        char colon1, colon2;
        stringstream ss(line);
        
        //парсинг строки формата HH:MM:SS
        if (ss >> t.hours >> colon1 >> t.minutes >> colon2 >> t.seconds) {
            if (colon1 == ':' && colon2 == ':') {
                times.push_back(t);
                validCount++;
            }
        }
        
        //индикатор прогресса для больших файлов
        if (linesProcessed % 100000 == 0) {
            cout << "  Прочитано " << linesProcessed << " строк..." << endl;
        }
    }
    
    file.close();
    
    if (linesProcessed > 0) {
        cout << "Обработано " << linesProcessed << " строк." << endl;
        cout << "Успешно прочитано " << validCount << " записей времени." << endl;
    }
    
    return times;
}

//генерация данных и сохранение в файл
void generateDataToFile(const string& filename, int dataSize) {
    cout << "Генерация " << dataSize << " записей в файл " << filename << "..." << endl;
    
    ofstream file(filename);
    if (!file.is_open()) {
        cerr << "Ошибка: не удалось создать файл " << filename << endl;
        return;
    }
    
    //инициализация генератора случайных чисел
    srand(time(nullptr));
    
    for (int i = 0; i < dataSize; i++) {
        Time t;
        
        //первые несколько фиксированных примеров из задания
        if (i == 0) t = {10, 100, 10};
        else if (i == 1) t = {25, 30, 45};
        else if (i == 2) t = {12, 61, 0};
        else if (i == 3) t = {8, 30, 75};
        else if (i == 4) t = {-1, 30, 45};
        else if (i == 5) t = {10, -5, 45};
        else if (i == 6) t = {15, 30, -10};
        else if (i == 7) t = {10, 100, 10};
        else if (i % 100 == 0) {
            t = {i % 25, i % 70, i % 80}; //специально некорректные
        } else {
            t = {i % 24, i % 60, i % 60}; //корректные
        }
        
        //запись отформатированного времени в файл
        file << setw(2) << setfill('0') << t.hours << ":"
             << setw(2) << setfill('0') << t.minutes << ":"
             << setw(2) << setfill('0') << t.seconds << endl;
        
        //индикатор прогресса для больших объемов
        if (dataSize > 100000 && i % 100000 == 0 && i > 0) {
            cout << "  Сгенерировано " << i << " записей..." << endl;
        }
    }
    
    file.close();
    cout << "Файл сгенерирован: " << filename << " (" << dataSize << " записей)" << endl;
}

7//генерация случайных данных в оперативную память
vector<Time> generateRandomData(int dataSize) {
    cout << "Генерация " << dataSize << " случайных записей..." << endl;
    
    vector<Time> times;
    times.reserve(dataSize);
    
    srand(time(nullptr));
    
    for (int i = 0; i < dataSize; i++) {
        Time t;
        
        //фиксированные примеры из задания
        if (i == 0) t = {10, 100, 10};
        else if (i == 1) t = {25, 30, 45};
        else if (i == 2) t = {12, 61, 0};
        else if (i == 3) t = {8, 30, 75};
        else if (i == 4) t = {-1, 30, 45};
        else if (i == 5) t = {10, -5, 45};
        else if (i == 6) t = {15, 30, -10};
        else if (i == 7) t = {10, 100, 10};
        else {
            //10% вероятность сгенерировать некорректное время
            if (rand() % 10 == 0) {
                t = {
                    rand() % 50 - 5,      //часы: от -5 до 44
                    rand() % 120 - 10,    //минуты: от -10 до 109
                    rand() % 120 - 10     //секунды: от -10 до 109
                };
            } else {
                t = {
                    rand() % 24,          //корректные часы
                    rand() % 60,          //корректные минуты
                    rand() % 60           //корректные секунды
                };
            }
        }
        
        times.push_back(t);
        
        //индикатор прогресса
        if (dataSize > 100000 && i % 100000 == 0 && i > 0) {
            cout << "  Сгенерировано " << i << " записей..." << endl;
        }
    }
    
    cout << "Случайные данные сгенерированы: " << dataSize << " записей" << endl;
    return times;
}

//ввод целого числа с валидацией диапазона
int inputInteger(const string& prompt, int minValue, int maxValue) {
    int value;
    while (true) {
        cout << prompt;
        if (!(cin >> value)) {
            cout << "Ошибка! Введите целое число." << endl;
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }
        if (value < minValue || value > maxValue) {
            cout << "Ошибка! Значение должно быть от " << minValue << " до " << maxValue << "." << endl;
            continue;
        }
        break;
    }
    return value;
}

int main() {
    cout << "=== ПРОГРАММА ДЛЯ ПРОВЕРКИ ФОРМАТА ВРЕМЕНИ ===" << endl;
    cout << "============================================" << endl << endl;
    
    //ввод количества потоков
    int numThreads;
    cout << "=== ВВОД КОЛИЧЕСТВА ПОТОКОВ ===" << endl;
    numThreads = inputInteger("Введите количество потоков (1-16): ", 1, 16);
    
    cout << "\n=== ВЫБОР ИСТОЧНИКА ДАННЫХ ===" << endl;
    cout << "1. Чтение данных из файла" << endl;
    cout << "2. Случайная генерация (в память)" << endl;
    
    int choice = inputInteger("Выберите вариант (1 или 2): ", 1, 2);
    
    vector<Time> times;
    int dataSize = 0;
    string filename;
    
    //обработка выбора источника данных
    if (choice == 1) {
        cout << "\n=== ВВОД ИМЕНИ ФАЙЛА ===" << endl;
        cout << "Введите имя файла: ";
        cin >> filename;
        
        cout << "\n=== ЧТЕНИЕ/СОЗДАНИЕ ФАЙЛА ДАННЫХ ===" << endl;
        cout << "Файл: " << filename << endl;
        
        int linesProcessed = 0;
        times = readDataFromFile(filename, linesProcessed);
        
        //если файл не существует или пустой
        if (linesProcessed == 0) {
            cout << "\nФайл не существует или пустой." << endl;
            dataSize = inputInteger("Введите количество записей для генерации (1000-10000000): ", 1000, 10000000);
            
            generateDataToFile(filename, dataSize);
            
            times = readDataFromFile(filename, linesProcessed);
            
            if (times.empty()) {
                cerr << "Критическая ошибка: не удалось сгенерировать/прочитать данные." << endl;
                return 1;
            }
        } else {
            dataSize = times.size();
            cout << "\nФайл успешно прочитан." << endl;
        }
    } else {
        //случайная генерация данных
        cout << "\n=== ГЕНЕРАЦИЯ СЛУЧАЙНЫХ ДАННЫХ ===" << endl;
        dataSize = inputInteger("Введите количество записей для генерации (1000-10000000): ", 1000, 10000000);
        times = generateRandomData(dataSize);
        filename = "Случайная генерация";
    }
    
    //вывод параметров запуска
    cout << "\n=== ПАРАМЕТРЫ ЗАПУСКА ===" << endl;
    cout << "Источник данных: " << (choice == 1 ? "Файл" : "Случайная генерация") << endl;
    if (choice == 1) {
        cout << "Имя файла: " << filename << endl;
    }
    cout << "Размер массива данных: " << dataSize << endl;
    cout << "Количество потоков: " << numThreads << endl;
    cout << endl;
    
    //показ первых элементов для проверки
    cout << "Первые 5 элементов массива:" << endl;
    for (int i = 0; i < min(5, dataSize); i++) {
        cout << "  " << formatTime(times[i]) << endl;
    }
    cout << endl;
    
    //однопоточная обработка
    cout << "=== ОБРАБОТКА БЕЗ МНОГОПОТОЧНОСТИ ===" << endl;
    auto startSingle = chrono::high_resolution_clock::now();
    
    vector<string> invalidTimesSingle;
    int invalidCountSingle = 0;
    
    //последовательная проверка всех элементов
    for (const auto& t : times) {
        if (!isValidTime(t)) {
            invalidCountSingle++;
            invalidTimesSingle.push_back(formatTime(t));
        }
    }
    
    auto endSingle = chrono::high_resolution_clock::now();
    auto durationSingle = chrono::duration_cast<chrono::microseconds>(endSingle - startSingle);
    
    cout << "Завершено. Найдено " << invalidCountSingle << " ошибок." << endl << endl;
    
    //многопоточная обработка
    cout << "=== ОБРАБОТКА С МНОГОПОТОЧНОСТЬЮ (" << numThreads << " потоков) ===" << endl;
    
    //сброс глобальных переменных
    invalidTimes.clear();
    invalidCount = 0;
    
    auto startMulti = chrono::high_resolution_clock::now();
    
    vector<thread> threads;
    int chunkSize = dataSize / numThreads;
    
    //создание и запуск потоков
    for (int i = 0; i < numThreads; i++) {
        int start = i * chunkSize;
        int end = (i == numThreads - 1) ? dataSize : (i + 1) * chunkSize;
        threads.emplace_back(processChunk, cref(times), start, end);
    }
    
    //ожидание завершения всех потоков
    for (auto& t : threads) {
        t.join();
    }
    
    auto endMulti = chrono::high_resolution_clock::now();
    auto durationMulti = chrono::duration_cast<chrono::microseconds>(endMulti - startMulti);
    
    cout << "Завершено. Найдено " << invalidCount << " ошибок." << endl << endl;
    
    //вывод результатов
    cout << "=== РЕЗУЛЬТАТЫ ОБРАБОТКИ ===" << endl;
    cout << "=============================" << endl;
    
    //время выполнения однопоточной версии
    cout << "Время обработки без использования многопоточности: " 
         << durationSingle.count() << " мкс" << endl;
    
    //время выполнения многопоточной версии
    cout << "Время обработки с использованием многопоточности: " 
         << durationMulti.count() << " мкс" << endl;
    
    //расчет ускорения
    if (durationSingle.count() > 0 && durationMulti.count() > 0) {
        double speedup = static_cast<double>(durationSingle.count()) / durationMulti.count();
        cout << "Ускорение: " << fixed << setprecision(2) << speedup << "x" << endl;
    } else {
        cout << "Ускорение: невозможно вычислить" << endl;
    }
    
    cout << endl;
    
    //вывод списка неправильных форматов
    cout << "Список неправильно указанных форматов времени:" << endl;
    cout << "----------------------------------------------" << endl;
    
    if (invalidTimes.empty()) {
        cout << "Неправильных форматов времени не найдено." << endl;
    } else {
        //ограничение вывода до 15 примеров
        int examplesToShow = min(15, invalidCount);
        for (int i = 0; i < examplesToShow; i++) {
            cout << invalidTimes[i] << endl;
        }
        
        if (invalidCount > examplesToShow) {
            cout << "... и еще " << (invalidCount - examplesToShow) 
                 << " неправильных форматов" << endl;
        }
    }
    
    cout << endl;
    cout << "Количество неправильно указанных форматов времени: " 
         << invalidCount << endl;
    
    //проверка корректности многопоточности
    if (invalidCount == invalidCountSingle) {
        cout << "✓ Результаты однопоточной и многопоточной обработки совпадают." << endl;
    } else {
        cout << "✗ Ошибка: результаты не совпадают!" << endl;
        cout << "  Однопоточная обработка: " << invalidCountSingle << " ошибок" << endl;
        cout << "  Многопоточная обработка: " << invalidCount << " ошибок" << endl;
    }
    
    cout << "=============================" << endl;
    
    return 0;
}
