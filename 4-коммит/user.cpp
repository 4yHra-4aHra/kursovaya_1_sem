#include "user.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace fs = std::filesystem;

int getValidInt() {
  int value;
  while (true) {
    std::cin >> value;
    if (std::cin.fail()) {
      std::cin.clear();
      std::cin.ignore(10000, '\n');
      std::cout << "ОШИБКА: Пожалуйста, введите число!\n-> ";
    } else {
      std::cin.ignore(10000, '\n');
      return value;
    }
  }
}

double getValidDouble() {
  double value;
  while (true) {
    std::cin >> value;
    if (std::cin.fail()) {
      std::cin.clear();
      std::cin.ignore(10000, '\n');
      std::cout << "ОШИБКА: Пожалуйста, введите число!\n-> ";
    } else if (value < 0) {
      std::cout << "ОШИБКА: Вес не может быть отрицательным.\n-> ";
      std::cin.ignore(10000, '\n');
    } else {
      std::cin.ignore(10000, '\n');
      return value;
    }
  }
}

int getNextUserId() {
  int id = 1;
  while (fs::exists("users/" + std::to_string(id))) {
    id++;
  }
  return id;
}

User createNewUser(std::vector<PlanTemplate>& plans) {
  User newUser;
  newUser.id = getNextUserId();
  newUser.duty = 0;

  std::cout << "\nВаш новый ID: " << newUser.id << "\n";
  fs::create_directories("users/" + std::to_string(newUser.id));

  // Запрашиваем имя
  std::cout << "Как к вам обращаться? (введите имя): ";
  std::getline(std::cin, newUser.name);
  while (newUser.name.empty()) {
    std::cout << "ОШИБКА: имя не может быть пустым. Введите имя: ";
    std::getline(std::cin, newUser.name);
  }
  std::cout << "Приятно познакомиться, " << newUser.name << "!\n";

  int needPlan = 0;
  while (needPlan != 1 && needPlan != 2) {
    std::cout
        << "\nНужен ли вам примерный план тренировок?\n1 - Да, 2 - Нет:\n";
    needPlan = getValidInt();

    if (needPlan != 1 && needPlan != 2) {
      std::cout << "ОШИБКА: Пожалуйста, введите 1 (Да) или 2 (Нет).\n";
    }
  }

  if (std::cin.fail()) {
    std::cin.clear();
    std::cin.ignore(10000, '\n');
    needPlan = -1;
  }

  if (needPlan == 1) {
    bool is_valid = false;

    while (!is_valid) {
      try {
        int m = 0, g = 0, l = 0, p = 0;

        std::cout << "Ваш пол: 1 - мужской, 2 - женский:\n";
        std::cin >> m;
        if (std::cin.fail()) {
          std::cin.clear();
          std::cin.ignore(10000, '\n');
          throw std::runtime_error("Пол должен быть числом!");
        }

        std::cout
            << "Цель: 1 - снижение веса, 2 - набор массы, 3 - быть в форме:\n";
        std::cin >> g;
        if (std::cin.fail()) {
          std::cin.clear();
          std::cin.ignore(10000, '\n');
          throw std::runtime_error("Цель должна быть числом!");
        }

        if (m == 1) {
          std::cout << "Уровень (отжимания):\n1. < 10 (Новичок), 2. < 20 "
                       "(Продвинутый), 3. >= 20 (Профи)\n";
          std::cin >> l;
        } else if (m == 2) {
          std::cout << "Уровень (отжимания):\n1. < 5 (Новичок), 2. < 15 "
                       "(Продвинутый), 3. >= 15 (Профи)\n";
          std::cin >> l;
        } else {
          throw std::runtime_error("Неверный выбор пола! Такого варианта нет.");
        }
        if (std::cin.fail()) {
          std::cin.clear();
          std::cin.ignore(10000, '\n');
          throw std::runtime_error("Уровень должен быть числом!");
        }

        std::cout << "Место:\n1 - дом, 2 - зал:\n";
        std::cin >> p;
        if (std::cin.fail()) {
          std::cin.clear();
          std::cin.ignore(10000, '\n');
          throw std::runtime_error("Место должно быть числом!");
        }

        newUser.goal = goalFromChoice(g);
        newUser.level = levelFromChoice(l);
        newUser.place = placeFromChoice(p);

        const PlanTemplate* plan =
            findPlan(plans, newUser.goal, newUser.level, newUser.place);
        if (plan) {
          savePlanToFile(
              *plan, "users/" + std::to_string(newUser.id) + "/main_plan.csv");
          std::cout << "План сохранен в ваш личный файл!\n";
        } else {
          std::cout
              << "План для таких параметров не найден. Создан пустой план.\n";
          std::ofstream emptyPlan("users/" + std::to_string(newUser.id) +
                                  "/main_plan.csv");
          emptyPlan << "type;name;sets;reps;cargo;notes\n";
        }

        is_valid = true;

      } catch (const std::exception& e) {
        std::cout << "\nОШИБКА: " << e.what() << "\n";
        std::cout << "Пожалуйста, ответьте на вопросы заново.\n\n";
      }
    }
  } else {
    std::cout << "Вы выбрали самостоятельное составление плана.\n";
    std::ofstream outPlan("users/" + std::to_string(newUser.id) +
                          "/main_plan.csv");
    outPlan << "type;name;sets;reps;cargo;notes\n";

    int g = 0;
    std::cout << "Какая у вас цель? 1 - снижение веса, 2 - набор массы, 3 - "
                 "быть в форме:\n";
    g = getValidInt();
    newUser.goal = goalFromChoice(g);

    newUser.level = Level::Beginner;
    newUser.place = Place::Home;

    std::cout << "Сколько упражнений вы хотите добавить в свой план? (введите "
                 "0, если пока не хотите добавлять): ";
    int count = getValidInt();

    for (int i = 0; i < count; ++i) {
      std::string type, name, reps, notes;
      int sets;

      std::cout << "\nУпражнение " << i + 1
                << " (введите 0 для завершения добавления):\n";

      std::cout << "Тип (например, Силовая или Кардио): ";
      std::cin >> type;
      if (type == "0") {
        std::cout << "Добавление упражнений завершено.\n";
        break;
      }

      std::cout << "Название: ";
      std::cin.ignore();
      std::getline(std::cin, name);
      if (name == "0") {
        std::cout << "Добавление упражнений завершено.\n";
        break;
      }

      std::cout << "Количество подходов: ";
      sets = getValidInt();
      if (sets == 0) {
        std::cout << "Добавление упражнений завершено.\n";
        break;
      }

      std::cout << "Количество повторений (или время): ";
      std::getline(std::cin, reps);
      if (reps == "0") {
        std::cout << "Добавление упражнений завершено.\n";
        break;
      }

      std::cout << "Заметки (до 8 слов, можно оставить пустым): ";
      std::getline(std::cin, notes);
      if (notes == "0") {
        std::cout << "Добавление упражнений завершено.\n";
        break;
      }

      outPlan << type << ";" << name << ";" << sets << ";" << reps << ";"
              << notes << "\n";
    }
    std::cout << "\nВаш план сохранен!\n";
  }

  std::cout << "Введите ваш текущий вес (кг): ";
  newUser.currentWeight = getValidInt();
  newUser.startWeight = newUser.currentWeight;

  if (newUser.goal == Goal::WeightLoss || newUser.goal == Goal::MuscleGain) {
    std::cout << "Введите вес, к которому вы стремитесь (кг): ";
    newUser.targetWeight = getValidInt();
  } else {
    newUser.targetWeight = newUser.currentWeight;
  }

  saveUser(newUser);
  std::cout << "\nРегистрация успешно завершена!\n";

  return newUser;
}

void saveUser(const User& user) {
  std::string path = "users/" + std::to_string(user.id) + "/profile.txt";
  std::ofstream out(path);
  if (out) {
    out << user.id << "\n"
        << user.name << "\n"
        << static_cast<int>(user.goal) << "\n"
        << static_cast<int>(user.level) << "\n"
        << static_cast<int>(user.place) << "\n"
        << user.startWeight << "\n"
        << user.currentWeight << "\n"
        << user.targetWeight << "\n"
        << user.duty << "\n"
        << user.consecutiveWorse << "\n";
  }
}

// Эта функция читает данные из файла и преобразует те значения, которые там
// записаны, на те, которые понятны программе
User loadUser(int id) {
  std::string path = "users/" + std::to_string(id) + "/profile.txt";
  std::ifstream in(path);
  if (!in) {
    throw std::runtime_error("Пользователь с таким ID не найден!");
  }

  User user;
  int g, l, p;

  // id отдельно, т.к. дальше идёт строка имени
  in >> user.id;
  in.ignore(10000, '\n');

  std::getline(in, user.name);  // читаем имя

  in >> g >> l >> p >> user.startWeight >> user.currentWeight >>
      user.targetWeight >> user.duty >> user.consecutiveWorse;

  user.goal = static_cast<Goal>(g);
  user.level = static_cast<Level>(l);
  user.place = static_cast<Place>(p);

  return user;
}

std::vector<ExerciseTemplate> loadUserPlan(int userId) {
  std::vector<ExerciseTemplate> exercises;
  std::string path = "users/" + std::to_string(userId) + "/main_plan.csv";
  std::ifstream in(path);

  if (!in) {
    throw std::runtime_error("Не удалось открыть файл плана!");
  }

  std::string line;
  bool firstLine = true;

  while (std::getline(in, line)) {
    if (line.empty()) continue;
    if (firstLine) {
      firstLine = false;
      continue;
    }

    std::stringstream ss(line);
    std::string item;
    std::vector<std::string> parts;

    while (std::getline(ss, item, ';')) {
      parts.push_back(item);
    }

    // ТОТ САМЫЙ ФИКС:
    if (!line.empty() && line.back() == ';') {
      parts.push_back("");
    }

    if (parts.size() >= 6) {
      ExerciseTemplate ex;
      ex.type = parts[0];
      ex.name = parts[1];
      ex.sets = std::stoi(parts[2]);
      ex.reps = parts[3];
      ex.cargoWeight = std::stod(parts[4]);
      ex.notes = parts[5];

      exercises.push_back(ex);
    }
  }
  return exercises;
}