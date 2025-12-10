#include <iostream>
#include <thread>
#include <mutex>
#include <shared_mutex>
#include <vector>
#include <chrono>
#include <random>
#include <atomic>
#include <condition_variable>
#include <iomanip>

using namespace std;
using namespace chrono;

//класс для реализации задачи "читатели-писатели"
class ReadersWriters {
private:
    //разделяемые данные
    int shared_data;
    
    //примитивы синхронизации
    shared_timed_mutex rw_mutex;
    mutex counter_mutex;
    mutex write_mutex;
    condition_variable cv;
    
    //счетчики активных и ожидающих потоков
    atomic<int> active_readers{0};
    atomic<int> waiting_writers{0};
    atomic<int> waiting_readers{0};
    
    //статистика производительности
    atomic<long long> total_read_time{0};
    atomic<long long> total_write_time{0};
    atomic<int> read_count{0};
    atomic<int> write_count{0};
    
    //флаг остановки всех потоков
    atomic<bool> stop{false};
    
public:
    ReadersWriters() : shared_data(0) {}
    
    //чтение с приоритетом читателей
    void readWithReadersPriority(int reader_id) {
        auto start = high_resolution_clock::now();
        
        //вход в секцию чтения
        {
            lock_guard<mutex> lock(counter_mutex);
            active_readers++;
            if (active_readers == 1) {
                rw_mutex.lock_shared();
            }
        }
        
        //операция чтения данных
        {
            lock_guard<mutex> lock(counter_mutex);
            if (!stop) {
                cout << "[" << setw(2) << reader_id << "] Читатель читает: " 
                     << shared_data << " (читателей: " << active_readers 
                     << ")" << endl;
            }
        }
        
        //имитация работы чтения
        this_thread::sleep_for(milliseconds(50 + rand() % 100));
        
        //выход из секции чтения
        {
            lock_guard<mutex> lock(counter_mutex);
            active_readers--;
            if (active_readers == 0) {
                rw_mutex.unlock_shared();
            }
        }
        
        auto end = high_resolution_clock::now();
        total_read_time += duration_cast<microseconds>(end - start).count();
        read_count++;
    }
    
    //запись с приоритетом читателей
    void writeWithReadersPriority(int writer_id, int value) {
        auto start = high_resolution_clock::now();
        
        //захват эксклюзивной блокировки для записи
        rw_mutex.lock();
        
        //операция записи данных
        {
            lock_guard<mutex> lock(counter_mutex);
            if (!stop) {
                shared_data = value;
                cout << "[" << setw(2) << writer_id << "] Писатель записывает: " 
                     << value << " (читателей: " << active_readers 
                     << ")" << endl;
            }
        }
        
        //имитация работы записи
        this_thread::sleep_for(milliseconds(100 + rand() % 150));
        
        //освобождение блокировки записи
        rw_mutex.unlock();
        
        auto end = high_resolution_clock::now();
        total_write_time += duration_cast<microseconds>(end - start).count();
        write_count++;
    }
    
    //чтение с приоритетом писателей
    void readWithWritersPriority(int reader_id) {
        auto start = high_resolution_clock::now();
        
        //проверка наличия ожидающих писателей
        {
            unique_lock<mutex> lock(write_mutex);
            waiting_readers++;
            cv.wait(lock, [this]() { 
                return waiting_writers == 0 || stop.load(); 
            });
            waiting_readers--;
        }
        
        //вход в секцию чтения
        {
            lock_guard<mutex> lock(counter_mutex);
            active_readers++;
            if (active_readers == 1) {
                rw_mutex.lock_shared();
            }
        }
        
        //операция чтения данных
        {
            lock_guard<mutex> lock(counter_mutex);
            if (!stop) {
                cout << "[" << setw(2) << reader_id << "] Читатель читает: " 
                     << shared_data << " (читателей: " << active_readers 
                     << ", писателей в очереди: " << waiting_writers << ")" << endl;
            }
        }
        
        //имитация работы чтения
        this_thread::sleep_for(milliseconds(50 + rand() % 100));
        
        //выход из секции чтения
        {
            lock_guard<mutex> lock(counter_mutex);
            active_readers--;
            if (active_readers == 0) {
                rw_mutex.unlock_shared();
                cv.notify_all();
            }
        }
        
        auto end = high_resolution_clock::now();
        total_read_time += duration_cast<microseconds>(end - start).count();
        read_count++;
    }
    
    //запись с приоритетом писателей
    void writeWithWritersPriority(int writer_id, int value) {
        auto start = high_resolution_clock::now();
        
        //добавление в очередь ожидания писателей
        {
            lock_guard<mutex> lock(write_mutex);
            waiting_writers++;
        }
        
        //захват эксклюзивной блокировки для записи
        rw_mutex.lock();
        
        //операция записи данных
        {
            lock_guard<mutex> lock(counter_mutex);
            if (!stop) {
                shared_data = value;
                cout << "[" << setw(2) << writer_id << "] Писатель записывает: " 
                     << value << " (читателей в очереди: " << waiting_readers 
                     << ", писателей в очереди: " << waiting_writers - 1 << ")" << endl;
            }
        }
        
        //имитация работы записи
        this_thread::sleep_for(milliseconds(100 + rand() % 150));
        
        //освобождение блокировки записи
        rw_mutex.unlock();
        
        //удаление из очереди и уведомление ожидающих
        {
            lock_guard<mutex> lock(write_mutex);
            waiting_writers--;
            if (waiting_writers == 0) {
                cv.notify_all();
            }
        }
        
        auto end = high_resolution_clock::now();
        total_write_time += duration_cast<microseconds>(end - start).count();
        write_count++;
    }
    
    //остановка всех потоков
    void stopThreads() {
        stop = true;
        cv.notify_all();
    }
    
    //вывод статистики выполнения
    void printStatistics() {
        cout << "\n=== СТАТИСТИКА ===" << endl;
        cout << "Всего операций чтения: " << read_count << endl;
        cout << "Всего операций записи: " << write_count << endl;
        
        if (read_count > 0) {
            cout << "Среднее время чтения: " 
                 << total_read_time / read_count << " мкс" << endl;
        }
        
        if (write_count > 0) {
            cout << "Среднее время записи: " 
                 << total_write_time / write_count << " мкс" << endl;
        }
        
        cout << "Финальное значение данных: " << shared_data << endl;
    }
    
    //сброс статистики для нового запуска
    void resetStatistics() {
        total_read_time = 0;
        total_write_time = 0;
        read_count = 0;
        write_count = 0;
        stop = false;
    }
};

//функция потока-читателя
void readerFunction(ReadersWriters& rw, int id, int algorithm, int iterations) {
    for (int i = 0; i < iterations; i++) {
        if (algorithm == 1) {
            rw.readWithReadersPriority(id);
        } else {
            rw.readWithWritersPriority(id);
        }
        //случайная пауза между операциями
        this_thread::sleep_for(milliseconds(rand() % 200));
    }
}

//функция потока-писателя
void writerFunction(ReadersWriters& rw, int id, int algorithm, int iterations) {
    for (int i = 0; i < iterations; i++) {
        int value = id * 100 + i;
        if (algorithm == 1) {
            rw.writeWithReadersPriority(id, value);
        } else {
            rw.writeWithWritersPriority(id, value);
        }
        //случайная пауза между операциями
        this_thread::sleep_for(milliseconds(rand() % 300));
    }
}

int main() {
    srand(time(nullptr));
    
    cout << "=== ЗАДАЧА 'ЧИТАТЕЛИ-ПИСАТЕЛИ' ===" << endl;
    cout << "==================================" << endl;
    
    //параметры симуляции
    int num_readers, num_writers, algorithm_choice;
    int read_iterations, write_iterations;
    
    //ввод параметров от пользователя
    cout << "\nВведите количество потоков-читателей: ";
    cin >> num_readers;
    
    cout << "Введите количество потоков-писателей: ";
    cin >> num_writers;
    
    cout << "\nВведите количество операций чтения для каждого читателя: ";
    cin >> read_iterations;
    
    cout << "Введите количество операций записи для каждого писателя: ";
    cin >> write_iterations;
    
    cout << "\nВыберите алгоритм синхронизации:" << endl;
    cout << "1 - Приоритет читателей" << endl;
    cout << "2 - Приоритет писателей" << endl;
    cout << "Ваш выбор (1 или 2): ";
    cin >> algorithm_choice;
    
    //валидация выбора алгоритма
    if (algorithm_choice != 1 && algorithm_choice != 2) {
        cout << "Неверный выбор. Используется приоритет читателей." << endl;
        algorithm_choice = 1;
    }
    
    ReadersWriters rw;
    vector<thread> threads;
    
    cout << "\n=== ЗАПУСК СИМУЛЯЦИИ ===" << endl;
    cout << "Алгоритм: ";
    if (algorithm_choice == 1) {
        cout << "Приоритет читателей" << endl;
    } else {
        cout << "Приоритет писателей" << endl;
    }
    cout << "Читатели: " << num_readers << ", Писатели: " << num_writers << endl;
    cout << "==================================" << endl;
    
    auto start_time = high_resolution_clock::now();
    
    //создание и запуск потоков-читателей
    for (int i = 0; i < num_readers; i++) {
        threads.emplace_back(readerFunction, ref(rw), i, algorithm_choice, read_iterations);
    }
    
    //создание и запуск потоков-писателей
    for (int i = 0; i < num_writers; i++) {
        threads.emplace_back(writerFunction, ref(rw), i, algorithm_choice, write_iterations);
    }
    
    //ожидание завершения всех потоков
    for (auto& t : threads) {
        t.join();
    }
    
    auto end_time = high_resolution_clock::now();
    auto total_time = duration_cast<milliseconds>(end_time - start_time);
    
    //вывод статистики выполнения
    rw.printStatistics();
    
    cout << "\nОбщее время выполнения: " << total_time.count() << " мс" << endl;
    
    //характеристики выбранного алгоритма синхронизации
    cout << "\n=== ХАРАКТЕРИСТИКИ ВЫБРАННОГО АЛГОРИТМА ===" << endl;
    if (algorithm_choice == 1) {
        cout << "Приоритет читателей:" << endl;
        cout << "- Несколько читателей могут работать одновременно" << endl;
        cout << "- Писатель ждет, пока все читатели завершат работу" << endl;
        cout << "- Возможное голодание писателей при непрерывном потоке читателей" << endl;
    } else {
        cout << "Приоритет писателей:" << endl;
        cout << "- Писатели имеют приоритет над читателями" << endl;
        cout << "- Используется очередь ожидания" << endl;
        cout << "- Возможное голодание читателей при непрерывном потоке писателей" << endl;
    }
    
    cout << "\nСимуляция завершена успешно!" << endl;
    
    return 0;
}
