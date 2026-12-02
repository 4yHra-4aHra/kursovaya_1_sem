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

// Объявления функций
std::vector<PlanTemplate> loadPlans(const std::string& filename);
const PlanTemplate* findPlan(const std::vector<PlanTemplate>& plans, Goal goal,
                             Level level, Place place);
void printPlan(const PlanTemplate& plan);
