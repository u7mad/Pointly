#pragma once
#include <array>
#include <charconv>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <utility>

namespace pointly_update {
struct Release {
    std::string version, url, sha256;
    uint64_t size = 0;
};

namespace detail {
using Version = std::array<uint32_t, 3>;
inline bool version(std::string_view s, Version& result) {
    for (unsigned i = 0; i < result.size(); ++i) {
        if (s.empty()) return false;
        const auto n = std::from_chars(s.data(), s.data() + s.size(), result[i]);
        if (n.ec != std::errc{} || (s.front() == '0' && n.ptr != s.data() + 1)) return false;
        s.remove_prefix(n.ptr - s.data());
        if (i < 2) {
            if (s.empty() || s.front() != '.') return false;
            s.remove_prefix(1);
        }
    }
    return s.empty();
}

// Read a bounded GitHub API response without exceptions. Values stay as views
// into the response. Only direct members of the release and each asset count.
struct Json {
    using Fields = std::map<std::string, std::string_view>;
    std::string_view rest;
    char head() const { return rest.empty() ? '\0' : rest.front(); }
    void spaces() {
        while (head() == ' ' || head() == '\r' || head() == '\n' || head() == '\t') rest.remove_prefix(1);
    }
    bool take(char c) {
        if (head() != c) return false;
        rest.remove_prefix(1);
        return true;
    }
    bool string(std::string* value = nullptr) {
        if (!take('"')) return false;
        while (!rest.empty()) {
            if (take('"')) return true;
            unsigned char c = static_cast<unsigned char>(head());
            rest.remove_prefix(1);
            if (c < 32) return false;
            if (c == '\\') {
                if (rest.empty()) return false;
                const char escape = head();
                rest.remove_prefix(1);
                if (escape == 'u') {
                    if (rest.size() < 4) return false;
                    unsigned code = 0;
                    const auto n = std::from_chars(rest.data(), rest.data() + 4, code, 16);
                    if (n.ec != std::errc{} || n.ptr != rest.data() + 4) return false;
                    rest.remove_prefix(4);
                    // Every key and value we act on is ASCII. Keep other
                    // Unicode escapes distinct from valid ASCII substrings.
                    c = code < 128 ? static_cast<unsigned char>(code) : 0xff;
                } else {
                    constexpr std::string_view symbols = "\"\\/bfnrt";
                    const auto index = symbols.find(escape);
                    if (index == symbols.npos) return false;
                    c = "\"\\/\b\f\n\r\t"[index];
                }
            }
            if (value) value->push_back(static_cast<char>(c));
        }
        return false;
    }
    bool digits() {
        const auto before = rest.size();
        while (head() >= '0' && head() <= '9') rest.remove_prefix(1);
        return rest.size() < before;
    }
    bool skip(unsigned depth) {
        if (depth > 24) return false;
        if (head() == '"') return string();
        if (head() == '{') return object(depth, nullptr);
        if (take('[')) {
            spaces();
            if (take(']')) return true;
            do {
                spaces();
                if (!skip(depth + 1)) return false;
                spaces();
            } while (take(','));
            return take(']');
        }
        for (std::string_view literal : {"true", "false", "null"}) {
            if (rest.substr(0, literal.size()) == literal) {
                rest.remove_prefix(literal.size());
                return true;
            }
        }
        take('-');
        if (!take('0') && !digits()) return false;
        if (take('.') && !digits()) return false;
        if (take('e') || take('E')) {
            if (!take('-')) take('+');
            if (!digits()) return false;
        }
        return true;
    }
    bool object(unsigned depth, Fields* fields) {
        spaces();
        if (!take('{')) return false;
        spaces();
        if (take('}')) return true;
        do {
            spaces();
            std::string key;
            if (!string(fields ? &key : nullptr)) return false;
            spaces();
            if (!take(':')) return false;
            spaces();
            const auto before = rest;
            if (!skip(depth + 1)) return false;
            if (fields && (fields->size() >= 256 ||
                !fields->emplace(key, before.substr(0, before.size() - rest.size())).second)) return false;
            spaces();
        } while (take(','));
        return take('}');
    }
    static std::string text(std::string_view raw) {
        Json cursor{raw};
        std::string value;
        if (!cursor.string(&value) || !cursor.rest.empty()) return {};
        return value;
    }
};
} // namespace detail

inline bool isNewer(const std::string& candidate, const std::string& current) {
    detail::Version a{}, b{};
    return detail::version(candidate, a) && detail::version(current, b) && a > b;
}

inline bool parseRelease(const std::string& json, const std::string& assetName, Release& out) {
    using detail::Json;
    if (json.size() > 2 * 1024 * 1024 ||
        (assetName != "Pointly-Setup-x64.exe" && assetName != "Pointly-Setup-ARM64.exe" &&
         assetName != "Pointly-macOS.dmg")) return false;
    Json root{json};
    Json::Fields release;
    if (!root.object(0, &release)) return false;
    root.spaces();
    if (!root.rest.empty() || release["draft"] != "false" || release["prerelease"] != "false" ||
        Json::text(release["published_at"]).empty()) return false;
    const auto tag = Json::text(release["tag_name"]);
    detail::Version parsed{};
    if (tag.empty() || tag[0] != 'v' || !detail::version(std::string_view(tag).substr(1), parsed)) return false;
    const std::string page = "https://github.com/u7mad/Pointly/releases/";
    if (Json::text(release["html_url"]) != page + "tag/" + tag) return false;

    Release found;
    Json assets{release["assets"]};
    if (!assets.take('[')) return false;
    do {
        Json::Fields item;
        if (!assets.object(1, &item)) return false;
        assets.spaces();
        if (Json::text(item["name"]) != assetName) continue;
        if (found.size || Json::text(item["state"]) != "uploaded") return false;
        const auto size = item["size"];
        if (size.empty()) return false;
        const auto n = std::from_chars(size.data(), size.data() + size.size(), found.size);
        if (n.ec != std::errc{} || n.ptr != size.data() + size.size() ||
            !found.size || found.size > 128 * 1024 * 1024) return false;
        const auto digest = Json::text(item["digest"]);
        if (digest.size() != 71 || digest.compare(0, 7, "sha256:") != 0 ||
            digest.find_first_not_of("0123456789abcdef", 7) != std::string::npos) return false;
        found.sha256 = digest.substr(7);
        found.version = tag.substr(1);
        found.url = page + "download/" + tag + "/" + assetName;
        if (Json::text(item["browser_download_url"]) != found.url) return false;
    } while (assets.take(','));
    if (!assets.take(']') || !assets.rest.empty() || !found.size) return false;
    out = std::move(found);
    return true;
}
} // namespace pointly_update
