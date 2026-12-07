#pragma once
// Reads the plain-text scene format described in docs/scene-format.md.

#include <istream>
#include <stdexcept>
#include <string>

#include "scene/Scene.h"

namespace rt {

/// Thrown for malformed scene files. what() reads like a compiler error:
///   "scene.txt:12: expected sphere radius, found 'abc'"
/// line() is 0 for errors not tied to a line, such as a missing file.
class ParseError : public std::runtime_error {
public:
    ParseError(const std::string& source, int line, const std::string& message);
    int line() const { return line_; }

private:
    int line_;
};

/// Parses a scene. `sourceName` is used in error messages only.
/// The returned scene still needs Scene::prepare() before rendering.
Scene parseScene(std::istream& input, const std::string& sourceName = "<input>");

/// Opens and parses a scene file. Throws ParseError (also if unreadable).
Scene loadScene(const std::string& path);

}  // namespace rt
