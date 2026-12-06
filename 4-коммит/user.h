#pragma once

#include <string>
#include <vector>

#include "models.h"

// Эта функция возвращает пользователю новый id, который не повторяется с
// другими
int getNextUserId();

// Эта функция создает нового пользователя (Создаёт папку и добавляет в неё
// данные о пользователе)
User createNewUser(std::vector<PlanTemplate>& plans);

User loadUser(int id);

void saveUser(const User& user);

std::vector<ExerciseTemplate> loadUserPlan(int userId);

double getValidDouble();