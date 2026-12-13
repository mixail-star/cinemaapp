#pragma once

namespace queries
{
    inline constexpr const char *GET_USER_ID =
        "SELECT identityid FROM usersdb WHERE login = $1;";

    inline constexpr const char *GET_LOGIN_BY_TOKEN =
        "SELECT usersdb.login FROM usersdb JOIN sessions ON usersdb.identityid = sessions.userid "
        "WHERE sessions.token = $1 AND sessions.expiresat > EXTRACT(EPOCH FROM now())::bigint;";

    inline constexpr const char *CREATE_USER =
        "INSERT INTO usersdb (login, password) VALUES ($1, $2) RETURNING identityid;";

    inline constexpr const char *GET_PASSWORD_HASH =
        "SELECT password FROM usersdb WHERE login = $1;";

    inline constexpr const char *GET_LOGIN =
        "SELECT login FROM usersdb WHERE login = $1;";

    inline constexpr const char *DELETE_EXPIRED_SESSIONS =
        "DELETE FROM sessions WHERE expiresat <= EXTRACT(EPOCH FROM now())::bigint;";

    inline constexpr const char *UPSERT_SESSION =
        "INSERT INTO sessions (userid, token, expiresat) "
        "VALUES ($1, $2, EXTRACT(EPOCH FROM now())::bigint + 3600) "
        "ON CONFLICT (token) DO UPDATE SET userid = EXCLUDED.userid, expiresat = EXCLUDED.expiresat;";

    inline constexpr const char *DELETE_SESSION =
        "DELETE FROM sessions WHERE token = $1;";

    inline constexpr const char *CHECK_GRADE_EXISTS =
        "SELECT 1 FROM gradefilms WHERE idusers = $1 AND idfilms = $2;";

    inline constexpr const char *INSERT_GRADE =
        "INSERT INTO gradefilms (idusers, idfilms, grade, gradetext) VALUES ($1, $2, $3, $4);";

    inline constexpr const char *GET_GRADES_FOR_MOVIE =
        "SELECT gradefilms.gradetext, gradefilms.grade, usersdb.login "
        "FROM gradefilms JOIN usersdb ON gradefilms.idusers = usersdb.identityid "
        "WHERE gradefilms.idfilms = $1;";
}