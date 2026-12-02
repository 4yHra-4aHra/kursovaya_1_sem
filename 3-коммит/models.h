#pragma once

#include <string>
#include <vector>

// Перечисления
enum class Goal { WeightLoss, MuscleGain, Fit };
enum class Level { Beginner, Intermediate, Pro };
enum class Place { Home, Gym };

// Структуры данных
struct ExerciseTemplate {
  std::string type;
  std::string name;
  int sets;
  std::string reps;
  std::string notes;
};

struct PlanTemplate {
  Goal goal;
  Level level;
  Place place;
  std::vector<ExerciseTemplate> exercises;
};

// НОВОЕ: Структура пользователя
struct User {
  int id;
  Goal goal;
  Level level;
  Place place;
  double startWeight;
  double targetWeight;
  double currentWeight;
  int duty;  // Задолженность
};

// Объявления функций
std::vector<PlanTemplate> loadPlans(const std::string& filename);
const PlanTemplate* findPlan(const std::vector<PlanTemplate>& plans, Goal goal,
                             Level level, Place place);
void printPlan(const PlanTemplate& plan);
void savePlanToFile(const PlanTemplate& plan, const std::string& filename);

// Объявления функций выбора
Goal goalFromChoice(int c);
Level levelFromChoice(int c);
Place placeFromChoice(int c);
