// Shared by the sender page and the virtual display.
const BROKER = window.TEST_BROKER || "wss://broker.hivemq.com:8884/mqtt";
const $ = id => document.getElementById(id);

function randomText(length) {
  const letters = "abcdefghjkmnpqrstuvwxyz23456789";
  return Array.from(crypto.getRandomValues(new Uint8Array(length)),
    n => letters[n % letters.length]).join("");
}

// Saved in this browser only. Each visitor gets their own ID and code.
const store = {
  get(key) { try { return localStorage.getItem(key); } catch { return null; } },
  set(key, value) { try { localStorage.setItem(key, value); } catch {} },
};
const settings = {
  id: store.get("displayId") || "msg-" + randomText(10),
  code: store.get("secretCode") || randomText(20),
};
store.set("displayId", settings.id);
store.set("secretCode", settings.code);

const topic = name => `message-display/${settings.id}/${name}`;

// Signature = HMAC-SHA256 of "displayId|time|text" using the secret code.
async function sign(signedPart) {
  const bytes = s => new TextEncoder().encode(s);
  const key = await crypto.subtle.importKey("raw", bytes(settings.code),
    { name: "HMAC", hash: "SHA-256" }, false, ["sign"]);
  const hash = await crypto.subtle.sign("HMAC", key, bytes(`${settings.id}|${signedPart}`));
  return Array.from(new Uint8Array(hash), b => b.toString(16).padStart(2, "0")).join("");
}

// Same line-breaking rules as wrapText() in sketch/message.h
function wrapText(text, width) {
  const lines = [];
  let line = "";
  for (let word of text.split(" ").filter(Boolean)) {
    if (line && line.length + 1 + word.length > width) { lines.push(line); line = ""; }
    while (word.length > width) { lines.push(word.slice(0, width)); word = word.slice(width); }
    line += (line ? " " : "") + word;
  }
  if (line) lines.push(line);
  return lines;
}
function drawScreen(element, text) {
  let lines = wrapText(text, 10);
  const small = lines.length > 4;
  if (small) lines = wrapText(text, 21);
  element.classList.toggle("small", small);
  element.textContent = lines.join("\n");
}

// Connects the two settings boxes. onChange runs with the old ID.
function setupSettings(onChange) {
  $("id").value = settings.id;
  $("code").value = settings.code;
  const save = () => {
    const id = $("id").value.trim(), code = $("code").value.trim();
    const ok = /^[\w-]{4,40}$/.test(id) && /^[\x21-\x7E]{12,60}$/.test(code);
    $("settings-error").textContent = ok ? "" :
      "Not saved. The ID needs 4 to 40 letters, numbers, - or _. The code needs at least 12 characters, no spaces.";
    if (!ok) return;
    const oldId = settings.id;
    settings.id = id; settings.code = code;
    store.set("displayId", id); store.set("secretCode", code);
    onChange(oldId);
  };
  $("id").addEventListener("change", save);
  $("code").addEventListener("change", save);
}
