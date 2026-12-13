async function buttonAuthorization() {
    const login = document.getElementById("login").value;
    const password = document.getElementById("password").value;
    const errorText = document.getElementById("error-message");

    const date = {
        login: login,
        password: password
    };

    const response = await fetch("/auth/login", {
        method: "POST",
        headers: {
            "Content-Type": "application/json"
        },
        body: JSON.stringify(date)
});

    if (response.ok) {
        window.location.href = "/";
    }
    else {
        errorText.textContent = "Неверный логин или пароль";
        
    }
}