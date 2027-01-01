#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Core/Update.hpp"
#include <cassert>
#include <iostream>

using namespace pointly_update;

static std::string replace(std::string original, const std::string& from, const std::string& to) {
    const auto pos = original.find(from);
    assert(pos != std::string::npos);
    return original.replace(pos, from.size(), to);
}

int main() {
    assert(isNewer("1.10.0", "1.9.99"));
    assert(isNewer("2.0.0", "1.99.99"));
    assert(isNewer("1.4.1", "1.4.0"));
    assert(!isNewer("1.4.0", "1.4.0"));
    assert(!isNewer("1.9.0", "1.10.0"));
    for (auto bad : {"", "v1.2.3", "1.2", "1.2.", "-1.0.0", "01.2.3", "1.2.3-beta",
                     "1.2.3 ", "1.2.3.0", "4294967296.0.0", "../2.0.0"}) {
        assert(!isNewer(bad, "0.0.0"));
        assert(!isNewer("3.0.0", bad));
    }
    const std::string x64 = "Pointly-Setup-x64.exe", arm = "Pointly-Setup-ARM64.exe";
    const std::string digest(64, 'c');
    const auto asset = [&](const std::string& name) {
        return R"({"name":")" + name + R"(","state":"uploaded","digest":"sha256:)" + digest +
               R"(","size":12345,"browser_download_url":"https://github.com/u7mad/Pointly/releases/download/v1.10.0/)" +
               name + R"("})";
    };
    // Ignore text in release notes, uploaders and unrelated assets.
    const std::string json =
        R"({"body":"\"tag_name\":\"v4.0.0\"","author":{"draft":true,"assets":[{}]},)"
        R"("draft":false,"prerelease":false,"published_at":"2026-12-31T21:00:00Z",)"
        R"("tag_name":"v1.10.0","html_url":"https://github.com/u7mad/Pointly/releases/tag/v1.10.0",)"
        R"("assets":[{"name":"sample.png","digest":null}, )" +
        asset(x64) + ", " + asset(arm) + " ] }\n";
    Release out;
    assert(parseRelease(json, x64, out));
    assert(out.version == "1.10.0" && out.size == 12345 && out.sha256 == digest);
    assert(out.url == "https://github.com/u7mad/Pointly/releases/download/v1.10.0/" + x64);
    assert(parseRelease(json, arm, out));
    assert(out.url == "https://github.com/u7mad/Pointly/releases/download/v1.10.0/" + arm);
    assert(!parseRelease(json, "Pointly-macOS.dmg", out));
    assert(!parseRelease(json, "../Pointly-Setup-x64.exe", out));
    assert(parseRelease(replace(json, "12345", "134217728"), x64, out));
    auto reject = [&](const std::string& malformed) {
        assert(!parseRelease(malformed, x64, out));
    };
    for (auto bad : {"0", "-1", "134217729", "18446744073709551616", "1.0", "1e3", "\"1\"", "null"})
        reject(replace(json, "12345", bad));
    for (auto bad : {std::string("sha256:0123"), "sha256:" + std::string(64, 'g'), "sha1:" + digest})
        reject(replace(json, "sha256:" + digest, bad));
    for (auto bad : {"http://github.com", "https://github.com.example", "https://example.org"})
        reject(replace(json, asset(x64), replace(asset(x64), "https://github.com", bad)));
    reject(replace(json, "u7mad/Pointly", "other/Pointly"));
    reject(replace(json, "download/v1.10.0", "download/v1.9.0"));
    reject(replace(json, "uploaded", "pending"));
    reject(replace(json, "2026-12-31T21:00:00Z", ""));
    reject(replace(json, "v1.10.0", "v1.10.0-beta"));
    reject(replace(json, "false", "true"));
    reject(replace(json, "\"prerelease\":false", "\"prerelease\":true"));
    reject(replace(json, "\"draft\":false", R"("draft":true,"dr\u0061ft":false)"));
    reject(replace(json, "\"draft\":false,", ""));
    reject(replace(json, asset(x64), asset(x64) + "," + asset(x64)));
    reject(replace(json, asset(x64), "{\"nested\":" + asset(x64) + "}"));
    reject(json + "false");
    reject(json.substr(0, json.size() - 2));
    reject(std::string(2 * 1024 * 1024, ' ') + json);
    reject(replace(json, "null", std::string(32, '[') + "0" + std::string(32, ']')));
    std::cout << "Updates: version ordering, architecture, release eligibility, URLs, sizes and digests passed.\n";
}
