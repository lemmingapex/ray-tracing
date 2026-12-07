// raytrace: command-line front end.
//
// See README.md.

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>

#include "render/Renderer.h"
#include "scene/SceneParser.h"

namespace {

constexpr const char* kUsage = R"(Usage: raytrace [options] [scene.txt]

Renders a scene file to a PNG image. With no scene file, reads input.txt and
writes output.png. Otherwise the image is written next to the scene,
e.g. scenes/foo.txt -> scenes/foo.png.

Options:
  -o, --output FILE        Output PNG file; .png is added if missing
  -r, --resolution WxH     Override the scene's resolution, e.g. 256x256
  -a, --aa N               Anti-aliasing: N x N rays per pixel (default 1)
  -d, --depth N            Max bounces off mirrors and through glass (default 5)
  -s, --shadow-rays N      Shadow rays per light with a radius (default 16)
  -m, --mode MODE          What to render (default full):
                             flat     visible object's color, no lighting
                             local    Phong lighting, no shadows
                             full     lighting, shadows and reflections
                             normals  surface normals as colors
                             depth    distance from the eye as grey
  -j, --threads N          Worker threads (default: all CPU cores)
  -q, --quiet              Print nothing on success
  -h, --help               Show this help
)";

struct Arguments {
    std::string input = "input.txt";
    std::string output;
    int width = 0, height = 0;  // 0 = use the scene's resolution
    rt::RenderOptions render;
    bool quiet = false;
};

[[noreturn]] void usageError(const std::string& message) {
    std::cerr << "raytrace: " << message << "\nTry 'raytrace --help'.\n";
    std::exit(1);
}

int parsePositiveInt(const std::string& text, const std::string& option) {
    char* end = nullptr;
    const long value = std::strtol(text.c_str(), &end, 10);
    if (end == text.c_str() || *end != '\0' || value < 1 || value > 1'000'000) {
        usageError(option + " expects a positive whole number, got '" + text + "'");
    }
    return static_cast<int>(value);
}

int parseNonNegativeInt(const std::string& text, const std::string& option) {
    return text == "0" ? 0 : parsePositiveInt(text, option);
}

bool endsWithPng(const std::string& path) {
    if (path.size() < 4) return false;
    std::string ext = path.substr(path.size() - 4);
    for (char& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return ext == ".png";
}

Arguments parseArguments(int argc, char** argv) {
    Arguments args;
    bool haveInput = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto value = [&]() -> std::string {
            if (i + 1 >= argc) usageError(arg + " needs a value");
            return argv[++i];
        };

        if (arg == "-h" || arg == "--help") {
            std::cout << kUsage;
            std::exit(0);
        } else if (arg == "-o" || arg == "--output") {
            args.output = value();
        } else if (arg == "-r" || arg == "--resolution") {
            const std::string v = value();
            const auto x = v.find_first_of("xX");
            if (x == std::string::npos) usageError("--resolution expects WxH, e.g. 512x512");
            args.width = parsePositiveInt(v.substr(0, x), arg);
            args.height = parsePositiveInt(v.substr(x + 1), arg);
        } else if (arg == "-a" || arg == "--aa") {
            args.render.samplesPerAxis = parsePositiveInt(value(), arg);
        } else if (arg == "-d" || arg == "--depth") {
            args.render.maxDepth = parseNonNegativeInt(value(), arg);
        } else if (arg == "-s" || arg == "--shadow-rays") {
            args.render.shadowSamples = parsePositiveInt(value(), arg);
        } else if (arg == "-m" || arg == "--mode") {
            const std::string v = value();
            if (!rt::parseRenderMode(v, args.render.mode)) usageError("unknown mode '" + v + "'");
        } else if (arg == "-j" || arg == "--threads") {
            args.render.threads = parsePositiveInt(value(), arg);
        } else if (arg == "-q" || arg == "--quiet") {
            args.quiet = true;
        } else if (!arg.empty() && arg[0] == '-') {
            usageError("unknown option '" + arg + "'");
        } else if (haveInput) {
            usageError("only one scene file may be given");
        } else {
            args.input = arg;
            haveInput = true;
        }
    }

    if (args.output.empty()) {
        if (!haveInput) {
            args.output = "output.png";
        } else {
            // Replace the extension (if any) of the file name with .png.
            const auto slash = args.input.find_last_of("/\\");
            const auto dot = args.input.find_last_of('.');
            const bool hasExtension = dot != std::string::npos && (slash == std::string::npos || dot > slash);
            args.output = (hasExtension ? args.input.substr(0, dot) : args.input) + ".png";
        }
    } else if (!endsWithPng(args.output)) {
        args.output += ".png";
    }
    return args;
}

}  // namespace

int main(int argc, char** argv) {
    const Arguments args = parseArguments(argc, argv);

    rt::Scene scene;
    try {
        scene = rt::loadScene(args.input);
    } catch (const rt::ParseError& e) {
        std::cerr << e.what() << '\n';
        return 2;
    }
    if (args.width > 0) {
        scene.width = args.width;
        scene.height = args.height;
    }
    scene.prepare();

    rt::RenderStats stats;
    rt::Image image(1, 1);
    try {
        image = rt::render(scene, args.render, &stats);
    } catch (const std::exception& e) {
        std::cerr << "raytrace: " << e.what() << '\n';
        return 4;
    }

    if (!image.writePNG(args.output)) {
        std::cerr << "raytrace: cannot write " << args.output << '\n';
        return 3;
    }

    if (!args.quiet) {
        std::fprintf(stderr, "%s -> %s  %dx%d, %zu primitives, %zu lights, %.3fs, %d threads, %.2f Mrays/s\n",
                     args.input.c_str(), args.output.c_str(), scene.width, scene.height, scene.primitives.size(),
                     scene.lights.size(), stats.seconds, stats.threadsUsed,
                     stats.seconds > 0 ? static_cast<double>(stats.totalRays()) / stats.seconds / 1e6 : 0.0);
    }
    return 0;
}
