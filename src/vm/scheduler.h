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

struct TaskGroup {
  std::atomic<int> pending_tasks{0};
  std::mutex mutex;
  std::condition_variable cv;

  void wait() {
    std::unique_lock<std::mutex> lock(mutex);
    cv.wait(lock, [this] { return pending_tasks.load() == 0; });
  }
};

struct Task {
  ObjClosure *closure;
  std::vector<Value> args;
  TaskGroup *group = nullptr;
};

class Worker {
public:
  Worker(int id, VM *vm);
  ~Worker();

  void start();
  void stop();
  void push_task(Task task) {
    std::lock_guard<std::mutex> lock(queue_mutex);
    queue.push_back(task);
  }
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
  void schedule(Task task) {
    int worker_idx = next_worker.fetch_add(1) % workers.size();
    workers[worker_idx]->push_task(task);
  }

private:
  VM *vm;
  std::vector<std::unique_ptr<Worker>> workers;
  std::atomic<int> next_worker{0};

  friend class Worker;
};

Value spawn(int arg_count, Value *args) {
  if (arg_count < 1 || !args[0].is_obj() ||
      args[0].as_obj()->type != ObjType::CLOSURE) {
    return NilValue();
  }
  ObjClosure *closure = static_cast<ObjClosure *>(args[0].as_obj());
  std::vector<Value> fargs;
  for (int i = 1; i < arg_count; ++i)
    fargs.push_back(args[i]);
  // vm->scheduler->schedule({closure, fargs});
  return NilValue(); // Placeholder for actual schedule
}

} // namespace lumen
