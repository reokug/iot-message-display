// Message handling with no hardware code, so it can be tested on a computer.
#pragma once
#include <string>
#include <vector>

const size_t MAX_MESSAGE = 50;

struct Message {
  bool ok = false;
  std::string signature;  // proves the sender knows the secret code
  std::string signedPart; // "time|text", the part the signature covers
  std::string time;       // when it was sent, in milliseconds
  std::string text;       // empty means "clear the screen"
};

// The web page sends "signature|time|text".
inline Message parseMessage(const std::string& raw) {
  Message m;
  if (raw.size() < 66 || raw[64] != '|') return m;  // signature is 64 characters
  size_t bar = raw.find('|', 65);
  if (bar == std::string::npos || bar == 65 || bar - 65 > 15) return m;
  m.signature = raw.substr(0, 64);
  m.signedPart = raw.substr(65);
  m.time = raw.substr(65, bar - 65);
  m.text = raw.substr(bar + 1);
  if (m.text.size() > MAX_MESSAGE) return m;
  for (char c : m.time)
    if (c < '0' || c > '9') return m;
  for (char& c : m.text)
    if (c < 32 || c > 126) c = '?';   // the OLED font only has basic letters
  m.ok = true;
  return m;
}

// Compares every character, so timing gives no hint about the right answer.
inline bool sameSignature(const std::string& a, const std::string& b) {
  if (a.size() != b.size()) return false;
  unsigned char diff = 0;
  for (size_t i = 0; i < a.size(); i++) diff |= a[i] ^ b[i];
  return diff == 0;
}

// Splits text into lines without cutting words, unless a word is too long.
inline std::vector<std::string> wrapText(const std::string& text, size_t width) {
  std::vector<std::string> lines;
  std::string line;
  size_t i = 0;
  while (i < text.size()) {
    if (text[i] == ' ') { i++; continue; }
    size_t end = text.find(' ', i);
    if (end == std::string::npos) end = text.size();
    std::string word = text.substr(i, end - i);
    i = end;
    if (!line.empty() && line.size() + 1 + word.size() > width) {
      lines.push_back(line);
      line.clear();
    }
    while (word.size() > width) {
      lines.push_back(word.substr(0, width));
      word = word.substr(width);
    }
    if (!line.empty()) line += ' ';
    line += word;
  }
  if (!line.empty()) lines.push_back(line);
  return lines;
}
