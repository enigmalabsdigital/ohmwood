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
