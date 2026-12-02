#pragma once

#include <string>
#include <vector>

#include "models.h"

// Найти следующий свободный ID (если нет папок, вернет 1)
int getNextUserId();

// Создать нового пользователя, задать вопросы и сохранить данные
User createNewUser(std::vector<PlanTemplate>& plans);

// Загрузить существующего пользователя по ID
User loadUser(int id);

// Сохранить профиль пользователя (вес, цель и т.д.)
void saveUser(const User& user);

std::vector<ExerciseTemplate> loadUserPlan(int userId);
