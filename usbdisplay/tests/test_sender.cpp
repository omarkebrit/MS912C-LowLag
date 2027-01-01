/* SPDX-License-Identifier: GPL-2.0-only */
#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "../src/core/macrosilicon.h"
#include "../src/driver/log.h"
#include "../src/driver/sender.h"
#include "testing.h"

using namespace usbdisplay;

/* The sender itself is portable; the production logger is Windows-only.
 * These no-op definitions are linked only into the hardware-free tests. */
namespace usbdisplay {
void Log(const char*, ...) {}
int CurrentLogSlot() { return -1; }
LogSlotScope::LogSlotScope(int slot) : previous_(slot) {}
LogSlotScope::~LogSlotScope() {}
}  // namespace usbdisplay

namespace {
class NoHardware final : public Link {
 public:
  std::string Describe() const override { return "sender queue test"; }
  bool HasPanel() const override { return false; }
  bool StillPresent() const override { return true; }
  bool ControlWrite(const uint8_t*) override { return false; }
  bool ControlRead(uint8_t*) override { return false; }
  bool BulkWrite(const uint8_t*, size_t) override { return false; }
};

}  // namespace

TEST(tracker, sender_requires_a_complete_pair_before_admission) {
  MacroSiliconDevice chip(std::make_unique<NoHardware>());
  FrameSender sender(&chip);
  CHECK(!sender.CanAcquire(2));
  sender.Start();
  CHECK(sender.CanAcquire(2));
  std::vector<uint8_t>* a = sender.Acquire(0);
  std::vector<uint8_t>* b = sender.Acquire(0);
  std::vector<uint8_t>* c = sender.Acquire(0);
  CHECK(a != nullptr);
  CHECK(b != nullptr);
  CHECK(c != nullptr);
  CHECK(sender.CanAcquire(1));
  CHECK(!sender.CanAcquire(2));
  sender.Release(c);
  CHECK(sender.CanAcquire(2));
  sender.Release(b);
  sender.Release(a);
  CHECK(sender.Idle());
  sender.Stop();
  CHECK(!sender.CanAcquire(2));
}

TEST(tracker, sender_zero_wait_does_not_allocate_when_full_or_stopped) {
  MacroSiliconDevice chip(std::make_unique<NoHardware>());
  FrameSender sender(&chip);
  CHECK(sender.Acquire(0) == nullptr);
  sender.Start();
  std::vector<uint8_t>* buffers[kTransferSlots] = {};
  for (size_t i = 0; i < kTransferSlots; ++i) {
    buffers[i] = sender.Acquire(0);
    CHECK(buffers[i] != nullptr);
  }
  CHECK(!sender.CanAcquire(1));
  CHECK(sender.Acquire(0) == nullptr);
  for (auto* buffer : buffers) {
    sender.Release(buffer);
  }
  sender.Stop();
  CHECK(sender.Acquire(0) == nullptr);
}

namespace {
class BlockingLink final : public Link {
 public:
  std::string Describe() const override { return "blocked transfer test"; }
  bool HasPanel() const override { return true; }
  bool StillPresent() const override { return true; }
  bool ControlWrite(const uint8_t*) override { return true; }
  bool ControlRead(uint8_t*) override { return false; }
  bool BulkWrite(const uint8_t*, size_t) override {
    std::unique_lock<std::mutex> lock(mutex_);
    started_ = true;
    cv_.notify_all();
    cv_.wait(lock, [this] { return released_; });
    return true;
  }
  bool AwaitTransfer() {
    std::unique_lock<std::mutex> lock(mutex_);
    return cv_.wait_for(lock, std::chrono::seconds(2),
                        [this] { return started_; });
  }
  void Cancel() override {
    std::lock_guard<std::mutex> lock(mutex_);
    released_ = true;
    cv_.notify_all();
  }

 private:
  std::mutex mutex_;
  std::condition_variable cv_;
  bool started_ = false;
  bool released_ = false;
};
}  // namespace

TEST(page_refresh, only_one_large_region_can_be_queued_at_a_time) {
  auto link = std::make_unique<BlockingLink>();
  BlockingLink* raw = link.get();
  MacroSiliconDevice chip(std::move(link));
  FrameSender sender(&chip);
  sender.Start();
  CHECK(sender.CanAcquire(2, true));
  auto* a = sender.Acquire(0);
  auto* b = sender.Acquire(0);
  CHECK(a != nullptr && b != nullptr);
  if (a && b) {
    sender.Submit(a, 16, true);
    sender.Submit(b, 16, true);
    CHECK(raw->AwaitTransfer());
    CHECK(sender.CanAcquire(2));  // pointer-sized updates still fit
    CHECK(!sender.CanAcquire(2, true));  // no second stale large pair
  }
  raw->Cancel();
  sender.Stop();
}
