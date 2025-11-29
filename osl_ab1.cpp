// osl_ab1.cpp : Реалізація міжпроцесної комунікації через exit code з polling
//

#include <iostream>
#include <windows.h>
#include <string>

// Функція для дочірнього процесу
// Виконує просте обчислення та повертає exit code
int childProcess()
{
    std::cout << "[Дочірній процес] Початок виконання..." << std::endl;
    
    // Виконуємо просте обчислення (сума чисел від 1 до 10)
    int sum = 0;
    for (int i = 1; i <= 10; i++)
    {
        sum += i;
    }
    
    std::cout << "[Дочірній процес] Обчислення завершено. Сума чисел від 1 до 10: " << sum << std::endl;
    
    // Повертаємо exit code (можна використати будь-яке число, наприклад 42)
    int exitCode = 42;
    std::cout << "[Дочірній процес] Завершення з кодом: " << exitCode << std::endl;
    
    return exitCode;
}

// Функція для батьківського процесу
// Створює дочірній процес та опитує його стан через polling
int parentProcess()
{
    std::cout << "[Батьківський процес] Початок роботи..." << std::endl;
    
    // Отримуємо шлях до поточного виконуваного файлу
    char exePath[MAX_PATH];
    GetModuleFileNameA(NULL, exePath, MAX_PATH);
    
    // Формуємо командний рядок для дочірнього процесу
    // Передаємо аргумент "child" щоб дочірній процес знав, що він дочірній
    std::string cmdLine = std::string(exePath) + " child";
    
    // Структури для створення процесу
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    
    // Ініціалізуємо структури нулями
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));
    
    std::cout << "[Батьківський процес] Створення дочірнього процесу..." << std::endl;
    
    // Створюємо дочірній процес
    if (!CreateProcessA(
        NULL,                    // Ім'я модуля (NULL - використовується cmdLine)
        const_cast<char*>(cmdLine.c_str()), // Командний рядок
        NULL,                    // Атрибути безпеки процесу (NULL - за замовчуванням)
        NULL,                    // Атрибути безпеки потоку (NULL - за замовчуванням)
        FALSE,                   // Успадкування handles (FALSE - не успадковувати)
        0,                       // Прапори створення (0 - за замовчуванням)
        NULL,                    // Блок середовища (NULL - успадкувати)
        NULL,                    // Поточна директорія (NULL - успадкувати)
        &si,                     // Структура STARTUPINFO
        &pi))                    // Структура PROCESS_INFORMATION
    {
        std::cerr << "[Батьківський процес] Помилка створення процесу! Код помилки: " << GetLastError() << std::endl;
        return 1;
    }
    
    std::cout << "[Батьківський процес] Дочірній процес створено. PID: " << pi.dwProcessId << std::endl;
    std::cout << "[Батьківський процес] Початок опитування стану дочірнього процесу (polling)..." << std::endl;
    
    // Змінна для зберігання коду завершення
    DWORD exitCode = STILL_ACTIVE;
    int pollCount = 0;
    
    // Polling: циклічно перевіряємо стан процесу
    while (exitCode == STILL_ACTIVE)
    {
        pollCount++;
        
        // Отримуємо код завершення процесу
        // Якщо процес ще виконується, GetExitCodeProcess поверне STILL_ACTIVE (259)
        if (!GetExitCodeProcess(pi.hProcess, &exitCode))
        {
            std::cerr << "[Батьківський процес] Помилка отримання коду завершення! Код помилки: " << GetLastError() << std::endl;
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
            return 1;
        }
        
        // Якщо процес ще виконується, чекаємо трохи перед наступною перевіркою
        if (exitCode == STILL_ACTIVE)
        {
            // Виводимо інформацію про опитування
            if (pollCount % 10 == 0) // Виводимо кожні 10 ітерацій
            {
                std::cout << "[Батьківський процес] Опитування #" << pollCount << " - процес ще виконується..." << std::endl;
            }
            
            // Невелика затримка для polling (100 мілісекунд)
            Sleep(100);
        }
    }
    
    std::cout << "[Батьківський процес] Дочірній процес завершено!" << std::endl;
    std::cout << "[Батьківський процес] Всього виконано опитувань: " << pollCount << std::endl;
    std::cout << "[Батьківський процес] Код завершення дочірнього процесу: " << exitCode << std::endl;
    
    // Закриваємо handles процесу та потоку
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    
    std::cout << "[Батьківський процес] Всі ресурси закрито. Завершення роботи." << std::endl;
    
    // Повертаємо код завершення дочірнього процесу як результат комунікації
    return static_cast<int>(exitCode);
}

int main(int argc, char* argv[])
{
    // Перевіряємо аргументи командного рядка
    // Якщо передано "child", то це дочірній процес
    if (argc > 1 && std::string(argv[1]) == "child")
    {
        // Дочірній процес
        int exitCode = childProcess();
        exit(exitCode);
    }
    else
    {
        // Батьківський процес
        int result = parentProcess();
        std::cout << "\n=== РЕЗУЛЬТАТ КОМУНІКАЦІЇ ===" << std::endl;
        std::cout << "Код завершення дочірнього процесу (отримано через exit code): " << result << std::endl;
        return 0;
    }
}
