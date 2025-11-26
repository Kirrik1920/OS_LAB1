#include <iostream>     // std::cout, std::cin
#include <vector>       // std::vector
#include <cstdlib>      // exit, EXIT_FAILURE
#include <sys/types.h>  // pid_t
#include <sys/wait.h>   // waitpid, WNOHANG, WIFEXITED, WEXITSTATUS, WIFSIGNALED, WTERMSIG
#include <unistd.h>     // fork, getpid, sleep

int main() {
    std::cout << "=== Міжпроцесна комунікація через код завершення (exit code) ===\n";
    std::cout << "ОС: Linux, мова: C++, механізм: fork + waitpid(WNOHANG)\n";
    std::cout << "Задача: робота з масивом і перевірка парності елементів.\n\n";

    // 1) Зчитуємо кількість елементів масиву
    int n;
    std::cout << "Введіть кількість елементів масиву (1..200): ";
    if (!(std::cin >> n)) {
        std::cerr << "Помилка вводу n.\n";
        return EXIT_FAILURE;
    }

    if (n < 1 || n > 200) {
        std::cerr << "n має бути в діапазоні 1..200.\n";
        return EXIT_FAILURE;
    }

    // 2) Зчитуємо сам масив цілих чисел
    std::vector<int> arr(n);
    std::cout << "Введіть " << n << " цілих чисел (можуть бути будь-які int):\n";
    for (int i = 0; i < n; ++i) {
        if (!(std::cin >> arr[i])) {
            std::cerr << "Помилка вводу елемента масиву.\n";
            return EXIT_FAILURE;
        }
    }

    // 3) Створюємо дочірній процес
    pid_t pid = fork();

    if (pid < 0) {
        // Помилка створення процесу
        std::perror("fork");
        return EXIT_FAILURE;
    } else if (pid == 0) {
        // ========================== Дочірній процес ==========================
        std::cout << "\n[Child] Дочірній процес запущено. PID = " << getpid() << "\n";

        // 3.1) Вивід вихідного масиву
        std::cout << "[Child] Вхідний масив: ";
        for (int i = 0; i < n; ++i) {
            std::cout << arr[i] << (i + 1 < n ? ' ' : '\n');
        }

        // 3.2) Перевірка парності елементів.
        // Використовуємо ОДИН масив arr, без додаткових списків для парних/непарних.
        int even_count = 0;
        for (int i = 0; i < n; ++i) {
            // Перевірка парності через залишок від ділення на 2:
            // число парне, якщо arr[i] % 2 == 0
            if (arr[i] % 2 == 0) {
                ++even_count;
            }
        }

        // 3.3) Акуратний вивід парних чисел (без [] і ,):
        std::cout << "[Child] Парні числа: ";
        bool has_even = false;
        for (int i = 0; i < n; ++i) {
            if (arr[i] % 2 == 0) {
                if (has_even) {
                    std::cout << ' ';
                }
                std::cout << arr[i];
                has_even = true;
            }
        }
        if (!has_even) {
            std::cout << "(немає)";
        }
        std::cout << "\n";

        // 3.4) Акуратний вивід непарних чисел:
        std::cout << "[Child] Непарні числа: ";
        bool has_odd = false;
        for (int i = 0; i < n; ++i) {
            if (arr[i] % 2 != 0) {
                if (has_odd) {
                    std::cout << ' ';
                }
                std::cout << arr[i];
                has_odd = true;
            }
        }
        if (!has_odd) {
            std::cout << "(немає)";
        }
        std::cout << "\n";

        // 3.5) Кількість парних елементів виводимо для наочності
        std::cout << "[Child] Кількість парних елементів = " << even_count << "\n";

        // 3.6) Передаємо кількість парних елементів через exit-код.
        // Оскільки ми обмежили n ≤ 200, even_count гарантовано в діапазоні 0..200,
        // тобто точно поміщається в exit-код (1 байт, 0..255).
        int exit_code = even_count;

        std::cout << "[Child] Завершую роботу з exit-кодом = " << exit_code << "\n\n";

        _Exit(exit_code); // або exit(exit_code);
    } else {
        // ========================== Батьківський процес ==========================
        std::cout << "\n[Parent] Батьківський процес. PID = " << getpid() << "\n";
        std::cout << "[Parent] Створено дочірній процес із PID = " << pid << "\n";
        std::cout << "[Parent] Починаю опитування (polling) стану дочірнього процесу...\n\n";

        int status = 0;

        while (true) {
            // 4) Неблокуюче очікування завершення дочірнього процесу
            pid_t res = waitpid(pid, &status, WNOHANG);

            if (res == 0) {
                // Дочірній процес ще працює
                std::cout << "[Parent] Дочірній процес ще виконується... (polling)\n";
                // Невелика пауза, щоб не крутитися в голому busy-wait
                sleep(1);
            } else if (res == -1) {
                // Помилка при виклику waitpid
                std::perror("[Parent] Помилка waitpid");
                break;
            } else {
                // res == pid: дочірній процес завершився або змінено його стан
                if (WIFEXITED(status)) {
                    // 5) Нормальне завершення дочірнього процесу через exit/return
                    int exit_code = WEXITSTATUS(status);
                    std::cout << "\n[Parent] Дочірній процес (PID = " << pid
                              << ") завершився нормально.\n";
                    std::cout << "[Parent] Отриманий exit-код = " << exit_code << "\n";

                    // Інтерпретація exit-коду як результату задачі:
                    std::cout << "[Parent] Інтерпретація: кількість парних елементів у масиві = "
                              << exit_code << "\n";
                } else if (WIFSIGNALED(status)) {
                    // 6) Процес завершено сигналом
                    int sig = WTERMSIG(status);
                    std::cout << "\n[Parent] Дочірній процес (PID = " << pid
                              << ") завершено сигналом " << sig << ".\n";
                } else {
                    std::cout << "\n[Parent] Дочірній процес змінив стан (нестандартне завершення).\n";
                }
                // Виходимо з циклу, оскільки дочірній процес уже не активний
                break;
            }
        }

        // 7) На цьому етапі:
        //    - дочірній процес завершено;
        //    - waitpid() прибрав "зомбі"-стан;
        //    - додаткових дескрипторів ми не відкривали, тому закривати нічого не потрібно.
        std::cout << "\n[Parent] Батьківський процес завершує роботу.\n";
    }

    return 0;
}




/*
[Parent] Батьківський процес. PID = 2861
[Parent] Створено дочірній процес із PID = 3183
[Parent] Починаю опитування (polling) стану дочірнього процесу...

[Parent] Дочірній процес ще виконується... (polling)

[Child] Дочірній процес запущено. PID = 3183
[Child] Вхідний масив: 1 2 3 4 5 6 6 6 6 6
[Child] Парні числа: 2 4 6 6 6 6 6
[Child] Непарні числа: 1 3 5
[Child] Кількість парних елементів = 7
[Child] Завершую роботу з exit-кодом = 7

6
[Parent] Дочірній процес (PID = 3183) завершився нормально.
[Parent] Отриманий exit-код = 7
[Parent] Інтерпретація: кількість парних елементів у масиві = 7
*/