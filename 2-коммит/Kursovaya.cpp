#include <windows.h>

#include <iostream>
#include <stdexcept>

#include "models.h"

// Функции выбора
Goal goalFromChoice(int c) {
  switch (c) {
    case 1:
      return Goal::WeightLoss;
    case 2:
      return Goal::MuscleGain;
    case 3:
      return Goal::Fit;
    default:
      throw std::runtime_error("Неверный выбор цели");
  }
}

Level levelFromChoice(int c) {
  switch (c) {
    case 1:
      return Level::Beginner;
    case 2:
      return Level::Intermediate;
    case 3:
      return Level::Pro;
    default:
      throw std::runtime_error("Неверный выбор уровня");
  }
}

Place placeFromChoice(int c) {
  switch (c) {
    case 1:
      return Place::Home;
    case 2:
      return Place::Gym;
    default:
      throw std::runtime_error("Неверный выбор места");
  }
}

int main() {
  SetConsoleOutputCP(CP_UTF8);

  try {
    auto plans = loadPlans("plans.csv");

    std::cout << "Создание примерного плана тренировок\n";

    int m = 0, g = 0, l = 0, p = 0;
    bool is_valid = false;

    while (!is_valid) {
      try {
        std::cout << "Ваш пол: 1 - мужской, 2 - женский:\n";
        std::cin >> m;

        std::cout
            << "Цель: 1 - снижение веса, 2 - набор массы, 3 - быть в форме:\n";
        std::cin >> g;

        if (m == 1) {
          std::cout
              << "Уровень (Количество классических отжиманий):\n1. 0 < 10 "
                 "(Новичок), 2. 9 < 20 (Продвинутый), 3. >= 20 (Профи)\n";
          std::cin >> l;
        } else if (m == 2) {
          std::cout << "Уровень (Количество классических отжиманий):\n1. 0 < 5 "
                       "(Новичок), 2. 4 < 15 (Продвинутый), 3. >= 15 (Профи)\n";
          std::cin >> l;
        } else {
          throw std::runtime_error("Неверный выбор пола!");
        }

        std::cout << "Место:\n1 - дом, 2 - зал:\n";
        std::cin >> p;

        Goal goal = goalFromChoice(g);
        Level level = levelFromChoice(l);
        Place place = placeFromChoice(p);

        is_valid = true;

        const PlanTemplate* plan = findPlan(plans, goal, level, place);

        if (plan == nullptr) {
          std::cout
              << "Для такой комбинации план не найден. Проверьте plans.csv\n";
          return 1;
        }

        printPlan(*plan);

      } catch (const std::exception& e) {
        std::cout << "\nОШИБКА: " << e.what() << "\n";
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        std::cout << "Попробуйте еще раз!\n\n";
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