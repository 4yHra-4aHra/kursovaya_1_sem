// Этот модуль специально для того, чтобы при выводе или вводе чего-то на
// русском на языке, не было проблем с кодировкой UTF-8
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

// Здесь загружаются собственные модули
#include "models.h"
#include "user.h"
#include "workout.h"

namespace fs = std::filesystem;

// Эта функция как раз для того, чтобы не было проблем с кодировкой UTF-8
int utf8_length(const std::string& str) {
  int len = 0;
  for (char c : str) {
    if ((c & 0xc0) != 0x80) len++;  // Считаем только первые байты символов
  }
  return len;
}

std::string formatWeight(double w) {
  std::ostringstream oss;
  oss << std::fixed << std::setprecision(1) << w;
  std::string s = oss.str();
  if (s.length() > 2 && s.substr(s.length() - 2) == ".0") {
    s = s.substr(0, s.length() - 2);
  }
  return s;
}

// Эта функция для того, чтобы таблица выводилась красиво и никуда не уезжала
std::string padRight(const std::string& str, int width) {
  int len = utf8_length(str);
  if (len >= width) {
    std::string result;
    int current_len = 0;
    for (char c : str) {
      if ((c & 0xc0) != 0x80) {
        if (current_len >= width - 3) break;
        current_len++;
      }
      result += c;
    }
    // Это для графа с заметками
    return result + "... ";
  }
  return str + std::string(width - len, ' ');
}

int main() {
  // Эти строчки для того, чтобы при выводе и вводе данных они записывались без
  // проблем
  SetConsoleOutputCP(CP_UTF8);
  SetConsoleCP(CP_UTF8);

  // А здесь начинается работа с пользователем
  try {
    auto plans = loadPlans("plans.csv");

    std::cout << "Добро пожаловать в Журнал тренировок!\n";

    // Это для того чтобы пользователь вводил значения до тех пор, пока они не
    // станут равны либо 1, либо 2
    int authChoice = -1;

    while (authChoice != 1 && authChoice != 2) {
      std::cout << "1. У меня уже есть аккаунт (Вход)\n";
      std::cout << "2. Я здесь впервые (Регистрация)\n";
      std::cout << "Выбор: ";

      // Эта функция для того, чтобы пользователь вводил значения до пор, пока
      // они не будут числом
      authChoice = getValidInt();

      if (authChoice != 1 && authChoice != 2) {
        std::cout << "ОШИБКА: Пожалуйста, введите 1 или 2!\n";
      }
    }

    User currentUser;

    if (authChoice == 2) {
      // Это в том случае, если пользователь захочет зарегистрироваться
      currentUser = createNewUser(plans);
    } else if (authChoice == 1) {
      // Это для самого 1 пользователя
      if (getNextUserId() == 1) {
        std::cout << "\nОШИБКА: В системе еще нет ни одного "
                     "зарегистрированного пользователя!\n";
        std::cout << "Пожалуйста, перезапустите программу и выберите пункт 2 "
                     "(Регистрация).\n";
        // Это для того, чтобы консоль не закрылась сразу, а только после того,
        // как пользователь нажмет на enter
        std::cout << "\nНажмите Enter, чтобы выйти...";
        std::cin.ignore();
        std::cin.get();
        return 0;
      }

      // Следующие строчки кода для того, чтобы программа не заканчивала работу
      // при ошибке пользователя, если он выберет, что он уже регистрировался в
      // приложении
      bool loginSuccess = false;

      while (!loginSuccess) {
        try {
          std::cout << "Введите ваш ID: ";
          int id;
          std::cin >> id;

          if (std::cin.fail()) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            throw std::runtime_error(
                "Ошибка: ID должен состоять только из цифр!");
          }

          currentUser = loadUser(id);

          loginSuccess = true;
          std::cout << "С возвращением, " << currentUser.name
                    << "! Ваш ID: " << currentUser.id << "\n";

        } catch (const std::exception& e) {
          std::cout << "\nОШИБКА: " << e.what() << "\n";
          std::cout << "Пожалуйста, попробуйте еще раз.\n\n";
        }
      }
    } else {
      std::cout << "Неверный выбор.\n";
      return 1;
    }

    // МЕНЮ ПОЛЬЗОВАТЕЛЯ
    bool running = true;
    while (running) {
      std::cout << "\n--- ГЛАВНОЕ МЕНЮ ---\n";
      std::cout << "1. Посмотреть мой план тренировок\n";
      std::cout << "2. Записать прошедшую тренировку\n";
      std::cout << "3. Добавить упражнение в мой план\n";
      std::cout << "4. Посмотреть прошлые тренировки\n";
      std::cout << "0. Выход\n";
      std::cout << "Выбор: ";

      int menuChoice = getValidInt();

      switch (menuChoice) {
        // Если пользователь выбрал "1", выводится красивая таблица его плана,
        // если он есть
        case 1: {
          std::cout << "\nЗагрузка вашего плана...\n";
          auto myExercises = loadUserPlan(currentUser.id);

          if (myExercises.empty()) {
            std::cout << "Ваш план пока пуст. Добавьте упражнения!\n";
          } else {
            std::cout << "\n--- ПЛАН ТРЕНИРОВОК ДЛЯ " << currentUser.name
                      << " ---\n";
            std::cout << "-----------------------------------------------------"
                         "--------------------------------\n";

            std::cout << padRight("№", 3) << "| " << padRight("Тип", 10) << "| "
                      << padRight("Название", 20) << "| "
                      << padRight("Подх.", 6) << "| " << padRight("Повтор.", 10)
                      << "| " << padRight("Вес (кг)", 10) << "| "
                      << "Заметки\n";
            std::cout << "-----------------------------------------------------"
                         "--------------------------------\n";

            for (size_t i = 0; i < myExercises.size(); ++i) {
              const auto& ex = myExercises[i];

              std::cout << padRight(std::to_string(i + 1), 3) << "| "
                        << padRight(ex.type, 10) << "| "
                        << padRight(ex.name, 20) << "| "
                        << padRight(std::to_string(ex.sets), 6) << "| "
                        << padRight(ex.reps, 10) << "| "
                        << padRight(formatWeight(ex.cargoWeight), 10) << "| "
                        << padRight(ex.notes, 45) << "\n";
            }
            std::cout << "-----------------------------------------------------"
                         "--------------------------------\n";
          }

          // Здесь выводится начальный вес и цель пользователя
          std::cout << "\n--- ВАШИ ЦЕЛЕВЫЕ ПОКАЗАТЕЛИ ---\n";
          std::cout << "Начальный вес: " << currentUser.startWeight << " кг\n";
          std::cout << "Текущий вес:   " << currentUser.currentWeight
                    << " кг\n";

          if (currentUser.goal == Goal::WeightLoss ||
              currentUser.goal == Goal::MuscleGain) {
            std::cout << "Целевой вес:   " << currentUser.targetWeight
                      << " кг\n";
          } else {
            std::cout << "Цель:          Поддержание формы\n";
          }
          std::cout << "--------------------------------\n\n";

          // Это для того, чтобы пользователь мог полностью посмотреть
          // какое-то упражнение
          std::cout << "\nВведите номер упражнения, чтобы прочитать заметки "
                       "полностью (или 0 для выхода в меню): ";
          int viewChoice = getValidInt();

          if (viewChoice > 0 && viewChoice <= myExercises.size()) {
            const auto& selected = myExercises[viewChoice - 1];
            std::cout << "\n=== ПОДРОБНАЯ ИНФОРМАЦИЯ ===\n";
            std::cout << "Упражнение: " << selected.name << "\n";
            std::cout << "Тип: " << selected.type << "\n";
            std::cout << "Подходы: " << selected.sets << "\n";
            std::cout << "Повторения: " << selected.reps << "\n";
            std::cout << "Заметки: "
                      << (selected.notes.empty() ? "(нет заметок)"
                                                 : selected.notes)
                      << "\n";
            std::cout << "=============================\n";
          } else if (viewChoice != 0) {
            std::cout << "Неверный номер упражнения.\n";
          }
          break;
        }
          // Если он выберет "2", то выводится вот это
        case 2: {
          std::cout << "\n--- ЗАПИСЬ ТРЕНИРОВКИ ---\n";
          Workout currentWorkout;
          bool workoutConfirmed = false;

          while (!workoutConfirmed) {
            currentWorkout.exercises.clear();

            bool validDate = false;
            while (!validDate) {
              std::cout
                  << "Введите дату тренировки (ДД:ММ:ГГГГ) или 0 для отмены: ";
              std::getline(std::cin, currentWorkout.date);
              if (currentWorkout.date == "0") {
                std::cout << "Запись тренировки отменена.\n";
                break;
              }
              if (isValidDate(currentWorkout.date)) {
                validDate = true;
              } else {
                std::cout << "ОШИБКА: Неверный формат. Попробуйте снова "
                             "(например, 25:10:2023).\n";
              }
            }
            if (currentWorkout.date == "0") break;
            std::cout << "Ваш текущий вес сегодня (кг) или 0 для отмены: ";
            currentWorkout.bodyWeight = getValidDouble();
            currentUser.currentWeight = currentWorkout.bodyWeight;
            if (currentWorkout.bodyWeight == 0) {
              std::cout << "Запись тренировки отменена.\n";
              break;
            }
            currentUser.currentWeight = currentWorkout.bodyWeight;

            int exCount = 0;
            while (exCount <= 0) {
              std::cout << "Сколько упражнений вы сделали сегодня? (или 0 для "
                           "отмены): ";
              exCount = getValidInt();
              if (exCount == 0) break;
              if (exCount < 0)
                std::cout
                    << "ОШИБКА: Количество не может быть отрицательным.\n";
            }
            if (exCount == 0) break;

            auto recentWorkouts = loadLastWorkouts(currentUser.id, 10);
            auto mainPlan = loadUserPlan(currentUser.id);

            for (int i = 0; i < exCount; ++i) {
              WorkoutExercise ex;
              ex.number = i + 1;
              ex.bodyWeight = currentWorkout.bodyWeight;

              std::cout << "\n-- Упражнение " << ex.number << " --\n";

              bool validType = false;
              while (!validType) {
                std::cout << "Тип (Силовая/Кардио) или 0 для отмены: ";
                std::getline(std::cin, ex.type);
                if (ex.type == "0") break;

                if (!ex.type.empty()) {
                  ex.type[0] = std::toupper(ex.type[0]);
                  for (size_t k = 1; k < ex.type.size(); ++k)
                    ex.type[k] = std::tolower(ex.type[k]);
                }

                if (ex.type == "Силовая" || ex.type == "Кардио") {
                  validType = true;
                } else {
                  std::cout << "ОШИБКА: Введите 'Силовая' или 'Кардио'.\n";
                }
              }
              if (ex.type == "0") {
                exCount = 0;
                break;
              }

              while (true) {
                std::cout << "Название упражнения или 0 для отмены: ";
                std::getline(std::cin, ex.name);
                if (ex.name == "0") {
                  exCount = 0;
                  break;
                }
                if (!ex.name.empty()) break;
                std::cout << "ОШИБКА: Название не может быть пустым.\n";
              }
              if (exCount == 0) break;

              while (true) {
                std::cout << "Подходы: ";
                ex.sets = getValidInt();
                if (ex.sets > 0) break;
                std::cout << "ОШИБКА: Подходов должно быть хотя бы 1.\n";
              }

              while (true) {
                std::cout << "Повторения (например, 12 или 30 сек): ";
                std::getline(std::cin, ex.reps);
                if (!ex.reps.empty()) break;
                std::cout << "ОШИБКА: Повторения не могут быть пустыми.\n";
              }

              std::cout << "Вес груза в кг (0, если без веса): ";
              ex.cargoWeight = getValidDouble();

              std::cout << "Заметки (Enter, чтобы пропустить): ";
              std::getline(std::cin, ex.notes);

              // --- ЛОГИКА СРАВНЕНИЯ ---
              auto cmp = compareWithPrevious(ex, recentWorkouts, mainPlan);

              if (cmp.category == ResultCategory::FirstTime) {
                std::cout << "\nВы уверены, что это именно то название "
                             "упражнения? (1-Да, 0-Нет): ";
                int sure = getValidInt();
                if (sure == 0) {
                  --i;
                  continue;
                }
              } else {
                if (cmp.isAnomaly) {
                  std::cout << "\nВНИМАНИЕ: Результат отличается от прошлого в "
                               "3 раза! Опечатка? (1-Нет, 0-Да, переделать): ";
                  int confirm = getValidInt();
                  if (confirm == 0) {
                    --i;
                    continue;
                  }
                }
                printComparisonMessage(cmp);
                updateDutyAfterComparison(currentUser, cmp);
              }

              currentWorkout.exercises.push_back(ex);
            }

            if (exCount == 0) break;

            std::cout << "\n--- ПРОВЕРЬТЕ ВАШУ ТРЕНИРОВКУ ---\n";
            std::cout << "Дата: " << currentWorkout.date
                      << " | Вес: " << currentWorkout.bodyWeight << " кг\n";
            for (const auto& e : currentWorkout.exercises) {
              std::cout << e.number << ". " << e.type << " | " << e.name
                        << " | " << e.sets << "x" << e.reps
                        << " | Груз: " << e.cargoWeight << " кг\n";
            }
            std::cout << "---------------------------------\n";
            std::cout << "1. Всё верно, сохранить\n";
            std::cout << "2. Отменить и ввести заново\n";
            std::cout << "3. Выйти в меню без сохранения\n";
            std::cout << "Выбор: ";
            int confirmChoice = getValidInt();

            if (confirmChoice == 1) {
              workoutConfirmed = true;

              saveWorkout(currentUser.id, currentWorkout);
              saveUser(currentUser);
              std::cout << "\nТренировка успешно сохранена!\n";

              bool goalAchieved = false;

              if (currentUser.goal == Goal::WeightLoss ||
                  currentUser.goal == Goal::MuscleGain) {
                // Для худеющих и набирающих массу
                if (std::abs(currentUser.currentWeight -
                             currentUser.targetWeight) <= 1.0) {
                  goalAchieved = true;
                }
              } else if (currentUser.goal == Goal::Fit) {
                std::ifstream historyFile("users/" +
                                          std::to_string(currentUser.id) +
                                          "/workouts.csv");
                std::string tempLine;
                int workoutDatesCount = 0;
                std::string lastDate = "";

                while (std::getline(historyFile, tempLine)) {
                  if (tempLine.empty() || tempLine.rfind("date;", 0) == 0)
                    continue;
                  std::string currentDate =
                      tempLine.substr(0, 10);  // Берем ДД:ММ:ГГГГ
                  if (currentDate != lastDate) {
                    workoutDatesCount++;
                    lastDate = currentDate;
                  }
                }

                if (workoutDatesCount > 0 && workoutDatesCount % 5 == 0) {
                  goalAchieved = true;
                }
              }

              if (goalAchieved) {
                std::cout << "\nВы наша гордость, " << currentUser.name
                          << ", мы поздравляем вас с потрясающим результатом и "
                             "успешным прохождением комплекса тренировок!!!\n";
                std::cout << "Надеюсь, вам понравилось наше приложение!!! "
                             "Удачи вам!!!\n\n";

                std::cout << "1. Желаете ли вы продолжить тренировку?\n";
                std::cout << "2. Желаете ли вы удалить полностью свои данные "
                             "из нашего приложения?\n";
                std::cout << "3. Желаете оставить основную таблицу упражнений, "
                             "начальный и достигнутый вес?\n";
                std::cout << "Выбор: ";
                int goalChoice = getValidInt();

                if (goalChoice == 1) {
                  std::cout << "Введите ваш новый целевой вес (кг): ";
                  currentUser.targetWeight = getValidDouble();
                  currentUser.duty = 0;
                  currentUser.consecutiveWorse = 0;
                  saveUser(currentUser);
                  std::cout << "Новая цель установлена! Продолжаем работу.\n";
                } else if (goalChoice == 2) {
                  fs::remove_all("users/" + std::to_string(currentUser.id));
                  std::cout << "Все данные удалены. До свидания!\n";
                  return 0;
                } else if (goalChoice == 3) {
                  fs::remove("users/" + std::to_string(currentUser.id) +
                             "/workouts.csv");
                  std::cout << "История тренировок удалена. Ваш план и веса "
                               "сохранены.\n";
                }

                break;
              }

              if (currentUser.duty >= 4 && currentUser.duty <= 9) {
                std::cout << "\nУважаемый(ая) " << currentUser.name
                          << ", ваша активность совсем пропала. Если вам не "
                             "важен ваш результат, мы удалим все ваши данные "
                             "из нашего приложения.\n";
              } else if (currentUser.duty >= 10) {
                std::cout << "\nУважаемый(ая) " << currentUser.name
                          << ", надеюсь, что вам понравился свой результат и "
                             "это приложение, и вы посоветуете его своим "
                             "друзьям. Удачи вам!\n";
                fs::remove_all("users/" + std::to_string(currentUser.id));
                std::cout << "(Все ваши данные удалены с сервера)\n";
                return 0;
              }

            } else if (confirmChoice == 2) {
              std::cout << "Вводим заново...\n";
            } else {
              std::cout << "Тренировка не сохранена. Возврат в меню.\n";
              break;
            }
          }
          break;
        }
        // Если он выберет "3"
        case 3: {
          std::string type, name, reps, notes;
          int sets;

          // Пользователь может ввести 0, если поймет, что ошибся
          std::cout << "\nДобавление нового упражнения \n(введите 0 для отмены "
                       "на любом шаге):\n";

          std::cout << "Тип (Силовая/Кардио): ";
          std::cin >> type;

          // Делаем первую букву заглавной, остальные маленькими
          if (!type.empty()) {
            type[0] = std::toupper(type[0]);
            for (size_t k = 1; k < type.size(); ++k) {
              type[k] = std::tolower(type[k]);
            }
          }

          if (type == "0") {
            std::cout << "Отменено. Возврат в меню.\n";
            break;
          }

          std::cout << "Название: ";
          std::cin.ignore();
          std::getline(std::cin, name);
          if (name == "0") {
            std::cout << "Отменено. Возврат в меню.\n";
            break;
          }

          std::cout << "Подходы (введите 0 для отмены): ";
          sets = getValidInt();
          if (sets == 0) {
            std::cout << "Отменено. Возврат в меню.\n";
            break;
          }

          std::cout << "Повторения (например, 12 или 45 сек): ";
          std::getline(std::cin, reps);
          if (reps == "0") {
            std::cout << "Отменено. Возврат в меню.\n";
            break;
          }

          std::cout << "Заметки (до 8 слов): ";
          std::getline(std::cin, notes);
          if (notes == "0") {
            std::cout << "Отменено. Возврат в меню.\n";
            break;
          }

          // После заполнения этих полей, программа откроет файл и запишет это
          // упражнение в его папку
          std::ofstream outPlan(
              "users/" + std::to_string(currentUser.id) + "/main_plan.csv",
              std::ios::app);
          if (!outPlan) {
            std::cout << "Ошибка открытия файла!\n";
            break;
          }

          double cargo = 0.0;
          if (type == "Силовая") {
            std::cout << "Вес снаряда в кг (0 — если без снаряда): ";
            cargo = getValidDouble();
          }

          outPlan << type << ";" << name << ";" << sets << ";" << reps << ";"
                  << cargo << ";" << notes << "\n";

          std::cout << "Упражнение добавлено в план!\n";
          break;
        }
        // Если пользователь выбрал "4", выводим историю тренировок
        case 4: {
          std::cout << "\n--- ИСТОРИЯ ВАШИХ ТРЕНИРОВОК ---\n";

          std::cout << "Текущий уровень задолженности (duty): "
                    << currentUser.duty << "\n";

          // Немного разнообразим вывод в зависимости от уровня долга
          if (currentUser.duty == 0) {
            std::cout << "Отличная работа! У вас нет задолженностей.\n";
          } else if (currentUser.duty >= 4 && currentUser.duty <= 9) {
            std::cout << "ВНИМАНИЕ: Ваша активность снизилась. Постарайтесь не "
                         "пропускать тренировки!\n";
          } else if (currentUser.duty >= 10) {
            std::cout
                << "КРИТИЧЕСКИЙ УРОВЕНЬ: Ваш профиль может быть удален!\n";
          }
          std::cout << "\n";

          // Загружаем все тренировки (ставим лимит 1000, чтобы наверняка
          // захватить всё)
          auto history = loadLastWorkouts(currentUser.id, 1000);

          if (history.empty()) {
            std::cout << "У вас пока нет записанных тренировок. Самое время "
                         "начать!\n";
            break;
          }

          std::reverse(history.begin(), history.end());

          std::cout
              << "-------------------------------------------------------"
                 "------------------------------------------------------\n";
          std::cout << padRight("Дата", 12) << "| " << padRight("Вес тела", 9)
                    << "| " << padRight("№", 3) << "| " << padRight("Тип", 10)
                    << "| " << padRight("Название", 18) << "| "
                    << padRight("Подх.", 7) << "| " << padRight("Повтор", 10)
                    << "| " << padRight("Вес (кг)", 10) << "| "
                    << "Заметки\n";
          std::cout
              << "-------------------------------------------------------"
                 "------------------------------------------------------\n";

          std::string lastDate = "";
          for (const auto& workout : history) {
            std::string dateStr =
                (workout.date != lastDate) ? workout.date : "";

            // Формируем строку с весом тела (только для первой строки этого
            // дня)
            std::string bodyWeightStr = (workout.date != lastDate)
                                            ? formatWeight(workout.bodyWeight)
                                            : "";

            if (workout.date != lastDate) {
              lastDate = workout.date;
            }

            for (const auto& ex : workout.exercises) {
              std::cout << padRight(dateStr, 12) << "| "
                        << padRight(bodyWeightStr, 9) << "| "
                        << padRight(std::to_string(ex.number), 3) << "| "
                        << padRight(ex.type, 10) << "| "
                        << padRight(ex.name, 18) << "| "
                        << padRight(std::to_string(ex.sets), 7) << "| "
                        << padRight(ex.reps, 10) << "| "
                        << padRight(formatWeight(ex.cargoWeight), 10) << "| "
                        << padRight(ex.notes, 20) << "\n";
              dateStr = "";
              bodyWeightStr = "";
            }
            std::cout
                << "-----------------------------------------------------"
                   "--------------------------------------------------------\n";
          }
          break;
        }

        // Если "0", то программа просто выйдет из цикла while
        case 0:
          running = false;
          break;
        default:
          std::cout << "Неверный пункт меню.\n";
      }
    }
  }
  // Это выводится в том случае, если пользователь введет что-то неверное
  catch (const std::exception& e) {
    std::cout << "Критическая ошибка: " << e.what() << "\n";
  }

  // Это для того, чтобы программа закрывалась не сразу
  std::cout << "\nНажмите Enter, чтобы выйти...";
  std::cin.ignore();
  std::cin.get();
  return 0;
}
