/* Данные фильма, полученные от сервера */
let currentMovie = null;

document.addEventListener("DOMContentLoaded", () => {
    initReviewForm();

    try {
        currentMovie = readMovieData();
    } catch (error) {
        console.error("Ошибка при обработке JSON данных:", error);
        const titleEl = document.getElementById("title");
        if (titleEl) titleEl.textContent = "Не удалось загрузить данные о фильме";
        return;
    }

    fillMovieCard(currentMovie);
    renderGrades(currentMovie.id);
});

/* ---------- Чтение JSON из шаблона ---------- */
function readMovieData() {
    const dataContainer = document.getElementById("movieRawData");
    const rawString = dataContainer ? dataContainer.textContent.trim() : "";

    if (!rawString) {
        throw new Error("Данные от сервера Crow не получены");
    }

    return JSON.parse(rawString);
}

/* ---------- Заполнение карточки фильма ---------- */
function fillMovieCard(movie) {
    const imgBaseUrl = "/img/";

    if (movie.backdrop_path) {
        document.getElementById("backdrop").style.backgroundImage =
            `url('${imgBaseUrl}w780${movie.backdrop_path}')`;
    }

    if (movie.poster_path) {
        document.getElementById("poster").src = `${imgBaseUrl}w500${movie.poster_path}`;
    }

    document.title = movie.title ? `${movie.title} — карточка фильма` : "Карточка фильма";
    document.getElementById("title").textContent = movie.title || "Без названия";
    document.getElementById("tagline").textContent = movie.tagline ? `"${movie.tagline}"` : "";
    document.getElementById("rating").textContent =
        typeof movie.vote_average === "number" ? movie.vote_average.toFixed(1) : "0.0";

    const releaseYear = movie.release_date ? movie.release_date.split("-")[0] : "Н/Д";
    document.getElementById("release-year").textContent =
        releaseYear === "Н/Д" ? "Н/Д" : `${releaseYear} г.`;

    document.getElementById("runtime").textContent = movie.runtime ? `${movie.runtime} мин.` : "Н/Д";
    document.getElementById("overview").textContent = movie.overview || "Описание отсутствует.";

    const formatter = new Intl.NumberFormat("en-US", {
        style: "currency",
        currency: "USD",
        maximumFractionDigits: 0
    });

    document.getElementById("budget").textContent = movie.budget ? formatter.format(movie.budget) : "Н/Д";
    document.getElementById("revenue").textContent = movie.revenue ? formatter.format(movie.revenue) : "Н/Д";

    const genresContainer = document.getElementById("genres");
    genresContainer.innerHTML = "";

    if (Array.isArray(movie.genres)) {
        movie.genres.forEach(genre => {
            const badge = document.createElement("span");
            badge.className = "genre-badge";
            badge.textContent = genre.name;
            genresContainer.appendChild(badge);
        });
    }
}

/* ---------- Форма отзыва ----------*/
function initReviewForm() {
    const slider = document.getElementById("otmetka");
    const valueBox = document.getElementById("otmetka-value");
    const textarea = document.getElementById("otziv");
    const counter = document.getElementById("otziv-counter");

    if (!slider || !valueBox || !textarea || !counter) return;

    const updateSlider = () => {
        valueBox.textContent = slider.value;
    };
    slider.addEventListener("input", updateSlider);
    updateSlider();

    const updateCounter = () => {
        counter.textContent = `${textarea.value.length} / ${textarea.maxLength}`;
    };
    textarea.addEventListener("input", updateCounter);
    updateCounter();
}

/* ---------- Отзывы ---------- */
function gradeClass(grade) {
    if (grade >= 7) return "good";
    if (grade >= 5) return "mid";
    return "bad";
}

function normalizeReview(item) {
    if (typeof item === "string") {
        return { username: "Аноним", grade: null, text: item };
    }
    return {
        username: item.login ?? "Аноним",
        grade: item.Grade ?? null,
        text: item.GradeText ?? ""
    };
}

function createReviewCard(item) {
    const review = normalizeReview(item);

    const li = document.createElement("li");
    li.className = "review-card";

    const avatar = document.createElement("div");
    avatar.className = "review-avatar";
    avatar.textContent = String(review.username).trim().charAt(0).toUpperCase() || "?";

    const body = document.createElement("div");
    body.className = "review-body";

    const head = document.createElement("div");
    head.className = "review-head";

    const user = document.createElement("span");
    user.className = "review-user";
    user.textContent = review.username;
    head.appendChild(user);

    if (review.grade !== null && review.grade !== "") {
        const badge = document.createElement("span");
        badge.className = "review-grade " + gradeClass(Number(review.grade));
        badge.textContent = `★ ${review.grade}/10`;
        head.appendChild(badge);
    }

    body.appendChild(head);

    if (review.text) {
        const text = document.createElement("p");
        text.className = "review-text";
        text.textContent = review.text;
        body.appendChild(text);
    }

    li.appendChild(avatar);
    li.appendChild(body);
    return li;
}

async function renderGrades(movieId) {
    const listElement = document.getElementById("grades-list");
    const countElement = document.getElementById("reviews-count");

    try {
        const response = await fetch(`/movie/${movieId}/grade`, { method: "GET" });

        if (!response.ok) {
            listElement.innerHTML = '<li class="review-empty">Не удалось загрузить отзывы</li>';
            return;
        }

        const data = await response.json();
        listElement.innerHTML = "";

        if (!Array.isArray(data) || data.length === 0) {
            countElement.textContent = "";
            listElement.innerHTML = '<li class="review-empty">Отзывов пока нет. Будьте первым!</li>';
            return;
        }

        countElement.textContent = `(${data.length})`;
        data.forEach(item => listElement.appendChild(createReviewCard(item)));
    } catch (error) {
        console.error("Ошибка загрузки отзывов:", error);
        listElement.innerHTML = '<li class="review-empty">Не удалось загрузить отзывы</li>';
    }
}

/* ---------- Отправка отзыва ---------- */
async function buttonGrade() {
    const button = document.getElementById("btn-submit");
    const slider = document.getElementById("otmetka");
    const textarea = document.getElementById("otziv");
    const errorBox = document.getElementById("form-error");

    if (!currentMovie || !button || !slider || !textarea) return;

    if (errorBox) errorBox.textContent = "";


    const data = {
        gradeInt: Number(slider.value),
        gradeText: textarea.value.trim(),
        idFilm: Number(currentMovie.id)
    };

    button.disabled = true;
    try {
        const response = await fetch("/movie/postGrade", {
            method: "POST",
            credentials: "same-origin",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify(data)
        });

        if (response.ok) {
            textarea.value = "";
            textarea.dispatchEvent(new Event("input"));
            await renderGrades(currentMovie.id);
        } else if (response.status === 401) {
            window.location.reload();
        } else {
            console.error("Не удалось отправить отзыв:", response.status);
            if (errorBox) errorBox.textContent = "Не удалось отправить отзыв. Попробуйте ещё раз.";
        }
    } catch (err) {
        console.error("Сетевая ошибка:", err);
        if (errorBox) errorBox.textContent = "Нет связи с сервером. Проверьте подключение.";
    } finally {
        button.disabled = false;
    }
}