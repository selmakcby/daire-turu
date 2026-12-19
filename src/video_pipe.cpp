#include "video_pipe.h"

#include <csignal>

namespace motor {

namespace {

constexpr int kCrf = 18;           // gorsel olarak kayipsiza yakin
constexpr int kEncoderThreads = 2; // makineyi bogmamak icin

std::string shellQuote(const std::string& text)
{
    std::string quoted = "'";
    for (const char c : text) {
        quoted += (c == '\'') ? std::string("'\\''") : std::string(1, c);
    }
    return quoted + "'";
}

}  // namespace

VideoPipe::VideoPipe(const std::string& path, int width, int height, int fps)
    : frameBytes_(static_cast<std::size_t>(width) * height * 3)
{
    std::signal(SIGPIPE, SIG_IGN);  // ffmpeg duserse yazma hatasi olarak gorulsun
    const std::string command =
        "ffmpeg -hide_banner -loglevel error -y -f rawvideo -pix_fmt rgb24 -s " +
        std::to_string(width) + "x" + std::to_string(height) + " -r " + std::to_string(fps) +
        " -i - -an -c:v libx264 -preset medium -crf " + std::to_string(kCrf) +
        " -threads " + std::to_string(kEncoderThreads) +
        " -pix_fmt yuv420p -movflags +faststart " + shellQuote(path);
    pipe_ = popen(command.c_str(), "w");
}

VideoPipe::~VideoPipe() { close(); }

bool VideoPipe::write(const std::vector<std::uint8_t>& rgb)
{
    if (pipe_ == nullptr || rgb.size() != frameBytes_) {
        return false;
    }
    return std::fwrite(rgb.data(), 1, rgb.size(), pipe_) == rgb.size();
}

int VideoPipe::close()
{
    if (pipe_ == nullptr) {
        return 0;
    }
    const int status = pclose(pipe_);
    pipe_ = nullptr;
    return status;
}

}  // namespace motor
