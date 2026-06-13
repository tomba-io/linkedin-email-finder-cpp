// LinkedIn Email Finder — C++17. Uses the system `curl` for HTTPS, so it
// builds with no external libraries.
// Resolves the email behind a LinkedIn URL via Tomba /linkedin, then MASKS it.
// Valid-only: prints a result ONLY when the email is verified `valid`.
//
//   c++ -std=c++17 -O2 -o linkedin-email-finder linkedin_email_finder.cpp
//   ./linkedin-email-finder https://www.linkedin.com/in/alex-maccaw-ab592978
//   cat examples/linkedin-urls.txt | ./linkedin-email-finder
#include <array>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <regex>
#include <string>
#include <vector>
#include <unistd.h>

namespace fs = std::filesystem;

static const std::string API = "https://api.tomba.io/v1/linkedin";
static const std::string UA = "linkedin-email-finder/0.1.0 (+https://github.com/tomba-io)";

static std::string trim(const std::string &s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

// .env autoload: walk up from CWD, set-if-absent (env wins).
static void load_dotenv() {
    std::error_code ec;
    fs::path dir = fs::current_path(ec);
    if (ec) return;
    for (;;) {
        fs::path p = dir / ".env";
        if (fs::is_regular_file(p, ec)) {
            std::ifstream f(p);
            std::string raw;
            while (std::getline(f, raw)) {
                std::string line = trim(raw);
                if (line.empty() || line[0] == '#') continue;
                auto eq = line.find('=');
                if (eq == std::string::npos) continue;
                std::string k = trim(line.substr(0, eq));
                std::string v = trim(line.substr(eq + 1));
                if (v.size() >= 2 && (v.front() == '"' || v.front() == '\'') && v.front() == v.back())
                    v = v.substr(1, v.size() - 2);
                if (!getenv(k.c_str())) setenv(k.c_str(), v.c_str(), 0); // 0 = env wins
            }
            return;
        }
        if (!dir.has_parent_path() || dir.parent_path() == dir) return;
        dir = dir.parent_path();
    }
}

static std::string mask(const std::string &email) {
    auto at = email.rfind('@');
    if (at == std::string::npos) return email;
    std::string local = email.substr(0, at);
    std::string domain = email.substr(at + 1);
    if (local.size() <= 2) return local + "@" + domain;
    std::string out;
    out += local.front();
    for (size_t i = 0; i + 2 < local.size(); i++) out += "•"; // bullet
    out += local.back();
    return out + "@" + domain;
}

static std::optional<std::string> extract_str(const std::string &json, const std::string &key) {
    std::regex re("\"" + key + "\"\\s*:\\s*\"((?:[^\"\\\\]|\\\\.)*)\"");
    std::smatch m;
    if (std::regex_search(json, m, re)) {
        std::string v = m[1].str();
        v = std::regex_replace(v, std::regex("\\\\/"), "/");
        return v;
    }
    return std::nullopt;
}

static std::optional<long> extract_num(const std::string &json, const std::string &key) {
    std::regex re("\"" + key + "\"\\s*:\\s*(-?\\d+)");
    std::smatch m;
    if (std::regex_search(json, m, re)) return std::stol(m[1].str());
    return std::nullopt;
}

static std::string json_escape(const std::string &s) {
    std::string o;
    for (char c : s) {
        switch (c) {
            case '"': o += "\\\""; break;
            case '\\': o += "\\\\"; break;
            case '\n': o += "\\n"; break;
            case '\r': o += "\\r"; break;
            case '\t': o += "\\t"; break;
            default: o += c;
        }
    }
    return o;
}

static std::string field(const std::string &key, const std::optional<std::string> &val) {
    if (!val || val->empty()) return "\"" + key + "\":null";
    return "\"" + key + "\":\"" + json_escape(*val) + "\"";
}

static std::string shq(const std::string &in) {
    std::string out = "'";
    for (char c : in) {
        if (c == '\'') out += "'\\''";
        else out += c;
    }
    return out + "'";
}

static std::string http_get(const std::string &url, const std::string &key, const std::string &secret) {
    std::string cmd = "curl -sG " + shq(API) +
        " --data-urlencode " + shq("url=" + url) +
        " -H " + shq("X-Tomba-Key: " + key) +
        " -H " + shq("X-Tomba-Secret: " + secret) +
        " -H " + shq("User-Agent: " + UA) +
        " -H " + shq("Accept: application/json") +
        " --max-time 30";
    std::string body;
    FILE *fp = popen(cmd.c_str(), "r");
    if (!fp) return body;
    std::array<char, 8192> buf{};
    size_t n;
    while ((n = fread(buf.data(), 1, buf.size(), fp)) > 0) body.append(buf.data(), n);
    pclose(fp);
    return body;
}

static std::optional<std::string> find(const std::string &url, const std::string &key, const std::string &secret) {
    std::string body = http_get(url, key, secret);
    auto dpos = body.find("\"data\"");
    std::string data = dpos == std::string::npos ? body : body.substr(dpos);

    std::string email = extract_str(data, "email").value_or("");
    std::string name = extract_str(data, "full_name").value_or("");
    if (name.empty())
        name = trim(extract_str(data, "first_name").value_or("") + " " + extract_str(data, "last_name").value_or(""));
    auto company = extract_str(data, "company");
    auto position = extract_str(data, "position");
    auto score = extract_num(data, "score");
    auto status = extract_str(data, "status");
    bool found = !email.empty();

    // Valid-only: return nullopt (skipped) unless the email is verified `valid`.
    if (!(found && status.has_value() && *status == "valid")) return std::nullopt;

    std::string s = "{";
    s += field("linkedin", url) + ",";
    s += std::string("\"found\":") + (found ? "true" : "false") + ",";
    s += field("email", found ? std::optional<std::string>(mask(email)) : std::nullopt) + ",";
    s += field("name", name.empty() ? std::nullopt : std::optional<std::string>(name)) + ",";
    s += field("company", company) + ",";
    s += field("position", position) + ",";
    s += std::string("\"score\":") + (score ? std::to_string(*score) : "null") + ",";
    s += field("status", status);
    return s + "}";
}

int main(int argc, char **argv) {
    load_dotenv();
    const char *k = getenv("TOMBA_KEY");
    const char *se = getenv("TOMBA_SECRET");
    std::string key = k ? trim(k) : "";
    std::string secret = se ? trim(se) : "";
    if (key.empty() || secret.empty()) {
        std::cerr << "error: TOMBA_KEY and TOMBA_SECRET must be set (env or .env). Get a free key at https://app.tomba.io\n";
        return 1;
    }
    std::vector<std::string> urls;
    for (int i = 1; i < argc; i++) urls.emplace_back(argv[i]);
    if (urls.empty() && !isatty(0)) {
        std::string line;
        while (std::getline(std::cin, line)) {
            line = trim(line);
            if (!line.empty()) urls.push_back(line);
        }
    }
    if (urls.empty()) {
        std::cerr << "usage: linkedin-email-finder <linkedin-url> [...]  (or pipe URLs on stdin)\n";
        return 1;
    }
    // Valid-only: print a result ONLY when the email is verified `valid`.
    for (const auto &u : urls) {
        auto line = find(u, key, secret);
        if (line) std::cout << *line << "\n";
        else std::cerr << "# no valid email for " << u << "\n";
    }
    return 0;
}
