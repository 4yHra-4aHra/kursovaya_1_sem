#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

// Подключаем собственную библиотеку с моделями
#include "models.h"

// Добавляем собственные наименования функций и прописываем их логику
namespace {
// Эта функция убирает лишние пробелы из начала и конца строки
std::string trim(const std::string& s) {
  size_t begin = s.find_first_not_of(" \t\r\n");
  if (begin == std::string::npos) return "";
  size_t end = s.find_last_not_of(" \t\r\n");
  return s.substr(begin, end - begin + 1);
}

// Эта фукнция, как аналогия split из Python
std::vector<std::string> split(const std::string& s, char delim) {
  std::vector<std::string> result;
  std::string item;
  std::istringstream ss(s);
  while (std::getline(ss, item, delim)) {
    result.push_back(item);
  }
  if (!s.empty() && s.back() == delim) {
    result.push_back("");
  }
  return result;
}

// Эти функции для того, чтобы программа не выводила ошибку, когда читала бы
// файл (Так как в файле написаны вот такие столбцы, а программа понимает
// по-другому)
Goal parseGoal(const std::string& s) {
  if (s == "weight_loss") return Goal::WeightLoss;
  if (s == "muscle_gain") return Goal::MuscleGain;
  if (s == "fit") return Goal::Fit;
  throw std::runtime_error("Неизвестная цель: " + s);
}

Level parseLevel(const std::string& s) {
  if (s == "beginner") return Level::Beginner;
  if (s == "intermediate") return Level::Intermediate;
  if (s == "pro") return Level::Pro;
  throw std::runtime_error("Неизвестный уровень: " + s);
}

Place parsePlace(const std::string& s) {
  if (s == "home") return Place::Home;
  if (s == "gym") return Place::Gym;
  throw std::runtime_error("Неизвестное место: " + s);
}
}  // namespace

// Вот функция из файла models.h
// Она загружает файл с примерными планами и выводит вектор-массим, который
// состоит из пользовательских типов данных
std::vector<PlanTemplate> loadPlans(const std::string& filename) {
  // Открывает файл по наименованию
  std::ifstream in(filename);
  // Если он не открылся, то выводится ошибка, но программа не ломается
  if (!in) {
    throw std::runtime_error("Не удалось открыть файл " + filename);
  }

  // Создаются переменные для работы с файлом
  std::vector<PlanTemplate> plans;
  std::string line;
  bool firstLine = true;

  // Этот цикл будет работать до тех пор, пока в файле остались строки
  while (std::getline(in, line)) {
    // Если строка в плане пустая, до программа пропускает её
    if (line.empty()) continue;
    // Это для заголовочной строки
    if (firstLine && line.rfind("goal;", 0) == 0) {
      firstLine = false;
      continue;
    }
    firstLine = false;

    // Создаются массивы упражнений из плана
    auto parts = split(line, ';');
    if (parts.size() < 9) {  // Проверяем 9 колонок
      throw std::runtime_error("Некорректная строка в plans.csv: " + line);
    }

    // Эти строки кода читают эти массивы упражнений, убирают лишние пробелы
    // А эти 3 строчки еще и переводят непонятные для кода имена в те, которые
    // код легко может распознать
    Goal goal = parseGoal(trim(parts[0]));
    Level level = parseLevel(trim(parts[1]));
    Place place = parsePlace(trim(parts[2]));

    ExerciseTemplate ex;
    ex.type = trim(parts[3]);
    ex.name = trim(parts[4]);
    ex.sets = std::stoi(trim(parts[5]));
    ex.reps = trim(parts[6]);
    ex.cargoWeight = std::stod(trim(parts[7]));  // Вес груза
    ex.notes = trim(parts[8]);

    // Эти строчки кода очень важны. Они дают о себе знать, когда файл с планами
    // перемешан и там ничего не отсортировано
    auto it =
        // Эти строчки ищут план по всему вектор-массиву планов по специальному
        // условию, которое написано лямбда-функцией. Оно ищет в нём необходимые
        // данные из первых трёх столбцов (Цель, уровень и место тренировок)
        std::find_if(plans.begin(), plans.end(), [&](const PlanTemplate& p) {
          return p.goal == goal && p.level == level && p.place == place;
        });

    // Если предыдущие строки кода вернули конец файла, значит такого плана еще
    // не было создано и код сам создает этот массив для плана
    if (it == plans.end()) {
      plans.push_back(PlanTemplate{goal, level, place, {ex}});
    }
    // Если до этого план уже был создан, то программа просто добавляет это
    // упражнение в этот план
    else {
      it->exercises.push_back(ex);
    }  // И на выходе мы получаем отсортированный список
  }

  return plans;
}

// Эта функция ищет план тренировок именно под пользователя
const PlanTemplate* findPlan(const std::vector<PlanTemplate>& plans, Goal goal,
                             Level level, Place place) {
  for (const auto& p : plans) {
    if (p.goal == goal && p.level == level && p.place == place) {
      return &p;
    }
  }
  return nullptr;
}

// Эта фукнция выводит красивую таблицу упражнений
void printPlan(const PlanTemplate& plan) {
  std::cout << "\nВаш примерный план тренировок:\n";
  std::cout << "----------------------------------------\n";

  for (size_t i = 0; i < plan.exercises.size(); ++i) {
    const auto& ex = plan.exercises[i];
    std::cout << i + 1 << ". " << ex.type << " | " << ex.name << " | "
              << ex.sets << " x " << ex.reps;

    if (!ex.notes.empty()) {
      std::cout << " | " << ex.notes;
    }
    std::cout << "\n";
  }

  std::cout << "----------------------------------------\n";
}

// Эта функция сохраняет план в файл пользователя
void savePlanToFile(const PlanTemplate& plan, const std::string& filename) {
  std::ofstream out(filename);
  if (!out) {
    throw std::runtime_error("Не удалось создать файл плана " + filename);
  }

  out << "type;name;sets;reps;cargo;notes\n";  // Заголовок
  for (const auto& ex : plan.exercises) {
    out << ex.type << ";" << ex.name << ";" << ex.sets << ";" << ex.reps << ";"
        << ex.cargoWeight << ";" << ex.notes << "\n";
  }
}

// Следующие 3 функции для того, чтобы облегчить пользователю общение с
// программой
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
