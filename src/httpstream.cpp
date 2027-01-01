#include "httpstream.h"
#include <cctype>
#include <cstdlib>

void HttpStream::feed(const uint8_t *data, size_t count) {
  for (size_t i = 0; i < count && !complete; i++) {
    char c = data[i];
    if (state == CHUNK_DATA) {
      body(c);
      if (--left == 0) state = CHUNK_END;
    } else if (state == PLAIN) {
      body(c);
      if (length > 0 && --length == 0) complete = true;
    } else if (c == '\n') {
      headLine();
      head.clear();
    } else if (c != '\r' && head.size() < 512) {
      head += c;
    }
  }
}

void HttpStream::headLine() {
  switch (state) {
    case STATUS:
      if (head.compare(0, 5, "HTTP/") == 0 && head.size() >= 12) status = atoi(head.c_str() + 9);
      state = HEADERS;
      break;
    case HEADERS:
      if (head.empty()) {
        if (status / 100 == 1) state = STATUS;          // "100 Continue": the real one follows
        else state = chunked ? CHUNK_SIZE : PLAIN;
        if (state == PLAIN && length == 0) complete = true;
        break;
      }
      for (char &c : head) c = tolower(c);
      if (head.compare(0, 18, "transfer-encoding:") == 0) chunked = head.find("chunked") != std::string::npos;
      if (head.compare(0, 15, "content-length:") == 0) length = atol(head.c_str() + 15);
      break;
    case CHUNK_SIZE:
      left = strtoul(head.c_str(), nullptr, 16);
      if (left == 0) complete = true;
      else state = CHUNK_DATA;
      break;
    default:                                            // empty line after a chunk
      state = CHUNK_SIZE;
  }
}

void HttpStream::body(char c) {
  if (c == '\n') {
    if (!tooLong) onLine(line);
    line.clear();
    tooLong = false;
  } else if (c != '\r') {
    if (line.size() < MAX_LINE) line += c;
    else tooLong = true;
  }
}

void HttpStream::finish() {
  if (!line.empty()) body('\n');
}
