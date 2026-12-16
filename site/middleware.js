// Download gate: files in /downloads are only served to browsers that signed up
// (signed cookie from api/signup.js) or that come from the Enigma Labs plugins
// page, which runs its own newsletter signup. Everyone else is sent back to the
// page with the signup popup open for that download.
import { next } from "@vercel/functions";
import { COOKIE_NAME, isValidToken, readCookie } from "./lib/downloadToken.js";

export const config = { matcher: "/downloads/:path*" };

const TRUSTED_REFERRERS = ["https://www.enigma-labs.com", "https://enigma-labs.com"];

export default function middleware(request) {
  const secret = process.env.DOWNLOAD_SECRET;
  // Not configured yet: leave downloads open rather than breaking them.
  if (!secret) return next();

  if (isValidToken(secret, readCookie(request.headers.get("cookie"), COOKIE_NAME))) return next();

  let referrer = "";
  try {
    referrer = new URL(request.headers.get("referer") || "").origin;
  } catch {}
  if (TRUSTED_REFERRERS.includes(referrer)) return next();

  const url = new URL(request.url);
  const os = /windows/i.test(url.pathname) ? "windows" : "mac";
  return Response.redirect(new URL(`/?download=${os}#download`, url.origin), 302);
}
