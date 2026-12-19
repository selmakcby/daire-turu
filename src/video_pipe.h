// Ham RGB24 kareleri ffmpeg'e borudan verip H.264 MP4 yazar. Diske tek kare yazilmaz.
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace motor {

class VideoPipe {
public:
    VideoPipe(const std::string& path, int width, int height, int fps);
    ~VideoPipe();
    VideoPipe(const VideoPipe&) = delete;
    VideoPipe& operator=(const VideoPipe&) = delete;

    bool isOpen() const { return pipe_ != nullptr; }
    bool write(const std::vector<std::uint8_t>& rgb);
    // ffmpeg'in cikis durumunu dondurur (0 = basarili).
    int close();

private:
    std::FILE* pipe_ = nullptr;
    std::size_t frameBytes_ = 0;
};

}  // namespace motor
