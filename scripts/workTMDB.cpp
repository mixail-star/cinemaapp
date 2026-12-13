#include <iostream>
#include <fstream>
#include <cpr/cpr.h>
#include <crow.h>

using namespace std;

string getApiKey(string nameAPI)
{
    ifstream envFile(".env");
    string line;

    if (!envFile.is_open())
    {
        cout << "Файл не открыт";
        return "";
    }

    while (getline(envFile, line))
    {
        size_t findRav = line.find("=");
        string key = line.substr(0, findRav);
        string value = line.substr(findRav + 1);
        if (key == nameAPI)
        {
            return value;
        }
    }

    return "";
}

crow::json::wvalue getJsonForSeach(string API, string search) {

    crow::json::wvalue allMovies = crow::json::wvalue::list();

    cout << "search: " << search << endl;
    if (search.empty()) {
        return allMovies;
    }

    int index = 0;

    cpr::Response response = cpr::Get(
        cpr::Url{"https://api.themoviedb.org/3/search/movie"},
        cpr::Parameters{
            {"api_key", API},
            {"query", search},
            {"page", "1"},
            {"language", "ru-RU"}
        },
        cpr::Timeout{std::chrono::seconds(7)}
    );
        if (response.status_code == 200) {
            crow::json::rvalue dataJson = crow::json::load(response.text);
            auto data = dataJson["results"];
            for (const auto& film : data) {
                allMovies[index++] = crow::json::wvalue(film);
            }
            return allMovies;
        }
        else
        {
            cout << "Ошибка HTTP: " << response.status_code << endl;
            cout << "Текст ошибки: " << response.error.message << endl;
            cout << "Ответ сервера (если есть): " << response.text << endl;
            return allMovies;
        }
}

crow::json::wvalue getJsonWithFilms(string API)
{
    crow::json::wvalue allMovies = crow::json::wvalue::list();
    int index = 0;

    for (int i = 1; i < 4; ++i)
    {
        cpr::Response response = cpr::Get(
            cpr::Url{"https://api.themoviedb.org/3/movie/popular"},
            cpr::Parameters{
                {"api_key", API},
                {"page", to_string(i)},
                {"language", "ru-RU"}
            },
            cpr::Bearer{API},
            cpr::Timeout{std::chrono::seconds(7)}
        );
        if (response.status_code == 200)
        {
            crow::json::rvalue dataJson = crow::json::load(response.text);
            auto data = dataJson["results"];
            for (auto film : data)
            {
                allMovies[index++] = crow::json::wvalue(film);
            }
        }
        else
        {
            cout << "Ошибка HTTP: " << response.status_code << endl;
            cout << "Текст ошибки: " << response.error.message << endl;
            cout << "Ответ сервера (если есть): " << response.text << endl;
        }
    }



    return allMovies;
}

string searchMovie(string IDMovie, string API)
{
    cpr::Response response = cpr::Get(
            cpr::Url{"https://api.themoviedb.org/3/movie/" + IDMovie},
            cpr::Parameters{
                {"api_key", API},
                {"language", "ru-RU"}
            },
            cpr::Bearer{API},
            cpr::Timeout{std::chrono::seconds(7)}
        );

    

    if (response.status_code == 200)
    {
        string movieInfo = response.text;

        return movieInfo;
    }
    else
    {
        return "-1";
    }
}
