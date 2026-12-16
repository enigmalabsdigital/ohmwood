// Newsletter signup for the download gate. Forwards the form to the Enigma Labs
// newsletter and, once it's accepted, gives the browser a signed cookie that
// middleware.js checks before serving anything in /downloads.
import { COOKIE_NAME, MAX_AGE_SECONDS, makeToken } from "../lib/downloadToken.js";
import { checkEmail } from "../lib/emailCheck.js";

const ENIGMA_SUBSCRIBE_URL = "https://www.enigma-labs.com/api/newsletter/subscribe";
const FIELDS = ["email", "name", "phone", "socialUrl", "website", "formLoadedAt"];

export default async function handler(req, res) {
  if (req.method !== "POST") {
    res.setHeader("Allow", "POST");
    return res.status(405).json({ ok: false });
  }
  const body = typeof req.body === "object" && req.body ? req.body : {};

  // Bot traps: the hidden "website" field is filled, or the form was sent less
  // than 3 seconds after the page loaded. Answer like a success, but don't
  // subscribe them or unlock the downloads.
  const loadedAt = Number(body.formLoadedAt) || 0;
  if (body.website || !loadedAt || Date.now() - loadedAt < 3000) {
    return res.status(200).json({ ok: true });
  }

  const check = await checkEmail(body.email);
  if (!check.ok) return res.status(400).json({ ok: false, message: check.message });
  const email = check.email;

  // Only the known fields go through; the category and interest are fixed here.
  const payload = { pluginsTemplates: true, interest: "ohmwood", formSource: "plugin" };
  for (const key of FIELDS) if (body[key] !== undefined) payload[key] = typeof body[key] === "string" ? body[key].slice(0, 500) : body[key];
  payload.email = email;

  let upstream;
  try {
    upstream = await fetch(ENIGMA_SUBSCRIBE_URL, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(payload),
    });
  } catch {
    return res.status(502).json({ ok: false, message: "Signup is unavailable right now. Please try again." });
  }
  if (!upstream.ok) {
    return res.status(502).json({ ok: false, message: "Something went wrong. Please try again." });
  }

  const secret = process.env.DOWNLOAD_SECRET;
  if (secret) {
    res.setHeader(
      "Set-Cookie",
      `${COOKIE_NAME}=${encodeURIComponent(makeToken(secret))}; Max-Age=${MAX_AGE_SECONDS}; Path=/; HttpOnly; Secure; SameSite=Lax`
    );
  }
  return res.status(200).json({ ok: true });
}
