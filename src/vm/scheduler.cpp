#include "scheduler.h"
#include "vm.h"
#include <iostream>

namespace lumen {

static thread_local Worker *current_worker = nullptr;

Worker::Worker(int id, VM *vm) : id(id), vm(vm) {
  registers.reserve(256 * 256);
}

Worker::~Worker() { stop(); }

void Worker::start() {
  running = true;
  thread = std::thread(&Worker::run, this);
}

void Worker::stop() {
  running = false;
  if (thread.joinable()) {
    thread.join();
  }
}

void Worker::push_task(Task task) {
  std::lock_guard<std::mutex> lock(queue_mutex);
  queue.push_back(std::move(task));
}

Task Worker::steal_task() {
  std::lock_guard<std::mutex> lock(queue_mutex);
  if (queue.empty())
    return {nullptr, {}};
  Task task = std::move(queue.front());
  queue.pop_front();
  return task;
}

void Worker::run() {
  current_worker = this;
  while (running) {
    Task task;
    {
      std::lock_guard<std::mutex> lock(queue_mutex);
      if (!queue.empty()) {
        task = std::move(queue.front());
        queue.pop_front();
      }
    }

    if (task.closure) {
      busy = true;
      // Bytecode execution logic would go here, calling VM executor.
      // For now, it's a stub to demonstrate scheduling logic.
      busy = false;
    } else {
      // Idle: wait a bit or try to steal
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
  }
}

Scheduler::Scheduler(VM *vm, int num_threads) : vm(vm) {
  if (num_threads == -1) {
    num_threads = std::thread::hardware_concurrency();
  }
  for (int i = 0; i < num_threads; ++i) {
    workers.push_back(std::make_unique<Worker>(i, vm));
  }
}

Scheduler::~Scheduler() { stop(); }

void Scheduler::start() {
  for (auto &w : workers) {
    w->start();
  }
}

void Scheduler::stop() {
  for (auto &w : workers) {
    w->stop();
  }
}

void Scheduler::schedule(Task task) {
  // Round-robin for now
  int w_idx = next_worker.fetch_add(1) % workers.size();
  workers[w_idx]->push_task(std::move(task));
}

} // namespace lumen
