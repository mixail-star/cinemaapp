const BASE_IMG = "/img/w500";
const imgBaseUrl = "/img/";

function renderMovies(movies) {
    const movieGrid = document.getElementById("contrainersMovie");
    if (!movieGrid) return;

    movieGrid.innerHTML = "";

    if (movies.length === 0) {
        movieGrid.textContent = "Ничего не найдено.";
        return;
    }

    movies.forEach(movie => {
        const posterUrl = movie.poster_path
            ? BASE_IMG + movie.poster_path
            : PLACEHOLDER_IMG;
        const rating = movie.vote_average ? movie.vote_average.toFixed(1) : "0.0";

        const isAnimation = movie.genre_ids && movie.genre_ids.includes(16);
        const isAnime = isAnimation && movie.original_language === "ja";
        const typeLabel = isAnime ? "Аниме" : isAnimation ? "Мультфильм" : "Фильм";

        const card = document.createElement("a");
        card.className = "movie-card";
        card.href = `/movie/${movie.id}`;
        card.title = movie.title || "";
        card.innerHTML = `
            <div class="poster-wrapper">
                <img src="${posterUrl}" alt="" loading="lazy">
                <div class="movie-rating">★ ${rating}</div>
                <div class="movie-type-badge">${typeLabel}</div>
            </div>
            <div class="movie-info"><h3 class="movie-title"></h3></div>`;
        card.querySelector(".movie-title").textContent = movie.title || "";
        movieGrid.appendChild(card);
    });
}

function resetHome(e) {
    if (window.location.pathname === "/") {
        e.preventDefault();
        const input = document.getElementById("search");
        if (input) input.value = "";
        loadFilms();
    }
}



let loadCounter = 0;
async function loadFilms(query = "") {
    const movieGrid = document.getElementById("contrainersMovie");
    if (!movieGrid) return;

    const myLoad = ++loadCounter;
    movieGrid.textContent = "Загрузка...";

    try {
        const url = query
            ? `/api/films?${new URLSearchParams({ query })}`
            : "/api/films";
        const resp = await fetch(url);
        if (!resp.ok) throw new Error("HTTP " + resp.status);
        const data = await resp.json();
        if (myLoad !== loadCounter) return;

        const movies = (Array.isArray(data) ? data : []).filter(m => m && m.id);
        renderMovies(movies);
    } catch (e) {
        if (myLoad !== loadCounter) return;
        console.error(e);
        movieGrid.textContent = "Не удалось загрузить фильмы: " + e.message;
    }
}


function searchFunction() {
    const input = document.getElementById("search");
    if (!input) return;
    loadFilms(input.value.trim());
}

document.addEventListener("DOMContentLoaded", () => {
    loadFilms();

    const input = document.getElementById("search");
    if (input) {
        input.addEventListener("keydown", e => {
            if (e.key === "Enter") searchFunction();
        });
    }
});

function toRegisterPage() {
    window.location.href = "/auth/register";
}

function toAuthorizationPage() {
    window.location.href = "/auth/login";
}

async function toLogout() {
    const response = await fetch("/auth/logout", { method: "POST" });
    if (response.ok) {
        window.location.href = "/";
    }
}