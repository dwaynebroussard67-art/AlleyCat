// ALLEY CAT -- playable harness.
//
// A dependency-free HTTP server that drives the REAL gameplay core (the same
// translation units Unreal compiles) and serves a browser front-end. This
// exists so the systems bible can be PLAYED and falsified without an engine
// install; it is not the shipping client.
#include "../Core/Story.h"

#include <arpa/inet.h>
#include <cstring>
#include <mutex>
#include <netinet/in.h>
#include <sstream>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

#include <cstdio>
#include <fstream>
#include <map>

namespace {

std::mutex g_lock;
std::map<std::string, ac::Session> g_sessions;

std::string JsonEscape(const std::string& s) {
    std::string o;
    o.reserve(s.size() + 16);
    for (char c : s) {
        switch (c) {
            case '"': o += "\\\""; break;
            case '\\': o += "\\\\"; break;
            case '\n': o += "\\n"; break;
            case '\r': break;
            case '\t': o += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                    o += buf;
                } else {
                    o += c;
                }
        }
    }
    return o;
}

std::string JsonArray(const std::vector<std::string>& v) {
    std::string o = "[";
    for (size_t i = 0; i < v.size(); ++i) {
        if (i) o += ",";
        o += "\"" + JsonEscape(v[i]) + "\"";
    }
    return o + "]";
}

const char* KindName(ac::EBeatKind k) {
    switch (k) {
        case ac::EBeatKind::Narration: return "narration";
        case ac::EBeatKind::Route: return "route";
        case ac::EBeatKind::Talk: return "talk";
        case ac::EBeatKind::NameOffer: return "name";
        case ac::EBeatKind::Nine: return "nine";
        case ac::EBeatKind::Cornered: return "cornered";
        case ac::EBeatKind::Finale: return "finale";
        default: return "end";
    }
}

std::string FrameJson(const ac::Frame& f) {
    std::ostringstream os;
    os << "{";
    os << "\"chapter\":" << f.chapter;
    os << ",\"chapterTitle\":\"" << JsonEscape(f.chapter_title) << "\"";
    os << ",\"district\":\"" << JsonEscape(f.district) << "\"";
    os << ",\"kind\":\"" << KindName(f.kind) << "\"";
    os << ",\"speaker\":\"" << JsonEscape(f.speaker) << "\"";
    os << ",\"lines\":" << JsonArray(f.lines);
    os << ",\"options\":[";
    for (size_t i = 0; i < f.options.size(); ++i) {
        if (i) os << ",";
        os << "{\"id\":\"" << JsonEscape(f.options[i].id) << "\",";
        os << "\"label\":\"" << JsonEscape(f.options[i].label) << "\",";
        os << "\"hint\":\"" << JsonEscape(f.options[i].hint) << "\"}";
    }
    os << "]";
    os << ",\"momentum\":\"" << f.momentum << "\"";
    os << ",\"chain\":" << f.chain;
    os << ",\"read\":\"" << f.collar_read << "\"";
    os << ",\"yield\":" << f.info_yield;
    os << ",\"etched\":" << JsonArray(f.etched);
    os << ",\"unetched\":" << f.unetched;
    os << ",\"scars\":" << f.scars;
    os << ",\"voice\":\"" << f.voice << "\"";
    os << ",\"cornered\":" << (f.cornered ? "true" : "false");
    os << ",\"montage\":" << JsonArray(f.montage);
    os << ",\"montageBlack\":" << (f.montage_black ? "true" : "false");
    os << ",\"ending\":\"" << f.ending << "\"";
    os << ",\"endingText\":\"" << JsonEscape(f.ending_text) << "\"";
    os << ",\"stayProgress\":" << f.stay_progress;
    os << ",\"over\":" << (f.over ? "true" : "false");
    os << "}";
    return os.str();
}

std::string UrlDecode(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%' && i + 2 < s.size()) {
            o += static_cast<char>(std::stoi(s.substr(i + 1, 2), nullptr, 16));
            i += 2;
        } else if (s[i] == '+') {
            o += ' ';
        } else {
            o += s[i];
        }
    }
    return o;
}

std::map<std::string, std::string> ParseQuery(const std::string& q) {
    std::map<std::string, std::string> out;
    std::istringstream is(q);
    std::string kv;
    while (std::getline(is, kv, '&')) {
        const size_t eq = kv.find('=');
        if (eq == std::string::npos) continue;
        out[kv.substr(0, eq)] = UrlDecode(kv.substr(eq + 1));
    }
    return out;
}

std::string ReadFile(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return "";
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

void Send(int fd, const std::string& status, const std::string& ctype,
          const std::string& body) {
    std::ostringstream os;
    os << "HTTP/1.1 " << status << "\r\n"
       << "Content-Type: " << ctype << "\r\n"
       << "Content-Length: " << body.size() << "\r\n"
       << "Cache-Control: no-store\r\n"
       << "Access-Control-Allow-Origin: *\r\n"
       << "Connection: close\r\n\r\n"
       << body;
    const std::string out = os.str();
    ssize_t sent = 0;
    while (sent < static_cast<ssize_t>(out.size())) {
        const ssize_t n = send(fd, out.data() + sent, out.size() - sent, MSG_NOSIGNAL);
        if (n <= 0) break;
        sent += n;
    }
}

std::string g_web_root = ".";

void Handle(int fd) {
    std::string req;
    char buf[8192];
    const ssize_t n = recv(fd, buf, sizeof(buf) - 1, 0);
    if (n <= 0) { close(fd); return; }
    buf[n] = '\0';
    req = buf;

    std::istringstream is(req);
    std::string method, target;
    is >> method >> target;

    std::string path = target;
    std::string query;
    const size_t qm = target.find('?');
    if (qm != std::string::npos) {
        path = target.substr(0, qm);
        query = target.substr(qm + 1);
    }
    const auto params = ParseQuery(query);

    auto sid = params.find("sid");
    const std::string session_id = sid != params.end() ? sid->second : "default";

    if (path == "/api/state" || path == "/api/new" || path == "/api/choose" ||
        path == "/api/wait") {
        std::lock_guard<std::mutex> lk(g_lock);
        if (path == "/api/new" || g_sessions.find(session_id) == g_sessions.end()) {
            g_sessions[session_id] = ac::Session();
            g_sessions[session_id].Start();
        }
        ac::Session& s = g_sessions[session_id];

        if (path == "/api/choose") {
            auto it = params.find("id");
            s.Choose(it != params.end() ? it->second : "");
        } else if (path == "/api/wait") {
            auto it = params.find("dt");
            s.Wait(it != params.end() ? std::stof(it->second) : 0.1f);
        }
        Send(fd, "200 OK", "application/json", FrameJson(s.Current()));
        close(fd);
        return;
    }

    if (path == "/" || path == "/index.html") {
        const std::string html = ReadFile(g_web_root + "/index.html");
        if (html.empty()) {
            Send(fd, "500 Internal Server Error", "text/plain", "index.html missing");
        } else {
            Send(fd, "200 OK", "text/html; charset=utf-8", html);
        }
        close(fd);
        return;
    }

    Send(fd, "404 Not Found", "text/plain", "not found");
    close(fd);
}

}  // namespace

int main(int argc, char** argv) {
    int port = 8080;
    if (argc > 1) port = std::atoi(argv[1]);
    if (argc > 2) g_web_root = argv[2];

    const int srv = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;   // 0.0.0.0 for the preview proxy
    addr.sin_port = htons(static_cast<uint16_t>(port));

    if (bind(srv, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::perror("bind");
        return 1;
    }
    listen(srv, 64);
    std::printf("ALLEY CAT playable harness listening on 0.0.0.0:%d\n", port);
    std::fflush(stdout);

    while (true) {
        const int fd = accept(srv, nullptr, nullptr);
        if (fd < 0) continue;
        Handle(fd);
    }
}
