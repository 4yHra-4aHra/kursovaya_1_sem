#include "workout.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

bool isValidDate(const std::string& date) {
  if (date.length() != 10 || date[2] != ':' || date[5] != ':') return false;
  try {
    int d = std::stoi(date.substr(0, 2));
    int m = std::stoi(date.substr(3, 2));
    int y = std::stoi(date.substr(6, 4));
    if (m < 1 || m > 12 || d < 1 || d > 31) return false;
    return true;
  } catch (...) {
    return false;
  }
}

void saveWorkout(int userId, const Workout& w) {
  std::string path = "users/" + std::to_string(userId) + "/workouts.csv";
  bool isEmpty = !fs::exists(path);

  std::ofstream out(path, std::ios::app);
  if (!out) return;

  if (isEmpty) {
    out << "date;bodyWeight;num;type;name;sets;reps;cargo;notes\n";
  }

  for (const auto& ex : w.exercises) {
    out << w.date << ";" << w.bodyWeight << ";" << ex.number << ";" << ex.type
        << ";" << ex.name << ";" << ex.sets << ";" << ex.reps << ";"
        << ex.cargoWeight << ";" << ex.notes << "\n";
  }
}

std::vector<Workout> loadLastWorkouts(int userId, int count) {
  std::string path = "users/" + std::to_string(userId) + "/workouts.csv";
  std::ifstream in(path);
  std::vector<Workout> allWorkouts;

  if (!in) return allWorkouts;  // Если файла нет - тренировок еще не было

  std::string line;
  bool firstLine = true;

  while (std::getline(in, line)) {
    if (line.empty()) continue;
    if (firstLine) {
      firstLine = false;
      continue;
    }  // Пропускаем заголовок

    std::stringstream ss(line);
    std::string dateStr, bwStr, numStr, type, name, setsStr, reps, cargoStr,
        notes;

    std::getline(ss, dateStr, ';');
    std::getline(ss, bwStr, ';');
    std::getline(ss, numStr, ';');
    std::getline(ss, type, ';');
    std::getline(ss, name, ';');
    std::getline(ss, setsStr, ';');
    std::getline(ss, reps, ';');
    std::getline(ss, cargoStr, ';');
    std::getline(ss, notes, ';');

    if (dateStr.empty()) continue;

    try {
      WorkoutExercise ex;
      ex.number = std::stoi(numStr);
      ex.type = type;
      ex.name = name;
      ex.sets = std::stoi(setsStr);
      ex.reps = reps;
      ex.cargoWeight = std::stod(cargoStr);
      ex.bodyWeight = std::stod(bwStr);
      ex.notes = notes;

      // Если это новая дата - создаем новую тренировку
      if (allWorkouts.empty() || allWorkouts.back().date != dateStr) {
        Workout w;
        w.date = dateStr;
        w.bodyWeight = ex.bodyWeight;
        allWorkouts.push_back(w);
      }
      allWorkouts.back().exercises.push_back(ex);
    } catch (...) {
      continue;  // Пропускаем битые строки
    }
  }

  if (allWorkouts.size() > count) {
    return std::vector<Workout>(allWorkouts.end() - count, allWorkouts.end());
  }
  return allWorkouts;
}

double parseRepsValue(const std::string& reps, bool& isTime) {
  std::string numStr;
  for (size_t i = 0; i < reps.size(); ++i) {
    char c = reps[i];
    if (std::isdigit(static_cast<unsigned char>(c)) || c == '.' || c == ',') {
      numStr += (c == ',' ? '.' : c);
    } else if (!numStr.empty()) {
      break;  // Прекращаем поиск чисел, как только они закончились
    }
  }

  if (numStr.empty()) {
    throw std::runtime_error("Не удалось извлечь число из повторений: " + reps);
  }

  double value = std::stod(numStr);
  isTime = false;

  // Копируем строку и переводим её в нижний регистр для удобного поиска
  std::string lowerReps = reps;
  std::transform(lowerReps.begin(), lowerReps.end(), lowerReps.begin(),
                 [](unsigned char c) { return std::tolower(c); });

  if (lowerReps.find("сек") != std::string::npos) {
    isTime = true;
  } else if (lowerReps.find("мин") != std::string::npos) {
    isTime = true;
    value *= 60.0;  // переводим минуты в секунды
  } else if (lowerReps.find("ч") != std::string::npos) {
    // Ищем "ч", "час", "часа", "часов" - все они содержат букву "ч"
    isTime = true;
    value *= 3600.0;  // переводим часы в секунды
  }

  return value;
}

double exerciseVolume(const WorkoutExercise& ex) {
  bool isTime = false;
  double repsValue = parseRepsValue(ex.reps, isTime);
  double load = ex.bodyWeight + ex.cargoWeight;
  return ex.sets * repsValue * load;
}

ResultCategory classifyResult(double percentDiff) {
  if (percentDiff >= 5.0) return ResultCategory::Improved;
  if (percentDiff >= -2.0) return ResultCategory::EqualOrSlight;
  if (percentDiff >= -50.0) return ResultCategory::SlightWorse;
  return ResultCategory::CriticalWorse;
}

ComparisonResult compareWithPrevious(
    const WorkoutExercise& current, const std::vector<Workout>& recentWorkouts,
    const std::vector<ExerciseTemplate>& mainPlan) {
  ComparisonResult res;
  res.currentVolume = exerciseVolume(current);

  auto match = [](const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i)
      if (std::tolower((unsigned char)a[i]) !=
          std::tolower((unsigned char)b[i]))
        return false;
    return true;
  };

  for (auto it = recentWorkouts.rbegin(); it != recentWorkouts.rend(); ++it) {
    for (const auto& ex : it->exercises) {
      if (!match(ex.name, current.name)) continue;
      res.hasPrevious = true;
      res.previousEx = &ex;
      res.previousVolume = exerciseVolume(ex);
      res.percentDiff = res.previousVolume > 0
                            ? (res.currentVolume - res.previousVolume) /
                                  res.previousVolume * 100.0
                            : (res.currentVolume > 0 ? 100.0 : 0.0);

      // Защита от опечаток: если результат вырос более чем в 3 раза (+200%)
      // или упал почти до нуля (меньше -90%), это подозрительно.
      if (res.percentDiff > 200.0 || res.percentDiff < -90.0) {
        res.isAnomaly = true;
      }

      res.category = classifyResult(res.percentDiff);
      return res;
    }
  }

  for (const auto& tpl : mainPlan) {
    if (!match(tpl.name, current.name)) continue;

    WorkoutExercise ref;
    ref.type = tpl.type;
    ref.name = tpl.name;
    ref.sets = tpl.sets;
    ref.reps = tpl.reps;
    ref.bodyWeight = current.bodyWeight;
    ref.cargoWeight = tpl.cargoWeight;
    ref.notes = tpl.notes;

    res.hasPrevious = true;
    res.previousVolume = exerciseVolume(ref);
    res.percentDiff = res.previousVolume > 0
                          ? (res.currentVolume - res.previousVolume) /
                                res.previousVolume * 100.0
                          : (res.currentVolume > 0 ? 100.0 : 0.0);

    // Защита от опечаток: если результат вырос более чем в 3 раза (+200%)
    // или упал почти до нуля (меньше -90%), это подозрительно.
    if (res.percentDiff > 200.0 || res.percentDiff < -90.0) {
      res.isAnomaly = true;
    }

    res.category = classifyResult(res.percentDiff);
    return res;
  }

  return res;
}

void updateDutyAfterComparison(User& user, const ComparisonResult& res) {
  switch (res.category) {
    case ResultCategory::Improved:
    case ResultCategory::EqualOrSlight:
      user.duty = 0;
      // Если вы добавили consecutiveWorse в User:
      // user.consecutiveWorse = 0;
      break;
    case ResultCategory::SlightWorse:
      // user.consecutiveWorse++;
      // if (user.consecutiveWorse <= 2) user.duty += 1;
      // else user.duty += 3;
      user.duty += 1;  // Упрощенная логика для начала
      break;
    case ResultCategory::CriticalWorse:
      user.duty += 3;
      break;
    case ResultCategory::FirstTime:
      break;
  }
}

void printComparisonMessage(const ComparisonResult& res) {
  switch (res.category) {
    case ResultCategory::Improved:
      std::cout << "Вы превзошли свой предыдущий результат!!! Да вы растете "
                   "прямо на глазах!!!\n";
      break;
    case ResultCategory::EqualOrSlight:
      std::cout << "Вы молодец!!! Отлично справились!!!\n";
      break;
    case ResultCategory::SlightWorse:
      std::cout << "Результат хуже предыдущего, но все мы люди, ничего "
                   "страшного))) Хорошенько отдохните до следующей тренировки "
                   "и продолжите работу над собой!!!\n";
      break;
    case ResultCategory::CriticalWorse:
      std::cout << "Результат значительно хуже предыдущего. Соберитесь — и в "
                   "следующий раз обязательно получится!\n";
      break;
    case ResultCategory::FirstTime:
      break;
  }
}

void addExerciseToMainPlan(int userId, const WorkoutExercise& ex) {
  std::string path = "users/" + std::to_string(userId) + "/main_plan.csv";
  std::ofstream out(path, std::ios::app);
  if (out) {
    out << ex.type << ";" << ex.name << ";" << ex.sets << ";" << ex.reps << ";"
        << ex.cargoWeight << ";" << ex.notes << "\n";
  }
}