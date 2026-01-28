#pragma once

#include <vector>
#include <atomic>

#include "esphome/components/display/display.h"

namespace esphome {
namespace transit_tracker {

class Trip {
  public:
    std::string route_id;
    std::string route_name;
    Color route_color;
    std::string headsign;
    std::string stop_id;           // Stop ID for offset lookup
    time_t arrival_time;           // Adjusted time (with offset applied by server)
    time_t departure_time;         // Adjusted time (with offset applied by server)
    time_t unadjusted_arrival_time;    // Original time (offset reversed)
    time_t unadjusted_departure_time;  // Original time (offset reversed)
    bool is_realtime;
};

class ScheduleState {
  public:
    ScheduleState() {
      // Initialize with buffer_a as active
      active_buffer_.store(&buffer_a_);
      staging_buffer_ = &buffer_b_;
    }

    // Get the current active buffer for reading
    const std::vector<Trip>* get_active_buffer() const {
      return active_buffer_.load(std::memory_order_acquire);
    }

    // Get the staging buffer for writing (should only be called from WebSocket thread)
    std::vector<Trip>* get_staging_buffer() {
      return staging_buffer_;
    }

    // Atomically swap staging buffer to become active (thread-safe)
    void swap_buffers() {
      std::vector<Trip>* old_active = active_buffer_.exchange(staging_buffer_, std::memory_order_acq_rel);
      staging_buffer_ = old_active;
    }

  private:
    std::vector<Trip> buffer_a_;
    std::vector<Trip> buffer_b_;
    std::atomic<std::vector<Trip>*> active_buffer_;
    std::vector<Trip>* staging_buffer_;
};

} // namespace transit_tracker
} // namespace esphome