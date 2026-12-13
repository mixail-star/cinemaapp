#include <iostream>
#include <crow.h>
#include <crow/middlewares/cookie_parser.h>
#include <cpr/cpr.h>
#include <vector>
#include <string>
#include "scripts/authorization.h"
#include "scripts/databaseManager.h"
#include "scripts/workTMDB.h"
#include "scripts/GradeClass.h"

using namespace std;

int main()
{
    crow::App<crow::CookieParser> app;

    string TMDB_API = getApiKey("API_Key_TMDB");
    


    initDatabase(getApiKey("DB_URL"));

    auto authBP = createAuthBlueprint(app);
    app.register_blueprint(authBP);

    CROW_ROUTE(app, "/api/films").methods(crow::HTTPMethod::GET)([&](const crow::request &req)
{       
        const char *query = req.url_params.get("query");
        crow::json::wvalue JSONfilms;
        
        if (query)
        {
            
            JSONfilms = getJsonForSeach(TMDB_API, query);
        }
        else
        {
            JSONfilms = getJsonWithFilms(TMDB_API);
        }

        crow::response res(JSONfilms.dump());
            res.set_header("Content-Type", "application/json; charset=utf-8");
            return res;
        });


    CROW_ROUTE(app, "/").methods(crow::HTTPMethod::GET)([&](const crow::request &req)
                                                        {


        //cout << "start" << endl;

        auto page = crow::mustache::load("main.html");

        auto ctxCookie = app.get_context<crow::CookieParser>(req);
        auto token = ctxCookie.get_cookie("sessionToken");

        //cout << "start 2 " << token << endl;
        string login = getUserForToken(token);
      //  cout << "3^ " << login << endl;
        crow::mustache::context ctx;
        if (login != "-1")
        {
            ctx["isAuth"] = true;
            ctx["login"] = login;
        }
        else
        {
            ctx["isAuth"] = false;
        }

        if (login != "-1")
        {
            cout << "Статус авторизации: УСПЕШНО" << std::endl;
        }

        crow::response res(page.render(ctx));
        res.set_header("Content-Type", "text/html; charset=utf-8");

        return res; 
    });

    CROW_ROUTE(app, "/movie/<string>").methods(crow::HTTPMethod::GET)([&](const crow::request &req, string movieID)
                                                                      {
        auto page = crow::mustache::load("movie.html");

        crow::mustache::context ctx;

    
        string jsonString;
        jsonString = searchMovie(movieID, TMDB_API);
        if (jsonString == "-1") {
            return crow::response(502);
        }
        crow::json::wvalue jsonCrow = crow::json::load(jsonString);

        ctx["movie"] = jsonCrow.dump();
        
        auto &ctxCookie = app.get_context<crow::CookieParser>(req);
        string login = getUserForToken(ctxCookie.get_cookie("sessionToken"));
        ctx["isAuth"] = (login != "-1");

        crow::response res(page.render(ctx));
        return res; 
    });

    CROW_ROUTE(app, "/movie/postGrade").methods(crow::HTTPMethod::POST)([&](const crow::request& req) {
        auto data = crow::json::load(req.body);
        
        auto ctxCookie = app.get_context<crow::CookieParser>(req);
        auto token = ctxCookie.get_cookie("sessionToken");
        
        string login = getUserForToken(token);
        int idUser = getIdUser(login);

        int idFilms = data["idFilm"].i();
        int Grade = data["gradeInt"].i();
        string gradeText = data["gradeText"].s();


        bool isCreate = createGrade(idUser, idFilms, Grade, gradeText);

        if (isCreate)    
            return crow::response(200);
        else {
            return crow::response(400);
        }
    });

    CROW_ROUTE(app, "/movie/<int>/grade").methods(crow::HTTPMethod::GET)([](int movieID){
    

        crow::json::wvalue res = crow::json::wvalue::list(); 
        vector<GradeClass> grades = allGradeForMovie(movieID);
        
        for (size_t i = 0; i < grades.size(); ++i) {
            res[i]["login"] = grades[i].login;
            res[i]["Grade"] = grades[i].Grade;
            res[i]["GradeText"] = grades[i].GradeText;
        }

        
        return res;
    });

    // Получение постеров

    CROW_ROUTE(app, "/img/<string>/<string>")([](string size, string file) {
        if (size != "w500" && size != "w780") {
            return crow::response(400);
        }

        auto img = cpr::Get(
            cpr::Url{"https://image.tmdb.org/t/p/" + size + "/" + file},
            cpr::Timeout{10000}
        );

        if (img.status_code != 200) {
            return crow::response(img.status_code);
        }
        else {
            crow::response res(img.text);
            res.set_header("Content-Type", img.header["Content-Type"]);
            res.set_header("Cache-Control", "public, max-age=86400");

            return res;
        }
    });

    app.port(3000).multithreaded().run();
}
