#include "user.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace fs = std::filesystem;

int getNextUserId() {
  int id = 1;
  // Пока существует папка с таким ID, увеличиваем счетчик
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

  std::cout << "\nНужен ли вам примерный план тренировок?\n1 - Да, 2 - Нет:\n";
  int needPlan;
  std::cin >> needPlan;

  if (needPlan == 1) {
    // --- ВЕТКА: ПОЛЬЗОВАТЕЛЮ НУЖЕН ПЛАН ---
    int m = 0, g = 0, l = 0, p = 0;

    std::cout << "Ваш пол: 1 - мужской, 2 - женский:\n";
    std::cin >> m;

    std::cout
        << "Цель: 1 - снижение веса, 2 - набор массы, 3 - быть в форме:\n";
    std::cin >> g;

    if (m == 1) {
      std::cout << "Уровень (отжимания):\n1. < 10 (Новичок), 2. < 20 "
                   "(Продвинутый), 3. >= 20 (Профи)\n";
      std::cin >> l;
    } else if (m == 2) {
      std::cout << "Уровень (отжимания):\n1. < 5 (Новичок), 2. < 15 "
                   "(Продвинутый), 3. >= 15 (Профи)\n";
      std::cin >> l;
    } else {
      throw std::runtime_error("Неверный выбор пола!");
    }

    std::cout << "Место:\n1 - дом, 2 - зал:\n";
    std::cin >> p;

    // Используем наши функции для проверки ввода
    newUser.goal = goalFromChoice(g);
    newUser.level = levelFromChoice(l);
    newUser.place = placeFromChoice(p);

    // Ищем план и сохраняем его
    const PlanTemplate* plan =
        findPlan(plans, newUser.goal, newUser.level, newUser.place);
    if (plan) {
      savePlanToFile(*plan,
                     "users/" + std::to_string(newUser.id) + "/main_plan.csv");
      std::cout << "План сохранен в ваш личный файл!\n";
    } else {
      std::cout << "План для таких параметров не найден. Создан пустой план.\n";
      std::ofstream emptyPlan("users/" + std::to_string(newUser.id) +
                              "/main_plan.csv");
      emptyPlan << "type;name;sets;reps;notes\n";
    }
  } else {
    // --- ВЕТКА: ПОЛЬЗОВАТЕЛЮ НЕ НУЖЕН ПЛАН (Твой план говорит: запросить
    // упражнения вручную) ---
    std::cout << "Вы выбрали самостоятельное составление плана.\n";

    // Создаем пустой файл, куда пользователь будет добавлять упражнения
    std::ofstream outPlan("users/" + std::to_string(newUser.id) +
                          "/main_plan.csv");
    outPlan << "type;name;sets;reps;notes\n";  // Заголовок

    // По умолчанию ставим базовые значения, чтобы структура не была пустой
    newUser.goal = Goal::Fit;
    newUser.level = Level::Beginner;
    newUser.place = Place::Home;

    std::cout
        << "Пока что ваш план пуст. Вы сможете добавить упражнения позже.\n";
  }

  // --- ЗАПРОС ВЕСА (по плану курсовой) ---
  std::cout << "Введите ваш текущий вес (кг): ";
  std::cin >> newUser.currentWeight;
  newUser.startWeight = newUser.currentWeight;

  if (newUser.goal == Goal::WeightLoss || newUser.goal == Goal::MuscleGain) {
    std::cout << "Введите вес, к которому вы стремитесь (кг): ";
    std::cin >> newUser.targetWeight;
  } else {
    // Если цель "быть в форме", целевой вес равен текущему (по плану)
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
        << static_cast<int>(user.goal) << "\n"
        << static_cast<int>(user.level) << "\n"
        << static_cast<int>(user.place) << "\n"
        << user.startWeight << "\n"
        << user.currentWeight << "\n"
        << user.targetWeight << "\n"
        << user.duty << "\n";
  }
}

User loadUser(int id) {
  std::string path = "users/" + std::to_string(id) + "/profile.txt";
  std::ifstream in(path);
  if (!in) {
    throw std::runtime_error("Пользователь с таким ID не найден!");
  }

  User user;
  int g, l, p;
  in >> user.id >> g >> l >> p >> user.startWeight >> user.currentWeight >>
      user.targetWeight >> user.duty;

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
      continue;  // Пропускаем заголовок "type;name;sets;reps;notes"
    }

    // Разбиваем строку по точке с запятой
    std::stringstream ss(line);
    std::string item;
    std::vector<std::string> parts;
    while (std::getline(ss, item, ';')) {
      parts.push_back(item);
    }

    if (parts.size() >= 4) {
      ExerciseTemplate ex;
      ex.type = parts[0];
      ex.name = parts[1];
      ex.sets = std::stoi(parts[2]);
      ex.reps = parts[3];

      // Если заметка есть (размер 5), берем её. Если нет — оставляем пустой.
      if (parts.size() >= 5) {
        ex.notes = parts[4];
      } else {
        ex.notes = "";
      }

      exercises.push_back(ex);
    }
  }
  return exercises;
}
