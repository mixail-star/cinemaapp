#include <iostream>
#include "databaseManager.h"
#include <string>
#include <vector>
#include "GradeClass.h"
#include "passwordHash.h"
#include "queries.h"

using namespace std;

static string connectionString;

bool initDatabase(const string &filename)
{
    try
    {
        connectionString = filename;
        pqxx::connection conn(connectionString);
    }
    catch (const exception &e)
    {
        cout << "Ошибка подключения: " << e.what() << endl;
        return false;
    }

    cout << "База данных успешно открыта!" << endl;
    return true;
}

int getIdUser(string login)
{
    int userID = -1;
    try
    {
        pqxx::connection conn(connectionString);
        pqxx::work tx(conn);
        pqxx::result r = tx.exec_params(queries::GET_USER_ID, login);
        if (!r.empty())
        {
            userID = r[0][0].as<int>();
        }
    }
    catch (const exception &e)
    {
        cout << "Error: " << e.what() << endl;
    }
    return userID;
}

string getUserForToken(string token)
{
    string login = "-1";
    try
    {
        pqxx::connection conn(connectionString);
        pqxx::work tx(conn);
        pqxx::result r = tx.exec_params(queries::GET_LOGIN_BY_TOKEN, token);
        if (!r.empty())
        {
            login = r[0][0].as<string>();
        }
    }
    catch (const exception &e)
    {
        cout << "Error: " << e.what() << endl;
    }

    return login;
}

int createUser(string login, string password)
{
    int userID = -1;

    string hashedPassword;
    try
    {
        hashedPassword = passwordHash::hashPassword(password);
    }
    catch (...)
    {
        return -1;
    }

    try
    {
        pqxx::connection conn(connectionString);
        pqxx::work tx(conn);
        pqxx::result r = tx.exec_params(queries::CREATE_USER, login, hashedPassword);
        tx.commit();
        userID = r[0][0].as<int>();
    }
    catch (const exception &e)
    {
        cout << "Error: " << e.what() << endl;
    }

    return userID;
}

bool isAutharization(string login, string password)
{
    bool result = false;
    try
    {
        pqxx::connection conn(connectionString);
        pqxx::work tx(conn);
        pqxx::result r = tx.exec_params(queries::GET_PASSWORD_HASH, login);
        if (!r.empty())
        {
            string passwordInBD = r[0][0].is_null() ? "" : r[0][0].as<string>();
            result = passwordHash::verifyPassword(password, passwordInBD);
        }
    }
    catch (const exception &e)
    {
        cout << "Error: " << e.what() << endl;
    }
    return result;
}

bool isUserThisLogin(string login)
{
    try
    {
        pqxx::connection conn(connectionString);
        pqxx::work tx(conn);
        pqxx::result r = tx.exec_params(queries::GET_LOGIN, login);
        if (!r.empty())
        {
            string loginInBD = r[0][0].as<string>();
            if (login == loginInBD)
            {
                return true;
            }
        }
    }
    catch (const exception &e)
    {
        cout << "Error: " << e.what() << endl;
    }
    return false;
}

bool createSession(string token, int userID)
{
    bool isCreate = false;
    try
    {
        pqxx::connection conn(connectionString);
        pqxx::work tx(conn);

        tx.exec(queries::DELETE_EXPIRED_SESSIONS);

        cout << 1 << endl;
        tx.exec_params(queries::UPSERT_SESSION, userID, token);
        tx.commit();
        isCreate = true;
    }
    catch (const exception &e)
    {
        cout << "Prepare Error: " << e.what() << endl;
    }

    return isCreate;
}

bool deleteSession(string token)
{
    try
    {
        pqxx::connection conn(connectionString);
        pqxx::work tx(conn);
        tx.exec_params(queries::DELETE_SESSION, token);
        tx.commit();
        return true;
    }
    catch (const exception &e)
    {
        cout << "Error: " << e.what() << endl;
    }
    return false;
}

bool createGrade(int idUser, int idFilms, int Grade, string gradeText)
{
    bool isCreate = false;
    if (idUser != -1 && idFilms > 0)
    {
        try
        {
            pqxx::connection conn(connectionString);
            pqxx::work tx(conn);

            pqxx::result r = tx.exec_params(queries::CHECK_GRADE_EXISTS, idUser, idFilms);
            if (!r.empty())
            {
                return isCreate;
            }

            tx.exec_params(queries::INSERT_GRADE, idUser, idFilms, Grade, gradeText);
            tx.commit();
            isCreate = true;
        }
        catch (const exception &e)
        {
            cout << "Error: " << e.what() << endl;
        }
    }

    return isCreate;
}

vector<GradeClass> allGradeForMovie(int idMovie)
{
    vector<GradeClass> allGrade;
    cout << "movie: " << idMovie << endl;
    try
    {
        pqxx::connection conn(connectionString);
        pqxx::work tx(conn);
        pqxx::result r = tx.exec_params(queries::GET_GRADES_FOR_MOVIE, idMovie);
        for (const auto &row : r)
        {
            GradeClass Grade;
            Grade.GradeText = row[0].is_null() ? "" : row[0].as<string>();
            Grade.Grade = row[1].as<int>();
            Grade.login = row[2].as<string>();
            allGrade.push_back(Grade);
        }
    }
    catch (const exception &e)
    {
        cout << "Error: " << e.what() << endl;
    }
    return allGrade;
}