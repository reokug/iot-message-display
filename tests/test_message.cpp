// Run: g++ -std=c++11 tests/test_message.cpp -o test && ./test
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include "../sketch/message.h"
int main() {
  const std::string sig(64, 'a');
  Message m = parseMessage(sig + "|1766491200000|Hello | there");
  assert(m.ok && m.time == "1766491200000" && m.text == "Hello | there");
  assert(m.signedPart == "1766491200000|Hello | there" && m.signature == sig);
  assert(parseMessage(sig + "|1|").ok);                 // clear the screen
  assert(!parseMessage("").ok);
  assert(!parseMessage("Hello").ok);
  assert(!parseMessage(sig + "||Hello").ok);            // no time
  assert(!parseMessage(sig + "|12x|Hello").ok);         // time is not a number
  assert(!parseMessage(sig + "|1234567890123456|x").ok);
  assert(parseMessage(sig + "|1|" + std::string(50, 'x')).ok);
  assert(!parseMessage(sig + "|1|" + std::string(51, 'x')).ok);
  assert(parseMessage(sig + "|1|a\nb").text == "a?b");

  assert(sameSignature("abc", "abc"));
  assert(!sameSignature("abc", "abd") && !sameSignature("abc", "ab"));

  auto l = wrapText("Welcome to our classroom", 10);
  assert(l.size() == 3 && l[0] == "Welcome to" && l[1] == "our" && l[2] == "classroom");
  assert(wrapText(std::string(25, 'x'), 10).size() == 3);
  assert(wrapText("   ", 10).empty());
  // 50-character messages still fit in 8 small lines
  for (int w = 1; w <= 50; w++) {
    std::string s;
    while (s.size() < 50) s += ((int)s.size() % (w + 1) == w) ? ' ' : 'x';
    assert(wrapText(s, 21).size() <= 8);
  }
  puts("All tests passed");
}
