// Server-side email checks for the download signup, to keep bots and throwaway
// addresses out: format, disposable-inbox domains, and a DNS check that the
// domain actually receives mail.
import { promises as dns } from "node:dns";

// Common disposable / temporary inbox services.
const DISPOSABLE = new Set([
  "mailinator.com", "mailinator.net", "mailinator.org", "guerrillamail.com", "guerrillamail.net", "guerrillamail.org",
  "guerrillamail.biz", "guerrillamail.de", "guerrillamailblock.com", "sharklasers.com", "grr.la", "pokemail.net", "spam4.me",
  "10minutemail.com", "10minutemail.net", "10minemail.com", "20minutemail.com", "temp-mail.org", "temp-mail.io", "tempmail.com",
  "tempmail.net", "tempmail.dev", "tempmailo.com", "tempr.email", "tempail.com", "tmpmail.org", "tmpmail.net", "tmpeml.com",
  "throwawaymail.com", "yopmail.com", "yopmail.net", "yopmail.fr", "cool.fr.nf", "jetable.org", "getnada.com", "nada.email",
  "dispostable.com", "maildrop.cc", "mailnesia.com", "mintemail.com", "mohmal.com", "mytemp.email", "fakeinbox.com",
  "fakemail.net", "trashmail.com", "trashmail.net", "trashmail.de", "trash-mail.com", "mailcatch.com", "spamgourmet.com",
  "spambox.us", "spamdecoy.net", "discard.email", "discardmail.com", "emailondeck.com", "burnermail.io", "inboxkitten.com",
  "mail.tm", "mail.gw", "moakt.com", "emailfake.com", "fakemailgenerator.com", "33mail.com", "anonaddy.me", "mailpoof.com",
  "harakirimail.com", "mailsac.com", "linshiyouxiang.net", "byom.de", "spambog.com", "wegwerfmail.de", "einrot.com",
  "crazymailing.com", "1secmail.com", "1secmail.org", "1secmail.net", "esiix.com", "wwjmp.com", "xojxe.com", "yoggm.com",
  "dropmail.me", "minuteinbox.com", "tempinbox.com", "mailtemp.net", "emltmp.com", "tmail.ws", "luxusmail.org",
  "temporary-mail.net", "mailforspam.com", "spamex.com", "mvrht.net", "dcctb.com", "kzccv.com", "qiott.com", "vomoto.com",
]);

const FORMAT =
  /^(?=.{6,254}$)(?=[^@]{1,64}@)[a-z0-9!#$%&'*+/=?^_`{|}~-]+(?:\.[a-z0-9!#$%&'*+/=?^_`{|}~-]+)*@(?:[a-z0-9](?:[a-z0-9-]{0,61}[a-z0-9])?\.)+[a-z]{2,24}$/;

const withTimeout = (promise, ms) =>
  Promise.race([promise, new Promise((_, reject) => setTimeout(() => reject(Object.assign(new Error("timeout"), { code: "ETIMEOUT" })), ms))]);

const NO_DOMAIN = new Set(["ENOTFOUND", "ENODATA", "ENONAME", "NXDOMAIN"]);

// true = receives mail, false = definitely doesn't, null = couldn't tell (DNS trouble).
async function domainReceivesMail(domain) {
  try {
    const mx = await withTimeout(dns.resolveMx(domain), 2500);
    // A "null MX" (RFC 7505) means the domain accepts no mail.
    return mx.some((r) => r.exchange && r.exchange !== ".");
  } catch (err) {
    if (!NO_DOMAIN.has(err.code)) return null;
  }
  // No MX record: mail falls back to the domain's own address (A/AAAA).
  try {
    const a = await withTimeout(dns.resolve4(domain), 2500);
    if (a.length) return true;
  } catch (err) {
    if (!NO_DOMAIN.has(err.code)) return null;
  }
  try {
    const aaaa = await withTimeout(dns.resolve6(domain), 2500);
    return aaaa.length > 0;
  } catch (err) {
    return NO_DOMAIN.has(err.code) ? false : null;
  }
}

// Returns { ok: true, email } or { ok: false, message }.
export async function checkEmail(raw) {
  const email = String(raw || "").trim().toLowerCase();
  if (!FORMAT.test(email) || email.includes("..")) {
    return { ok: false, message: "Please enter a valid email address." };
  }
  const domain = email.split("@")[1];
  const base = domain.split(".").slice(-2).join(".");
  if (DISPOSABLE.has(domain) || DISPOSABLE.has(base)) {
    return { ok: false, message: "Please use your real email address. Temporary inboxes aren't accepted." };
  }
  const receives = await domainReceivesMail(domain);
  if (receives === false) {
    return { ok: false, message: "That email domain can't receive mail. Please check the address." };
  }
  return { ok: true, email };
}
