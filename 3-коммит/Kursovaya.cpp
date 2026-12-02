#include <windows.h>

#include <iostream>
#include <stdexcept>

#include "models.h"
#include "user.h"

// Вспомогательная функция: считает реальное количество символов в русской
// строке
int utf8_length(const std::string& str) {
  int len = 0;
  for (char c : str) {
    if ((c & 0xc0) != 0x80) len++;  // Считаем только первые байты символов
  }
  return len;
}

// Функция для добавления пробелов справа до нужной ширины
std::string padRight(const std::string& str, int width) {
  int len = utf8_length(str);
  if (len >= width) return str + " ";
  return str + std::string(width - len, ' ');
}

int main() {
  SetConsoleOutputCP(CP_UTF8);

  try {
    auto plans = loadPlans("plans.csv");

    std::cout << "Добро пожаловать в Журнал тренировок!\n";
    std::cout << "1. У меня уже есть аккаунт (Вход)\n";
    std::cout << "2. Я здесь впервые (Регистрация)\n";
    std::cout << "Выбор: ";

    int authChoice;
    std::cin >> authChoice;

    User currentUser;

    if (authChoice == 2) {
      currentUser = createNewUser(plans);
    } else if (authChoice == 1) {
      // --- КОСТЫЛЬ: Проверяем, есть ли вообще пользователи ---
      if (getNextUserId() == 1) {
        std::cout << "\nОШИБКА: В системе еще нет ни одного "
                     "зарегистрированного пользователя!\n";
        std::cout << "Пожалуйста, перезапустите программу и выберите пункт 2 "
                     "(Регистрация).\n";
        std::cout << "\nНажмите Enter, чтобы выйти...";
        std::cin.ignore();
        std::cin.get();
        return 0;  // Завершаем работу, так как входить пока некому
      }
      // -----------------------------------------------------

      bool loginSuccess = false;

      // Цикл будет крутиться, пока пользователь не введет правильный ID
      while (!loginSuccess) {
        try {
          std::cout << "Введите ваш ID: ";
          int id;
          std::cin >> id;

          // Защита от ввода букв вместо цифр
          if (std::cin.fail()) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            throw std::runtime_error(
                "Ошибка: ID должен состоять только из цифр!");
          }

          currentUser =
              loadUser(id);  // Если файла нет, эта строка выбросит ошибку

          loginSuccess = true;  // Если мы дошли сюда, значит ID правильный
          std::cout << "С возвращением! Ваш ID: " << currentUser.id << "\n";

        } catch (const std::exception& e) {
          // Ловим ошибку, пишем пользователю и цикл начинается заново
          std::cout << "\nОШИБКА: " << e.what() << "\n";
          std::cout << "Пожалуйста, попробуйте еще раз.\n\n";
        }
      }
    } else {
      std::cout << "Неверный выбор.\n";
      return 1;
    }

    // --- МЕНЮ ПОЛЬЗОВАТЕЛЯ ---
    bool running = true;
    while (running) {
      std::cout << "\n--- ГЛАВНОЕ МЕНЮ ---\n";
      std::cout << "1. Посмотреть мой план тренировок\n";
      std::cout << "2. Записать прошедшую тренировку (В разработке)\n";
      std::cout << "0. Выход\n";
      std::cout << "Выбор: ";
      int menuChoice;
      std::cin >> menuChoice;

      switch (menuChoice) {
        case 1: {
          std::cout << "\nЗагрузка вашего плана...\n";
          auto myExercises = loadUserPlan(currentUser.id);

          if (myExercises.empty()) {
            std::cout << "Ваш план пока пуст. Добавьте упражнения!\n";
          } else {
            std::cout << "\n--- ВАШ ПЕРСОНАЛЬНЫЙ ПЛАН ---\n";
            std::cout << "-----------------------------------------------------"
                         "---------------------------\n";

            // Выводим заголовок с точным выравниванием
            std::cout << padRight("№", 3) << "| " << padRight("Тип", 10) << "| "
                      << padRight("Название", 22) << "| "
                      << padRight("Подходы", 8) << "| "
                      << padRight("Повторения", 12) << "| "
                      << "Заметки\n";
            std::cout << "-----------------------------------------------------"
                         "---------------------------\n";

            for (size_t i = 0; i < myExercises.size(); ++i) {
              const auto& ex = myExercises[i];

              // Выводим строки с выравниванием
              std::cout << padRight(std::to_string(i + 1), 3) << "| "
                        << padRight(ex.type, 10) << "| "
                        << padRight(ex.name, 22) << "| "
                        << padRight(std::to_string(ex.sets), 8) << "| "
                        << padRight(ex.reps, 12) << "| " << ex.notes << "\n";
            }
            std::cout << "-----------------------------------------------------"
                         "---------------------------\n";
          }
          break;
        }
        case 2:
          std::cout << "Функция добавления тренировки скоро появится!\n";
          break;
        case 0:
          running = false;
          break;
        default:
          std::cout << "Неверный пункт меню.\n";
      }
    }
  } catch (const std::exception& e) {
    std::cout << "Критическая ошибка: " << e.what() << "\n";
  }

  std::cout << "\nНажмите Enter, чтобы выйти...";
  std::cin.ignore();
  std::cin.get();
  return 0;
}
