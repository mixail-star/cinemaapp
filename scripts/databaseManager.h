#pragma once
#include <pqxx/pqxx>
#include <string>
#include <vector>
#include "GradeClass.h"

bool initDatabase(const std::string& filename);
int createUser(std::string login, std::string password);
int getIdUser(std::string login);
std::string getUserForToken(std::string token);
bool isAutharization(std::string login, std::string password);
bool isUserThisLogin(std::string login);
bool createSession(std::string token, int userID);
bool deleteSession(std::string token);
bool createGrade(int idUser, int idFilms, int Grade, std::string gradeText);
std::vector<GradeClass> allGradeForMovie(int idMovie);