// Это файл с названиями функций специально для компилятора
#pragma once

#include <string>
#include <vector>

// Создаем собственные классы для цели, уровня и места тренировок
enum class Goal { WeightLoss, MuscleGain, Fit };
enum class Level { Beginner, Intermediate, Pro };
enum class Place { Home, Gym };

// Создаем пользовательские типы данных
// Этот тип будет состоять из 4 строк и 1 числа
struct ExerciseTemplate {
  std::string type;
  std::string name;
  int sets;
  std::string reps;
  double cargoWeight = 0.0;
  std::string notes;
};

// Этот тип будет состоять 3 собственных классов и еще из вектор-массива
// упражнений
struct PlanTemplate {
  Goal goal;
  Level level;
  Place place;
  std::vector<ExerciseTemplate> exercises;
};

// Этот тип будет состоять из id пользователя, 3 собственных классов, затем
// начального, текущего и целевого веса. И последнее из переменной
// задолженностей (duty)
struct User {
  int id;
  std::string name;
  Goal goal;
  Level level;
  Place place;
  double startWeight;
  double targetWeight;
  double currentWeight;
  int duty;
  int consecutiveWorse = 0;
};

// Добавляем имена функций, чтобы компилятор знал, что они у нас есть
// Загружает файл с планами, читает его и выводит вектор-массив этого файла
std::vector<PlanTemplate> loadPlans(const std::string& filename);
// Ищет в этом массиве именно те упражнения, которые подходят под описания
const PlanTemplate* findPlan(const std::vector<PlanTemplate>& plans, Goal goal,
                             Level level, Place place);
// Выводит красивую таблицу упражнений
void printPlan(const PlanTemplate& plan);
// Сохраняет план в файл
void savePlanToFile(const PlanTemplate& plan, const std::string& filename);

// Эти 3 функции для того, чтобы пользователь мог общаться с кодом без
// затруднений
Goal goalFromChoice(int c);
Level levelFromChoice(int c);
Place placeFromChoice(int c);

// Эта функция для того, чтобы пользователь вводил значения до тех пор, пока не
// введет нормальное число
int getValidInt();
