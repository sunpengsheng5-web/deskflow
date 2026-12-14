/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <chrono>
#include <cstdint>
#include <optional>

// Coalesce absolute positions only after Server has applied deltas and checked screen edges.
class RemoteMotion
{
public:
  using Clock = std::chrono::steady_clock;
  struct Point
  {
    int32_t x;
    int32_t y;
  };

  // Return the delay in seconds until the latest position should be sent.
  double offer(int32_t x, int32_t y, Clock::time_point now)
  {
    m_last = Point{x, y};
    if (!m_due || now >= *m_due)
      return 0.0;
    return std::chrono::duration<double>(*m_due - now).count();
  }

  bool hasPending() const
  {
    return m_last.has_value();
  }

  Point take(Clock::time_point now)
  {
    const auto position = m_last.value();
    m_last.reset();
    m_due = now + kInterval;
    return position;
  }

  void reset()
  {
    m_last.reset();
    m_due.reset();
  }

private:
  static constexpr auto kInterval = std::chrono::milliseconds(8);
  std::optional<Point> m_last;
  std::optional<Clock::time_point> m_due;
};
