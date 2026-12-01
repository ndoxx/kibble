#include "kibble/filesystem/serialization/stream_serializer.h"

namespace kb
{

constexpr uint32_t k_ser_version_tag = 0x53524556;

StreamSerializer::StreamSerializer(std::ostream& stream) : stream_(stream)
{
}

bool StreamSerializer::write_version(uint32_t version)
{
    // Write tag first
    if (!write(k_ser_version_tag))
    {
        return false;
    }
    // Write version info
    if (!write(version))
    {
        return false;
    }
    return true;
}

StreamDeserializer::StreamDeserializer(std::istream& stream) : stream_(stream)
{
}

void StreamDeserializer::measure_end()
{
    end_pos_ = k_end_unknown;

    const std::streampos pos = stream_.tellg();
    if (pos == std::streampos(-1))
    {
        return;
    }

    stream_.seekg(0, std::ios::end);
    const std::streampos end = stream_.tellg();
    stream_.seekg(pos);
    if (!stream_.good())
    {
        // Seeking is not supported: restore the stream and leave the size unknown
        stream_.clear();
        return;
    }
    if (end != std::streampos(-1))
    {
        end_pos_ = std::streamoff(end);
    }
}

bool StreamDeserializer::can_read(uint64_t count, size_t element_size)
{
    if (!stream_.good())
    {
        return false;
    }
    if (end_pos_ == k_end_unmeasured)
    {
        measure_end();
    }
    if (end_pos_ == k_end_unknown)
    {
        return true;
    }

    const std::streampos pos = stream_.tellg();
    if (pos == std::streampos(-1))
    {
        return false;
    }

    const uint64_t remaining = std::streamoff(pos) < end_pos_ ? uint64_t(end_pos_ - std::streamoff(pos)) : 0;
    const uint64_t unit = element_size == 0 ? 1 : element_size;
    if (count > remaining / unit)
    {
        stream_.setstate(std::ios::failbit);
        return false;
    }
    return true;
}

bool StreamDeserializer::read_version(uint32_t& version)
{
    // Save current position
    auto current_pos = stream_.tellg();
    uint32_t ver_tag;
    if (read(ver_tag) && ver_tag == k_ser_version_tag)
    {
        // Magic number found, read version
        return read(version);
    }
    else
    {
        // Reset position to where we started
        stream_.clear();
        stream_.seekg(current_pos);
    }
    // Magic number not found, assume legacy format
    version = 0;
    return true;
}

} // namespace kb