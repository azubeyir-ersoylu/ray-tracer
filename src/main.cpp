// Command-line entry point: parses options, builds a scene, renders it and saves a PNG.

#include <cctype>
#include <cerrno>
#include <chrono>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <thread>

#include "camera.h"
#include "scenes.h"
#include "stb/stb_image_write.h"

namespace {

struct options {
    int width = -1;   // -1 = use the scene's default
    int samples = -1;
    int depth = -1;
    int threads = 0;  // 0 = all hardware threads
    std::string scene = "final";
    std::string out;  // empty = images/<scene>.png
    bool help = false;
};

void print_usage(std::ostream& os, const char* program) {
    os << "Usage: " << program << " [options]\n"
       << "\n"
       << "Options:\n"
       << "  --scene NAME    scene to render (default: final)\n"
       << "  --width N       image width in pixels, 16-7680 (default: depends on scene)\n"
       << "  --samples N     samples per pixel, 1-100000 (default: 100)\n"
       << "  --out FILE      output PNG path (default: images/<scene>.png)\n"
       << "  --depth N       maximum ray bounces, 1-1000 (default: 50)\n"
       << "  --threads N     worker threads, 1-1024 (default: all cores)\n"
       << "  -h, --help      show this message\n"
       << "\n"
       << "Scenes:\n";
    for (const auto& s : rt::available_scenes()) {
        os << "  " << s.name;
        for (std::size_t i = s.name.size(); i < 14; ++i) os << ' ';
        os << s.description << '\n';
    }
    os << "\n"
       << "Example:\n"
       << "  " << program << " --scene materials --width 800 --samples 200 --out images/materials.png\n";
}

// Strict integer parsing: the whole string must be a number inside [min, max].
bool parse_int(const std::string& text, int min, int max, int& out) {
    if (text.empty()) return false;
    errno = 0;
    char* end = nullptr;
    const long value = std::strtol(text.c_str(), &end, 10);
    if (errno != 0 || end == text.c_str() || *end != '\0') return false;
    if (value < min || value > max) return false;
    out = static_cast<int>(value);
    return true;
}

// Accepts both "--width 800" and "--width=800". Returns an error message, or "" on success.
std::string parse_args(int argc, char** argv, options& opt) {
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            opt.help = true;
            continue;
        }

        std::string value;
        bool has_value = false;
        const auto eq = arg.find('=');
        if (arg.rfind("--", 0) == 0 && eq != std::string::npos) {
            value = arg.substr(eq + 1);
            arg = arg.substr(0, eq);
            has_value = true;
        }

        const bool known = arg == "--width" || arg == "--samples" || arg == "--scene" ||
                           arg == "--out" || arg == "--depth" || arg == "--threads";
        if (!known) return "unknown option '" + arg + "'";

        if (!has_value) {
            if (i + 1 >= argc) return "missing value for " + arg;
            value = argv[++i];
        }

        if (arg == "--scene") {
            if (value.empty()) return "--scene needs a name";
            opt.scene = value;
        } else if (arg == "--out") {
            if (value.empty()) return "--out needs a file path";
            opt.out = value;
        } else if (arg == "--width") {
            if (!parse_int(value, 16, 7680, opt.width))
                return "--width must be a whole number between 16 and 7680 (got '" + value + "')";
        } else if (arg == "--samples") {
            if (!parse_int(value, 1, 100000, opt.samples))
                return "--samples must be a whole number between 1 and 100000 (got '" + value + "')";
        } else if (arg == "--depth") {
            if (!parse_int(value, 1, 1000, opt.depth))
                return "--depth must be a whole number between 1 and 1000 (got '" + value + "')";
        } else if (arg == "--threads") {
            if (!parse_int(value, 1, 1024, opt.threads))
                return "--threads must be a whole number between 1 and 1024 (got '" + value + "')";
        }
    }
    return "";
}

bool ends_with_png(const std::string& path) {
    if (path.size() < 4) return false;
    std::string ext = path.substr(path.size() - 4);
    for (auto& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return ext == ".png";
}

} // namespace

int main(int argc, char** argv) {
    const char* program = argc > 0 ? argv[0] : "raytracer";

    options opt;
    const std::string error = parse_args(argc, argv, opt);
    if (!error.empty()) {
        std::cerr << "error: " << error << "\n\n";
        print_usage(std::cerr, program);
        return 1;
    }
    if (opt.help) {
        print_usage(std::cout, program);
        return 0;
    }

    rt::scene scene;
    if (!rt::build_scene(opt.scene, scene)) {
        std::cerr << "error: unknown scene '" << opt.scene << "'\n\n";
        print_usage(std::cerr, program);
        return 1;
    }

    if (opt.width > 0) scene.camera.image_width = opt.width;
    if (opt.samples > 0) scene.camera.samples_per_pixel = opt.samples;
    if (opt.depth > 0) scene.camera.max_depth = opt.depth;
    if (opt.out.empty()) opt.out = "images/" + opt.scene + ".png";
    if (!ends_with_png(opt.out)) {
        std::cerr << "error: --out must end in .png (got '" << opt.out << "')\n";
        return 1;
    }

    unsigned threads = opt.threads > 0 ? static_cast<unsigned>(opt.threads)
                                       : std::thread::hardware_concurrency();
    if (threads == 0) threads = 1;

    const rt::camera cam(scene.camera);
    std::cout << "Scene:   " << opt.scene << '\n'
              << "Size:    " << cam.image_width() << " x " << cam.image_height() << '\n'
              << "Samples: " << scene.camera.samples_per_pixel << " per pixel, max depth "
              << scene.camera.max_depth << '\n'
              << "Threads: " << threads << '\n'
              << std::flush;

    const auto start = std::chrono::steady_clock::now();
    const auto pixels = cam.render(scene.world, threads, /*show_progress=*/true);
    const double seconds =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();

    const std::filesystem::path out_path(opt.out);
    if (out_path.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(out_path.parent_path(), ec);
        if (ec) {
            std::cerr << "error: cannot create directory '" << out_path.parent_path().string()
                      << "': " << ec.message() << '\n';
            return 1;
        }
    }

    const int ok = stbi_write_png(opt.out.c_str(), cam.image_width(), cam.image_height(), 3,
                                  pixels.data(), cam.image_width() * 3);
    if (!ok) {
        std::cerr << "error: failed to write '" << opt.out << "'\n";
        return 1;
    }

    std::printf("Done in %.2f s -> %s\n", seconds, opt.out.c_str());
    return 0;
}
