const CONFIG = {
    BASE_IMG: "/img/w500",
    PLACEHOLDER_IMG: "/img/placeholder.png", 
    ANIMATION_GENRE_ID: 16,
};

let loadCounter = 0;


function getContentType(movie) {
    const isAnimation = Array.isArray(movie.genre_ids) && movie.genre_ids.includes(CONFIG.ANIMATION_GENRE_ID);
    if (!isAnimation) return "Фильм";
    return movie.original_language === "ja" ? "Аниме" : "Мультфильм";
}


function createMovieCard(movie) {
    const title = movie.title || "Без названия";
    const posterUrl = movie.poster_path ? `${CONFIG.BASE_IMG}${movie.poster_path}` : CONFIG.PLACEHOLDER_IMG;
    const rating = typeof movie.vote_average === "number" ? movie.vote_average.toFixed(1) : "0.0";
    const typeLabel = getContentType(movie);

    const card = document.createElement("a");
    card.className = "movie-card";
    card.href = `/movie/${movie.id}`;
    card.title = title;

    card.innerHTML = `
        <div class="poster-wrapper">
            <img src="${posterUrl}" alt="${title}" loading="lazy" onerror="this.src='${CONFIG.PLACEHOLDER_IMG}'">
            <div class="movie-rating">★ ${rating}</div>
            <div class="movie-type-badge">${typeLabel}</div>
        </div>
        <div class="movie-info">
            <h3 class="movie-title"></h3>
        </div>
    `;

    card.querySelector(".movie-title").textContent = title;
    return card;
}


function renderMovies(movies) {
    const movieGrid = document.getElementById("contrainersMovie");
    if (!movieGrid) return;

    movieGrid.innerHTML = "";

    if (movies.length === 0) {
        movieGrid.textContent = "Ничего не найдено.";
        return;
    }

    // Используем DocumentFragment для единовременной вставки в DOM
    const fragment = document.createDocumentFragment();
    movies.forEach(movie => fragment.appendChild(createMovieCard(movie)));
    movieGrid.appendChild(fragment);
}


async function loadFilms(query = "") {
    const movieGrid = document.getElementById("contrainersMovie");
    if (!movieGrid) return;

    const currentLoadId = ++loadCounter;
    movieGrid.textContent = "Загрузка...";

    try {
        const url = query ? `/api/films?${new URLSearchParams({ query })}` : "/api/films";
        const response = await fetch(url);
        
        if (!response.ok) {
            throw new Error(`HTTP ${response.status}`);
        }

        const data = await response.json();
        
        if (currentLoadId !== loadCounter) return;

        const validMovies = Array.isArray(data) ? data.filter(m => m && m.id) : [];
        renderMovies(validMovies);
    } catch (error) {
        if (currentLoadId !== loadCounter) return;
        console.error("Ошибка загрузки фильмов:", error);
        movieGrid.textContent = `Не удалось загрузить фильмы: ${error.message}`;
    }
}


function searchFunction() {
    const input = document.getElementById("search");
    if (!input) return;
    loadFilms(input.value.trim());
}

function resetHome(event) {
    if (window.location.pathname === "/") {
        event.preventDefault();
        const input = document.getElementById("search");
        if (input) input.value = "";
        loadFilms();
    }
}

function toRegisterPage() {
    window.location.href = "/auth/register";
}

function toAuthorizationPage() {
    window.location.href = "/auth/login";
}

async function toLogout() {
    try {
        const response = await fetch("/auth/logout", { method: "POST" });
        if (response.ok) {
            window.location.href = "/";
        }
    } catch (error) {
        console.error("Ошибка при выходе:", error);
    }
}

document.addEventListener("DOMContentLoaded", () => {
    loadFilms();

    const searchInput = document.getElementById("search");
    if (searchInput) {
        searchInput.addEventListener("keydown", event => {
            if (event.key === "Enter") {
                searchFunction();
            }
        });
    }
});
