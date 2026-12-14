"use strict";

const IMAGE_BASE_URL = "/img/";
const NO_DATA = "Н/Д";

const moneyFormatter = new Intl.NumberFormat("en-US", {
    style: "currency",
    currency: "USD",
    maximumFractionDigits: 0
});

// Данные фильма, полученные от сервера
let currentMovie = null;

document.addEventListener("DOMContentLoaded", () => {
    initReviewForm();

    try {
        currentMovie = readMovieData();
    } catch (error) {
        console.error("Ошибка при обработке JSON данных:", error);
        setText("title", "Не удалось загрузить данные о фильме");
        return;
    }

    fillMovieCard(currentMovie);
    renderReviews(currentMovie.id);
});

//  Вспомогательные функции 
const byId = id => document.getElementById(id);

function setText(id, text) {
    const element = byId(id);
    if (element) element.textContent = text;
}

function createElement(tag, className, text = "") {
    const element = document.createElement(tag);
    element.className = className;
    element.textContent = text;
    return element;
}

const formatMoney = amount => (amount ? moneyFormatter.format(amount) : NO_DATA);

//  Карточка фильма 
function readMovieData() {
    const rawData = byId("movieRawData")?.textContent.trim();

    if (!rawData) {
        throw new Error("Данные от сервера Crow не получены");
    }

    return JSON.parse(rawData);
}

function fillMovieCard(movie) {
    const { title, tagline, vote_average: rating, release_date: releaseDate, runtime } = movie;

    if (movie.poster_path) {
        byId("poster").src = `${IMAGE_BASE_URL}w500${movie.poster_path}`;
    }

    document.title = title ? `${title} — карточка фильма` : "Карточка фильма";

    setText("title", title || "Без названия");
    setText("tagline", tagline ? `"${tagline}"` : "");
    setText("rating", typeof rating === "number" ? rating.toFixed(1) : "0.0");
    setText("release-year", releaseDate ? `${releaseDate.split("-")[0]} г.` : NO_DATA);
    setText("runtime", runtime ? `${runtime} мин.` : NO_DATA);
    setText("overview", movie.overview || "Описание отсутствует.");
    setText("budget", formatMoney(movie.budget));
    setText("revenue", formatMoney(movie.revenue));

    const genres = Array.isArray(movie.genres) ? movie.genres : [];
    byId("genres").replaceChildren(
        ...genres.map(genre => createElement("span", "genre-badge", genre.name))
    );
}

//  Список отзывов 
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
    const { username, grade, text } = normalizeReview(item);
    const initial = String(username).trim().charAt(0).toUpperCase() || "?";

    const head = createElement("div", "review-head");
    head.append(createElement("span", "review-user", username));
    if (grade !== null && grade !== "") {
        head.append(createElement("span", "review-grade", `★ ${grade}/10`));
    }

    const body = createElement("div", "review-body");
    body.append(head);
    if (text) {
        body.append(createElement("p", "review-text", text));
    }

    const card = createElement("li", "review-card");
    card.append(createElement("div", "review-avatar", initial), body);
    return card;
}

async function renderReviews(movieId) {
    const list = byId("grades-list");
    const showMessage = message =>
        list.replaceChildren(createElement("li", "review-empty", message));

    try {
        const response = await fetch(`/movie/${movieId}/grade`);
        if (!response.ok) {
            throw new Error(`HTTP ${response.status}`);
        }

        const data = await response.json();
        const reviews = Array.isArray(data) ? data : [];

        setText("reviews-count", reviews.length ? `(${reviews.length})` : "");

        if (reviews.length) {
            list.replaceChildren(...reviews.map(createReviewCard));
        } else {
            showMessage("Отзывов пока нет. Будьте первым!");
        }
    } catch (error) {
        console.error("Ошибка загрузки отзывов:", error);
        setText("reviews-count", "");
        showMessage("Не удалось загрузить отзывы");
    }
}

//  Форма отзыва 
function initReviewForm() {
    if (!byId("review-form")) return;

    const slider = byId("otmetka");
    const textarea = byId("otziv");

    const updateSlider = () => setText("otmetka-value", slider.value);
    const updateCounter = () =>
        setText("otziv-counter", `${textarea.value.length} / ${textarea.maxLength}`);

    slider.addEventListener("input", updateSlider);
    textarea.addEventListener("input", updateCounter);
    byId("btn-submit").addEventListener("click", submitReview);

    updateSlider();
    updateCounter();
}

async function submitReview() {
    if (!currentMovie) return;

    const button = byId("btn-submit");
    const textarea = byId("otziv");

    setText("form-error", "");
    button.disabled = true;

    try {
        const response = await fetch("/movie/postGrade", {
            method: "POST",
            credentials: "same-origin",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({
                gradeInt: Number(byId("otmetka").value),
                gradeText: textarea.value.trim(),
                idFilm: Number(currentMovie.id)
            })
        });

        if (response.status === 401) {
            window.location.reload();
            return;
        }

        if (!response.ok) {
            console.error("Не удалось отправить отзыв:", response.status);
            setText("form-error", "Не удалось отправить отзыв. Попробуйте ещё раз.");
            return;
        }

        textarea.value = "";
        textarea.dispatchEvent(new Event("input"));
        await renderReviews(currentMovie.id);
    } catch (error) {
        console.error("Сетевая ошибка:", error);
        setText("form-error", "Нет связи с сервером. Проверьте подключение.");
    } finally {
        button.disabled = false;
    }
}