#pragma once

#include <string>
#include <vector>

#include "models.h"
#include "user.h"

// Одно упражнение, фактически выполненное в тренировке
struct WorkoutExercise {
  int number;
  std::string type;  // Силовая / Кардио
  std::string name;
  int sets;
  std::string reps;
  double bodyWeight;   // вес тела на момент тренировки
  double cargoWeight;  // вес груза (0, если без груза)
  std::string notes;
};

struct Workout {
  std::string date;   // ДД:ММ:ГГГГ
  double bodyWeight;  // вес тела
  std::vector<WorkoutExercise> exercises;
};

enum class ResultCategory {
  FirstTime,
  Improved,
  EqualOrSlight,
  SlightWorse,
  CriticalWorse
};

struct ComparisonResult {
  bool hasPrevious = false;
  double currentVolume = 0;
  double previousVolume = 0;
  double percentDiff = 0;
  ResultCategory category = ResultCategory::FirstTime;
  const WorkoutExercise* previousEx = nullptr;
  bool isAnomaly = false;
};

double parseRepsValue(const std::string& reps, bool& isTime);
double exerciseVolume(const WorkoutExercise& ex);

ResultCategory classifyResult(double percentDiff);
ComparisonResult compareWithPrevious(
    const WorkoutExercise& current, const std::vector<Workout>& recentWorkouts,
    const std::vector<ExerciseTemplate>& mainPlan);

void updateDutyAfterComparison(User& user, const ComparisonResult& res);
void printComparisonMessage(const ComparisonResult& res);

void saveWorkout(int userId, const Workout& w);
std::vector<Workout> loadLastWorkouts(int userId, int count);
void addExerciseToMainPlan(int userId, const WorkoutExercise& ex);
bool isValidDate(const std::string& date);
