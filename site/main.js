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
const DOWNLOADS = { mac: "/downloads/Ohmwood-macOS.zip", windows: "/downloads/Ohmwood-Windows.zip" };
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

// Waitlist: goes to the Enigma Labs newsletter as a "Plugins & Templates" subscriber, interest "ohmwood".
const WAITLIST_URL = "https://www.enigma-labs.com/api/newsletter/subscribe";
const form = document.getElementById("waitlist-form");
const statusEl = document.getElementById("waitlist-status");
const formLoadedAt = Date.now(); // the backend rejects submissions made too fast (bots)

// "@handle", "handle" or a full link all become an instagram.com URL (what the Enigma admin expects).
function instagramUrl(value) {
  const v = value.trim();
  if (!v) return "";
  if (/^https?:\/\//i.test(v)) return v;
  if (/instagram\.com\//i.test(v)) return `https://${v.replace(/^\/+/, "")}`;
  return `https://instagram.com/${v.replace(/^@/, "")}`;
}

form.addEventListener("submit", async (e) => {
  e.preventDefault();
  const data = new FormData(form);
  const email = String(data.get("email") || "").trim();
  if (!/^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(email)) {
    statusEl.textContent = "Please enter a valid email address.";
    statusEl.className = "waitlist-status err";
    return;
  }
  const button = form.querySelector("button");
  button.disabled = true;
  statusEl.textContent = "Joining…";
  statusEl.className = "waitlist-status";
  try {
    const res = await fetch(WAITLIST_URL, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({
        email,
        name: String(data.get("name") || "").trim(),
        phone: String(data.get("phone") || "").trim(),
        socialUrl: instagramUrl(String(data.get("instagram") || "")),
        pluginsTemplates: true,
        interest: "ohmwood",
        formSource: "plugin",
        website: String(data.get("website") || ""),
        formLoadedAt,
      }),
    });
    if (!res.ok) throw new Error(`HTTP ${res.status}`);
    form.reset();
    statusEl.textContent = "You're on the list! We'll email you about updates and new plugins.";
    statusEl.className = "waitlist-status ok";
  } catch {
    statusEl.textContent = "Something went wrong. Please try again.";
    statusEl.className = "waitlist-status err";
  } finally {
    button.disabled = false;
  }
});
