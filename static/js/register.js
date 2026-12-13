async function buttonReg() {
    const login = document.getElementById("login").value;
    const password = document.getElementById("password").value;
    const errorText = document.getElementById("error-message");

    const date = {
        login: login,
        password    :  password
    };

    const response = await fetch("/auth/register", {
        method: "POST",
        headers: {
            'Content-Type': "application/json"
        },
        body: JSON.stringify(date)
    });

    if (response.ok) {
        window.location.href = "/";
    }
    else if (response.status === 422) {
        errorText.textContent = "Пароль должен быть больше 8 символов";
    }
    else if (response.status === 409) {
        errorText.textContent = "Пользователь с таким логином уже сущствует";
    }
    else {
        errorText.textContent = "Неизвестная ошибка";
    }
 
}