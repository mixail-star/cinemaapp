#include <iostream>
#include <crow.h>


std::string getApiKey(std::string nameAPI);
crow::json::wvalue getJsonWithFilms(std::string API);
std::string searchMovie(std::string IDMovie, std::string API);
crow::json::wvalue getJsonForSeach(std::string API, std::string search);    