// Reads an HTTP/1.1 response as it arrives and hands out the body line by line.
// Copes with chunked transfer and with data cut at any point.
#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

class HttpStream {
public:
  explicit HttpStream(std::function<void(const std::string &line)> onLine) : onLine(onLine) {}
  void feed(const uint8_t *data, size_t length);
  void finish();                      // hands out a last line without line end
  int status = 0;                     // 200, 401, ... once known
  bool complete = false;              // the whole body has arrived

private:
  static const size_t MAX_LINE = 4096;
  enum { STATUS, HEADERS, CHUNK_SIZE, CHUNK_DATA, CHUNK_END, PLAIN } state = STATUS;
  std::function<void(const std::string &line)> onLine;
  std::string head;                   // status, header or chunk size line
  std::string line;                   // body line
  bool tooLong = false;
  bool chunked = false;
  long length = -1;                   // Content-Length, -1 when unknown
  size_t left = 0;                    // bytes left in this chunk

  void headLine();
  void body(char c);
};
