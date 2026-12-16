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
const DOWNLOADS = { mac: "", windows: "" };
document.querySelectorAll("[data-download]").forEach((a) => {
  const url = DOWNLOADS[a.dataset.download];
  if (!url) return;
  a.href = url;
  a.textContent = "Download";
  a.classList.remove("is-disabled");
  a.removeAttribute("aria-disabled");
});

// Waitlist: goes to the Enigma Labs newsletter as a "Beats & Mixing" subscriber.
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
        beats: true,
        mixing: true,
        formSource: "plugin",
        website: String(data.get("website") || ""),
        formLoadedAt,
      }),
    });
    if (!res.ok) throw new Error(`HTTP ${res.status}`);
    form.reset();
    statusEl.textContent = "You're on the list! We'll email you when Ohmwood is ready.";
    statusEl.className = "waitlist-status ok";
  } catch {
    statusEl.textContent = "Something went wrong. Please try again.";
    statusEl.className = "waitlist-status err";
  } finally {
    button.disabled = false;
  }
});
