#include <elib/circular_buffer.hpp>
#include <elib/task.hpp>
#include <elib/time/timer.hpp>

namespace elib
{
  void on_error(const char*, int, const char*) {}
}

int main()
{
  elib::circular_buffer<int, 4> buf;
  buf.push_back(42);
  elib::static_task_pool pool{[]() { elib::time::timer::process_timers(); }};
  pool.process_next();
  return (buf.size() == 1 && buf.front() == 42) ? 0 : 1;
}
