#include <elib/circular_buffer.h>
#include <elib/kernel.h>

namespace elib
{
  void on_error(const char*, int, const char*) {}
}

int main()
{
  elib::circular_buffer<int, 4> buf;
  buf.push_back(42);
  elib::kernel::process_all();
  return (buf.size() == 1 && buf.front() == 42) ? 0 : 1;
}
