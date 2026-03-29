#pragma once

#include "call_frame.h"
#include "value.h"
#include <atomic>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>

namespace lumen {

class VM;

struct Task {
  ObjClosure *closure;
  std::vector<Value> args;
  // Continuation or fiber state could go here for suspension
};

class Worker {
public:
  Worker(int id, VM *vm);
  ~Worker();

  void start();
  void stop();
  void push_task(Task task);
  Task steal_task();

  bool is_busy() const { return busy; }

private:
  int id;
  VM *vm;
  std::thread thread;
  std::deque<Task> queue;
  mutable std::mutex queue_mutex;
  std::atomic<bool> running{false};
  std::atomic<bool> busy{false};

  void run();
};

class Scheduler {
public:
  Scheduler(VM *vm, int num_threads = -1);
  ~Scheduler();

  void start();
  void stop();
  void schedule(Task task);

private:
  VM *vm;
  std::vector<std::unique_ptr<Worker>> workers;
  std::atomic<int> next_worker{0};

  friend class Worker;
};

} // namespace lumen
