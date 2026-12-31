// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#include <hivedb/plugin.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <tuple>
#include <vector>

namespace {
using Tick = hivedb_plugin_tick_v1;
using Query = hivedb_as_of_query_v1;

// The median of each sorted subrange stores the earliest arrival anywhere
// in that subtree. A query can skip an entire invisible range in one step.
class Index {
  struct Node {
    const Tick *tick;
    std::uint64_t earliest;
  };
  std::vector<Node> nodes_;

  std::uint64_t build(std::size_t first, std::size_t end) noexcept {
    if (first == end)
      return UINT64_MAX;
    const auto mid = first + (end - first) / 2;
    auto &node = nodes_[mid];
    node.earliest = std::min({node.tick->arrival_seq, build(first, mid), build(mid + 1, end)});
    return node.earliest;
  }

  const Tick *find(const Query &q, std::size_t first, std::size_t end) const noexcept {
    if (first == end)
      return nullptr;
    const auto mid = first + (end - first) / 2;
    const auto &node = nodes_[mid];
    if (node.earliest > q.known_through)
      return nullptr;
    if (node.tick->exchange_ns <= q.exchange_ns) {
      // Rightmost visible key wins, including the latest arrival on a tie.
      if (auto *newer = find(q, mid + 1, end))
        return newer;
      if (node.tick->arrival_seq <= q.known_through)
        return node.tick;
    }
    return find(q, first, mid);
  }

public:
  explicit Index(const hivedb_plugin_snapshot_v1 &source) {
    nodes_.reserve(static_cast<std::size_t>(source.count));
    for (std::size_t i = 0; i < source.count; ++i)
      nodes_.push_back({source.rows + i, 0});
    std::sort(nodes_.begin(), nodes_.end(), [](const Node &a, const Node &b) {
      return std::tie(a.tick->exchange_ns, a.tick->arrival_seq) <
             std::tie(b.tick->exchange_ns, b.tick->arrival_seq);
    });
    build(0, nodes_.size());
  }

  const Tick *as_of(const Query &q) const noexcept {
    const auto *row = find(q, 0, nodes_.size());
    // Unsigned subtraction covers the full signed timestamp interval.
    if (row &&
        static_cast<std::uint64_t>(q.exchange_ns) - static_cast<std::uint64_t>(row->exchange_ns) <=
            q.max_age_ns)
      return row;
    return nullptr;
  }
};

int32_t HIVEDB_PLUGIN_CALL create(const hivedb_plugin_snapshot_v1 *source, void **out) noexcept {
  if (!out)
    return HIVEDB_PLUGIN_ERROR;
  *out = nullptr;
  if (!source || source->size != sizeof(*source) ||
      (source->format != HIVEDB_PLUGIN_D01 && source->format != HIVEDB_PLUGIN_D02) ||
      (source->count && !source->rows) || source->count > SIZE_MAX / sizeof(Tick))
    return HIVEDB_PLUGIN_ERROR;
  try {
    *out = new Index(*source);
    return HIVEDB_PLUGIN_OK;
  } catch (...) {
    return HIVEDB_PLUGIN_ERROR;
  }
}

int32_t HIVEDB_PLUGIN_CALL invoke(void *context, const void *input, void *output) noexcept {
  if (!context || !input || !output)
    return HIVEDB_PLUGIN_ERROR;
  Query q;
  std::memcpy(&q, input, sizeof(q));
  const auto *row = static_cast<const Index *>(context)->as_of(q);
  if (!row)
    return HIVEDB_PLUGIN_EMPTY;
  std::memcpy(output, row, sizeof(*row));
  return HIVEDB_PLUGIN_OK;
}

void HIVEDB_PLUGIN_CALL destroy(void *context) noexcept { delete static_cast<Index *>(context); }
} // namespace

extern "C" HIVEDB_PLUGIN_EXPORT const hivedb_plugin_descriptor_v1 *HIVEDB_PLUGIN_CALL
hivedb_plugin_query_v1() noexcept {
  static constexpr hivedb_plugin_descriptor_v1 descriptor{sizeof(hivedb_plugin_descriptor_v1),
                                                          HIVEDB_PLUGIN_ABI_V1,
                                                          HIVEDB_PLUGIN_CORE_V010,
                                                          HIVEDB_PLUGIN_READ_ONLY,
                                                          HIVEDB_PLUGIN_D01 | HIVEDB_PLUGIN_D02,
                                                          sizeof(Query),
                                                          sizeof(Tick),
                                                          0,
                                                          HIVEDB_AS_OF_V1,
                                                          "indexed",
                                                          create,
                                                          invoke,
                                                          destroy};
  return &descriptor;
}
