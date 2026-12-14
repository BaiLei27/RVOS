/**
 * @file DeviceCep.hh
 * @author Swan BaiLei27 (https://github.com/BaiLei27)
 * @brief Device capability concepts shared by the HAL drivers and the type-erased handle.
 *
 * @version 0.1
 * @ref
 * @date 26-12-15-17:39 zte
 *
 * @copyright Copyright (c) 2026 Swan BaiLei27 <SwanBaiLei2Seven@foxmail.com>
 */
#pragma once
#include <concepts>
#include <cstdint>
#include <optional>
#include <string_view>

#include "Drivers/Serial/UartConfig.hh"

namespace cep {

template <typename D>
concept CharReadable= requires(D &d) {
    { d.ReadChar() } -> std::same_as<std::optional<uint8_t>>;
};

template <typename D>
concept CharWritable= requires(D &d, uint8_t c) {
    { d.PutChar(c) } -> std::same_as<int>;
};

template <typename D>
concept BlockDevice= requires(D &d, std::size_t off, void *pBuf, std::size_t len) {
    { d.Read(off, pBuf, len) } -> std::same_as<int>;
    { d.Write(off, pBuf, len) } -> std::same_as<int>;
    { d.Capacity() } -> std::convertible_to<std::size_t>;
};

template <typename D>
concept DeviceLifecycle= requires(D &d) {
    { d.Init() } -> std::same_as<int>;
    { d.Deinit() } -> std::same_as<void>;
    { d.Name() } -> std::convertible_to<std::string_view>;
};

/// Serial port configuration (baud, data bits, parity, flow control).
/// Implement SetConfig / Config on Derived (see Serial CRTP).
template <typename D>
concept SerialConfigurable= requires(D &d, const drv::uart::Config &in, drv::uart::Config &out) {
    { d.SetConfig(in) } -> std::same_as<int>;
    { d.Config(out) } -> std::same_as<int>;
};

template <typename D>
concept CharDevice= CharReadable<D> && CharWritable<D>;

/// Full UART: character stream + serial configuration (typical 16550-class driver).
template <typename D>
concept SerialDevice= DeviceLifecycle<D> && CharDevice<D> && SerialConfigurable<D>;

} // namespace cep
