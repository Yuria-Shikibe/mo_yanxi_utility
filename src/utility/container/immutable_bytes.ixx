export module mo_yanxi.immutable_bytes;

import std;
export import mo_yanxi.referenced_ptr;

export namespace mo_yanxi {
class immutable_bytes final : public referenced_value_atomic {
    std::vector<std::byte> bytes_;
public:
    explicit immutable_bytes(std::vector<std::byte> bytes) : bytes_(std::move(bytes)) {}
    immutable_bytes(const immutable_bytes&) = delete;
    immutable_bytes& operator=(const immutable_bytes&) = delete;
    [[nodiscard]] std::span<const std::byte> view() const noexcept { return bytes_; }
};
}
