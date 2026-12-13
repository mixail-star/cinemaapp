#pragma once

#include <crow.h>
#pragma once
#include "databaseManager.h"

#include <openssl/rand.h>
#include <stdexcept>

using namespace std;

#pragma region Шифрование
inline string generateSessionToken()
{
    unsigned char buf[32];
    if (RAND_bytes(buf, sizeof(buf)) != 1)
        throw std::runtime_error("RAND_bytes failed");

    static const char *hex = "0123456789abcdef";
    std::string out;
    out.reserve(64);
    for (unsigned char b : buf)
    {
        out += hex[b >> 4];
        out += hex[b & 0x0F];
    }
    return out;
}
#pragma endregion

int timeBeforeExit = 3600;

template <typename AppType>
crow::Blueprint createAuthBlueprint(AppType &app)
{
    crow::Blueprint authBP("auth", "static", "templates");

#pragma region register
    CROW_BP_ROUTE(authBP, "/register").methods(crow::HTTPMethod::GET)([]()
                                                                      {
        auto page = crow::mustache::load("register.html");
        crow::response res(page.render());
        res.set_header("Content-Type", "text/html; charset=utf-8");
        return res; });

    CROW_BP_ROUTE(authBP, "/register").methods(crow::HTTPMethod::POST)([&app](const crow::request &req)
                                                                       {
        auto data = crow::json::load(req.body);
        if (!data || !data.has("login") || data["login"].t() != crow::json::type::String
                  || !data.has("password") || data["password"].t() != crow::json::type::String) {
            crow::response res;
            res.code = 400;
            res.write("Вы передали не все параметры");
            res.set_header("Content-Type", "text/html; charset=utf-8");
            return res;
        }

        string login = data["login"].s();
        string password = data["password"].s();

        if (password.size() < 8) {
            return crow::response(422);
        }
        if (isUserThisLogin(login)) {
            return crow::response(409);
        }

        string generateToken = generateSessionToken();
        int userID = createUser(login, password); // пароль хешируется внутри createUser
        if (userID == -1) {
            return crow::response(500);
        }
        bool isCreate = createSession(generateToken, userID);
        if (!isCreate) {
            return crow::response(500);
        }

        auto& ctxCookie = app.template get_context<crow::CookieParser>(req);
        ctxCookie.set_cookie("sessionToken", generateToken)
            .path("/")
            .httponly()
            .max_age(timeBeforeExit);
        return crow::response(200); });
#pragma endregion

#pragma region login
    CROW_BP_ROUTE(authBP, "/login").methods(crow::HTTPMethod::GET)([]()
                                                                   {
        auto page = crow::mustache::load("login.html");
        crow::response res(page.render());
        res.set_header("Content-Type", "text/html; charset=utf-8");
        return res; });

    CROW_BP_ROUTE(authBP, "/login").methods(crow::HTTPMethod::POST)([&app](const crow::request &req)
                                                                    {
        auto data = crow::json::load(req.body);
        if (!data || !data.has("login") || data["login"].t() != crow::json::type::String
                  || !data.has("password") || data["password"].t() != crow::json::type::String) {
            crow::response res;
            res.code = 400;
            res.write("Вы передали не все параметры");
            res.set_header("Content-Type", "text/html; charset=utf-8");
            return res;
        }
        else {
            string login = data["login"].s();
            string password = data["password"].s();
            if (isAutharization(login, password)) {
                string generateToken = generateSessionToken();
                int userID = getIdUser(login);
                createSession(generateToken, userID);
                
                auto& ctxCookie = app.template get_context<crow::CookieParser>(req);

                ctxCookie.set_cookie("sessionToken", generateToken)
                    .path("/")
                    .httponly()
                    .max_age(timeBeforeExit);
                return crow::response(200);
            }   
            else {
                return crow::response(400);
            }
        } });

#pragma endregion

    CROW_BP_ROUTE(authBP, "/logout").methods(crow::HTTPMethod::POST)([&app](const crow::request &req)
                                                                     {

    auto& ctxCookie = app.template get_context<crow::CookieParser>(req);
    string token = ctxCookie.get_cookie("sessionToken");


    if (!token.empty()) {
            bool isDelete = deleteSession(token);
            if (isDelete) {
            ctxCookie.set_cookie("sessionToken", "")
                .path("/")
                .httponly()
                .max_age(0);

            return crow::response(200);
        }
    }
    return crow::response(400); });

    return authBP;
}
