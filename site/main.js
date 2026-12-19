// ---------- Motion ----------
document.documentElement.classList.add("js");
const reduceMotion = window.matchMedia("(prefers-reduced-motion: reduce)").matches;

// Scroll reveal, staggered within each group of siblings.
const revealEls = document.querySelectorAll("[data-reveal]");
if (reduceMotion || !("IntersectionObserver" in window)) {
  revealEls.forEach((el) => el.classList.add("in"));
} else {
  const io = new IntersectionObserver(
    (entries) => {
      entries.forEach((entry) => {
        if (!entry.isIntersecting) return;
        const el = entry.target;
        const siblings = [...el.parentElement.children].filter((c) => c.hasAttribute("data-reveal"));
        el.style.transitionDelay = `${Math.min(siblings.indexOf(el), 6) * 70}ms`;
        el.classList.add("in");
        // Drop the delay once it's in, so hover effects respond right away.
        setTimeout(() => (el.style.transitionDelay = ""), 1300);
        io.unobserve(el);
      });
    },
    { threshold: 0.12, rootMargin: "0px 0px -40px 0px" }
  );
  revealEls.forEach((el) => io.observe(el));
}

// Nav gets a shadow once the page scrolls.
const nav = document.querySelector(".nav");
const onScroll = () => nav.classList.toggle("scrolled", window.scrollY > 8);
onScroll();
window.addEventListener("scroll", onScroll, { passive: true });

// Hero synth tilts toward the mouse.
const frame = document.querySelector("[data-tilt]");
const panelImg = frame && frame.querySelector("img");
if (frame && panelImg && !reduceMotion) {
  panelImg.addEventListener("animationend", () => {
    panelImg.style.animation = "none";
    panelImg.style.opacity = "1";
  });
  frame.addEventListener("mousemove", (e) => {
    const r = frame.getBoundingClientRect();
    const x = (e.clientX - r.left) / r.width - 0.5;
    const y = (e.clientY - r.top) / r.height - 0.5;
    panelImg.style.setProperty("--ry", `${x * 8}deg`);
    panelImg.style.setProperty("--rx", `${-y * 8}deg`);
  });
  frame.addEventListener("mouseleave", () => {
    panelImg.style.setProperty("--ry", "0deg");
    panelImg.style.setProperty("--rx", "0deg");
  });
}

// Feature cards: a soft green spotlight follows the cursor.
document.querySelectorAll(".features article").forEach((card) => {
  card.addEventListener("mousemove", (e) => {
    const r = card.getBoundingClientRect();
    card.style.setProperty("--mx", `${e.clientX - r.left}px`);
    card.style.setProperty("--my", `${e.clientY - r.top}px`);
  });
});

// Demo players: one clip at a time, with a progress bar.
const audio = new Audio();
audio.preload = "none";
let current = null;

function stop() {
  if (!current) return;
  current.classList.remove("playing");
  current.querySelector(".bar i").style.width = "0";
  current = null;
}

document.querySelectorAll(".demo").forEach((button) => {
  button.addEventListener("click", () => {
    if (current === button) {
      audio.pause();
      stop();
      return;
    }
    stop();
    current = button;
    button.classList.add("playing");
    audio.src = button.dataset.src;
    audio.play().catch(stop);
  });
});

audio.addEventListener("timeupdate", () => {
  if (current && audio.duration) current.querySelector(".bar i").style.width = `${(audio.currentTime / audio.duration) * 100}%`;
});
audio.addEventListener("ended", stop);

// When the installers are hosted, put their URLs here and the buttons turn into links.
const DOWNLOADS = { mac: "/downloads/Ohmwood-EnigmaLabs-macOS.pkg", windows: "/downloads/Ohmwood-EnigmaLabs-Windows.zip" };
document.querySelectorAll("[data-download]").forEach((a) => {
  const url = DOWNLOADS[a.dataset.download];
  if (!url) return;
  a.href = url;
  a.setAttribute("download", "");
  a.textContent = a.dataset.download === "mac" ? "Download for Mac (12 MB)" : "Download for Windows (6 MB)";
  a.classList.remove("is-disabled");
  a.removeAttribute("aria-disabled");
});

// Until a download is live, clicking its card takes you to the top of the waitlist.
document.querySelectorAll(".dl").forEach((card) => {
  const link = card.querySelector("[data-download]");
  if (link && !link.classList.contains("is-disabled")) return;
  card.classList.add("to-waitlist");
  card.addEventListener("click", () => {
    document.getElementById("waitlist").scrollIntoView({ behavior: reduceMotion ? "auto" : "smooth", block: "start" });
  });
});

// Signups go through api/signup.js to the Enigma Labs newsletter ("Plugins & Templates",
// interest "ohmwood"); it also sets the cookie that unlocks /downloads.
const SIGNUP_URL = "/api/signup";
const SIGNED_UP_KEY = "ohmwood_signed_up";
const formLoadedAt = Date.now(); // the backend rejects submissions made too fast (bots)

const isSignedUp = () => {
  try { return localStorage.getItem(SIGNED_UP_KEY) === "1"; } catch { return false; }
};
const rememberSignup = () => {
  try { localStorage.setItem(SIGNED_UP_KEY, "1"); } catch { /* private mode */ }
};

// "@handle", "handle" or a full link all become an instagram.com URL (what the Enigma admin expects).
function instagramUrl(value) {
  const v = value.trim();
  if (!v) return "";
  if (/^https?:\/\//i.test(v)) return v;
  if (/instagram\.com\//i.test(v)) return `https://${v.replace(/^\/+/, "")}`;
  return `https://instagram.com/${v.replace(/^@/, "")}`;
}

// Wires a signup form; onSuccess runs after the newsletter accepts it.
function wireSignup(formEl, statusEl, onSuccess) {
  formEl.addEventListener("submit", async (e) => {
    e.preventDefault();
    const data = new FormData(formEl);
    const email = String(data.get("email") || "").trim();
    if (!/^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(email)) {
      statusEl.textContent = "Please enter a valid email address.";
      statusEl.className = "waitlist-status err";
      return;
    }
    const button = formEl.querySelector("button[type=submit]");
    button.disabled = true;
    statusEl.textContent = "Signing you up…";
    statusEl.className = "waitlist-status";
    try {
      const res = await fetch(SIGNUP_URL, {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({
          email,
          name: String(data.get("name") || "").trim(),
          phone: String(data.get("phone") || "").trim(),
          socialUrl: instagramUrl(String(data.get("instagram") || "")),
          website: String(data.get("website") || ""),
          formLoadedAt,
        }),
      });
      if (!res.ok) {
        // The server explains bad addresses (typos, temporary inboxes, fake domains).
        const reply = await res.json().catch(() => ({}));
        throw new Error(reply.message || "Something went wrong. Please try again.");
      }
      rememberSignup();
      formEl.reset();
      statusEl.textContent = "";
      onSuccess();
    } catch (err) {
      statusEl.textContent = err && err.message && !/^Failed to fetch|NetworkError/i.test(err.message) ? err.message : "Something went wrong. Please try again.";
      statusEl.className = "waitlist-status err";
    } finally {
      button.disabled = false;
    }
  });
}

// Section signup.
const sectionStatus = document.getElementById("waitlist-status");
wireSignup(document.getElementById("waitlist-form"), sectionStatus, () => {
  sectionStatus.textContent = "You're signed up! We'll email you about updates and new free plugins.";
  sectionStatus.className = "waitlist-status ok";
});

// Download gate: the first download asks for a signup, then starts.
const dialog = document.getElementById("dl-dialog");
const formStep = dialog.querySelector('[data-step="form"]');
const doneStep = dialog.querySelector('[data-step="done"]');
const againLink = dialog.querySelector(".dl-again");
let pending = null; // { url, label }

function startDownload(url) {
  const a = document.createElement("a");
  a.href = url;
  a.download = "";
  document.body.appendChild(a);
  a.click();
  a.remove();
}

function openGate(url, label) {
  pending = { url, label };
  formStep.hidden = false;
  doneStep.hidden = true;
  dialog.querySelectorAll("[data-os-label]").forEach((el) => (el.textContent = label));
  dialog.querySelector(".waitlist-status").textContent = "";
  if (typeof dialog.showModal === "function") dialog.showModal();
  else dialog.setAttribute("open", "");
  setTimeout(() => dialog.querySelector('input[name="name"]').focus(), 50);
}

wireSignup(dialog.querySelector(".signup-form"), dialog.querySelector(".waitlist-status"), () => {
  if (!pending) return;
  formStep.hidden = true;
  doneStep.hidden = false;
  againLink.href = pending.url;
  againLink.textContent = `Download ${pending.label}`;
  startDownload(pending.url);
});

dialog.querySelector(".dl-close").addEventListener("click", () => dialog.close());
dialog.addEventListener("click", (e) => { if (e.target === dialog) dialog.close(); }); // click outside

document.querySelectorAll("[data-download]").forEach((a) => {
  a.addEventListener("click", (e) => {
    if (a.classList.contains("is-disabled") || isSignedUp()) return; // already signed up: plain download
    e.preventDefault();
    openGate(a.getAttribute("href"), a.dataset.download === "mac" ? "Ohmwood for Mac" : "Ohmwood for Windows");
  });
});

// Sent back here by the download gate (no signup cookie): open the popup for that download.
const askedFor = new URLSearchParams(location.search).get("download");
if (askedFor === "mac" || askedFor === "windows") {
  history.replaceState(null, "", location.pathname + location.hash);
  openGate(DOWNLOADS[askedFor], askedFor === "mac" ? "Ohmwood for Mac" : "Ohmwood for Windows");
}

// Reviews: stored by the Enigma Labs backend, shown here once approved in the admin.
(() => {
  const REVIEWS_URL = "https://www.enigma-labs.com/api/reviews";
  const PRODUCT = "ohmwood";
  const list = document.getElementById("reviews-list");
  const summary = document.getElementById("reviews-summary");
  const form = document.getElementById("review-form");
  if (!list || !form) return;

  const esc = (v) => String(v).replace(/[&<>"']/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
  const stars = (n) => {
    const full = Math.round(n);
    return `<span class="review-stars" aria-label="${n.toFixed(1)} out of 5 stars">${"★".repeat(full)}<span class="off">${"★".repeat(5 - full)}</span></span>`;
  };

  fetch(`${REVIEWS_URL}?product=${PRODUCT}`)
    .then((r) => (r.ok ? r.json() : null))
    .then((data) => {
      const reviews = (data && data.reviews) || [];
      if (!reviews.length) return; // keep the "No reviews yet" placeholder
      summary.innerHTML = `${stars(data.average)} <span>${data.average.toFixed(1)} · ${reviews.length} review${reviews.length === 1 ? "" : "s"}</span>`;
      summary.hidden = false;
      list.innerHTML = reviews
        .map((r) => {
          const date = new Date(r.createdAt).toLocaleDateString(undefined, { month: "short", year: "numeric" });
          return `<article class="review-card"><header>${stars(r.rating)}<time>${esc(date)}</time></header><p>${esc(r.text)}</p><div class="who">${esc(r.name)}</div></article>`;
        })
        .join("");
    })
    .catch(() => {});

  // Star picker
  let rating = 0;
  const starButtons = [...form.querySelectorAll("[data-star]")];
  const paint = (n) => starButtons.forEach((b) => b.classList.toggle("on", Number(b.dataset.star) <= n));
  starButtons.forEach((b) => {
    b.addEventListener("click", () => {
      rating = Number(b.dataset.star);
      starButtons.forEach((x) => x.setAttribute("aria-checked", String(x === b)));
      paint(rating);
    });
    b.addEventListener("mouseenter", () => paint(Number(b.dataset.star)));
  });
  form.querySelector(".star-input").addEventListener("mouseleave", () => paint(rating));

  const status = document.getElementById("review-status");
  const say = (msg, kind) => { status.textContent = msg; status.className = `waitlist-status${kind ? " " + kind : ""}`; };

  form.addEventListener("submit", async (e) => {
    e.preventDefault();
    const data = new FormData(form);
    const name = String(data.get("name") || "").trim();
    const email = String(data.get("email") || "").trim();
    const text = String(data.get("text") || "").trim();
    if (!rating) return say("Pick a star rating.", "err");
    if (!name) return say("Add your name.", "err");
    if (!/^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(email)) return say("Please enter a valid email address.", "err");
    if (text.length < 3) return say("Write a few words about it.", "err");
    const button = form.querySelector("button[type=submit]");
    button.disabled = true;
    say("Sending…");
    try {
      const res = await fetch(REVIEWS_URL, {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ product: PRODUCT, name, email, rating, text, website: String(data.get("website") || ""), formLoadedAt }),
      });
      const reply = await res.json().catch(() => ({}));
      if (!res.ok) throw new Error(reply.message || "Something went wrong. Please try again.");
      form.innerHTML = '<p class="waitlist-status ok">Thanks! Your review will show up here once it\'s approved.</p>';
    } catch (err) {
      say(err && err.message && !/^Failed to fetch|NetworkError/i.test(err.message) ? err.message : "Something went wrong. Please try again.", "err");
      button.disabled = false;
    }
  });
})();
