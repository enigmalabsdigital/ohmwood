// Signed "this browser signed up" token for the download gate.
// Format: <expiry ms>.<HMAC-SHA256 hex of the expiry>, signed with DOWNLOAD_SECRET.
import { createHmac, timingSafeEqual } from "node:crypto";

export const COOKIE_NAME = "ohm_dl";
export const MAX_AGE_SECONDS = 365 * 24 * 60 * 60;

const sign = (secret, value) => createHmac("sha256", secret).update(value).digest("hex");

export function makeToken(secret, now = Date.now()) {
  const exp = String(now + MAX_AGE_SECONDS * 1000);
  return `${exp}.${sign(secret, exp)}`;
}

export function isValidToken(secret, token, now = Date.now()) {
  if (!secret || !token) return false;
  const [exp, mac] = String(token).split(".");
  if (!exp || !mac || !/^\d+$/.test(exp) || Number(exp) < now) return false;
  const expected = Buffer.from(sign(secret, exp), "hex");
  const given = Buffer.from(mac, "hex");
  return given.length === expected.length && timingSafeEqual(given, expected);
}

export function readCookie(header, name) {
  for (const part of String(header || "").split(";")) {
    const [k, ...v] = part.trim().split("=");
    if (k === name) return decodeURIComponent(v.join("="));
  }
  return "";
}
