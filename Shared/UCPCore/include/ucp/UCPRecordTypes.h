#pragma once

#include <cstdint>

namespace ucp::record_type {
// Stable record type identifiers. These values are encrypted inside each record.
constexpr std::uint32_t ProjectManifest = 0x00000001U;
constexpr std::uint32_t ActorTransformOperation = 0x00000100U;
constexpr std::uint32_t ActorComponentOperation = 0x00000101U;
constexpr std::uint32_t LevelStructure = 0x00000200U;
constexpr std::uint32_t AssetDescriptor = 0x00000300U;
constexpr std::uint32_t AssetChunk = 0x00000301U;
constexpr std::uint32_t MaterialDescriptor = 0x00000400U;
constexpr std::uint32_t PhysicsDescriptor = 0x00000500U;
constexpr std::uint32_t AnimationDescriptor = 0x00000600U;
constexpr std::uint32_t BlueprintDescriptor = 0x00000700U;
constexpr std::uint32_t ChangeJournal = 0x00000800U;
constexpr std::uint32_t DependencyIndex = 0x00000900U;
constexpr std::uint32_t ValidationReport = 0x00000A00U;
} // namespace ucp::record_type
