// Skill Tracker - a dependency-free C++17 web app.
// Raw sockets HTTP server + REST API + file persistence. The UI lives in ui.h.
//
// Build (Linux/macOS):  g++ -std=c++17 -O2 -pthread -o skilltracker main.cpp
// Build (Windows MinGW): g++ -std=c++17 -O2 -o skilltracker.exe main.cpp -lws2_32
// Run:                   ./skilltracker [port]      then open http://localhost:8080

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET sock_t;
#define CLOSESOCK closesocket
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int sock_t;
#define CLOSESOCK close
#define INVALID_SOCKET (-1)
#endif

#include "ui.h"

// ---------------------------------------------------------------- helpers

static std::string dateStr(int daysBack) {
  time_t t = time(nullptr) - (time_t)daysBack * 86400;
  tm lt;
#ifdef _WIN32
  localtime_s(&lt, &t);
#else
  localtime_r(&t, &lt);
#endif
  char b[16];
  strftime(b, sizeof b, "%Y-%m-%d", &lt);
  return b;
}

static bool validDate(const std::string &d) {
  int y, m, dd;
  if (d.size() != 10 || sscanf(d.c_str(), "%d-%d-%d", &y, &m, &dd) != 3) return false;
  if (y < 2000 || m < 1 || m > 12 || dd < 1 || dd > 31) return false;
  return d <= dateStr(0);  // ISO dates compare correctly as strings; no future dates
}

static std::string jesc(const std::string &s) {
  std::string o;
  for (unsigned char c : s) {
    switch (c) {
      case '"': o += "\\\""; break;
      case '\\': o += "\\\\"; break;
      case '\n': o += "\\n"; break;
      case '\r': o += "\\r"; break;
      case '\t': o += "\\t"; break;
      default:
        if (c < 0x20) { char b[8]; snprintf(b, sizeof b, "\\u%04x", c); o += b; }
        else o += (char)c;
    }
  }
  return o;
}

// Storage-file escaping (tab separated records, one per line).
static std::string esc(const std::string &s) {
  std::string o;
  for (char c : s) {
    if (c == '\\') o += "\\\\";
    else if (c == '\t') o += "\\t";
    else if (c == '\n') o += "\\n";
    else if (c == '\r') continue;
    else o += c;
  }
  return o;
}
static std::string unesc(const std::string &s) {
  std::string o;
  for (size_t i = 0; i < s.size(); i++) {
    if (s[i] == '\\' && i + 1 < s.size()) {
      char n = s[++i];
      o += (n == 't') ? '\t' : (n == 'n') ? '\n' : n;
    } else o += s[i];
  }
  return o;
}
static std::vector<std::string> split(const std::string &s, char sep) {
  std::vector<std::string> out;
  std::string cur;
  for (char c : s) {
    if (c == sep) { out.push_back(cur); cur.clear(); }
    else cur += c;
  }
  out.push_back(cur);
  return out;
}

static void appendUtf8(std::string &o, unsigned cp) {
  if (cp < 0x80) o += (char)cp;
  else if (cp < 0x800) { o += (char)(0xC0 | (cp >> 6)); o += (char)(0x80 | (cp & 0x3F)); }
  else { o += (char)(0xE0 | (cp >> 12)); o += (char)(0x80 | ((cp >> 6) & 0x3F)); o += (char)(0x80 | (cp & 0x3F)); }
}

// Minimal parser for flat JSON objects such as {"name":"Guitar","targetHours":100}.
static std::map<std::string, std::string> parseFlatJson(const std::string &s) {
  std::map<std::string, std::string> m;
  size_t i = s.find('{');
  if (i == std::string::npos) return m;
  i++;
  auto readString = [&](std::string &out) {
    out.clear();
    i++;  // opening quote
    while (i < s.size() && s[i] != '"') {
      if (s[i] == '\\' && i + 1 < s.size()) {
        char n = s[++i];
        if (n == 'n') out += '\n';
        else if (n == 't') out += '\t';
        else if (n == 'u' && i + 4 < s.size()) { appendUtf8(out, (unsigned)strtoul(s.substr(i + 1, 4).c_str(), nullptr, 16)); i += 4; }
        else out += n;
      } else out += s[i];
      i++;
    }
    i++;  // closing quote
  };
  while (i < s.size()) {
    while (i < s.size() && (isspace((unsigned char)s[i]) || s[i] == ',')) i++;
    if (i >= s.size() || s[i] == '}') break;
    if (s[i] != '"') break;
    std::string key, val;
    readString(key);
    while (i < s.size() && (isspace((unsigned char)s[i]) || s[i] == ':')) i++;
    if (i < s.size() && s[i] == '"') readString(val);
    else {
      size_t st = i;
      while (i < s.size() && s[i] != ',' && s[i] != '}') i++;
      val = s.substr(st, i - st);
      while (!val.empty() && isspace((unsigned char)val.back())) val.pop_back();
    }
    m[key] = val;
  }
  return m;
}

static bool toInt(const std::string &s, int &out) {
  if (s.empty()) return false;
  char *end = nullptr;
  long v = strtol(s.c_str(), &end, 10);
  if (*end != '\0') return false;
  out = (int)v;
  return true;
}

static std::string lower(std::string s) {
  for (auto &c : s) c = (char)tolower((unsigned char)c);
  return s;
}

static std::string trim(const std::string &s) {
  size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
  return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}

// ---------------------------------------------------------------- data model

struct Log { std::string date; int minutes; std::string note; };
struct Topic { int id; std::string name, status; };
struct Skill {
  int id;
  std::string name, category, created;
  int targetHours;
  std::vector<Log> logs;
  std::vector<Topic> topics;
  int total() const { int t = 0; for (auto &l : logs) t += l.minutes; return t; }
};

static const char *levelFor(int minutes) {
  double h = minutes / 60.0;
  if (h < 5) return "Novice";
  if (h < 20) return "Beginner";
  if (h < 50) return "Intermediate";
  if (h < 100) return "Advanced";
  return "Expert";
}

class Store {
  std::mutex mu_;
  std::vector<Skill> skills_;
  int nextId_ = 1;
  std::string path_;

  Skill *find(int id) {
    for (auto &s : skills_) if (s.id == id) return &s;
    return nullptr;
  }

  void save() {
    std::string tmp = path_ + ".tmp";
    {
      std::ofstream f(tmp, std::ios::trunc);
      for (auto &s : skills_) {
        f << "S\t" << s.id << '\t' << esc(s.name) << '\t' << esc(s.category) << '\t' << s.targetHours << '\t' << s.created << '\n';
        for (auto &l : s.logs) f << "L\t" << s.id << '\t' << l.date << '\t' << l.minutes << '\t' << esc(l.note) << '\n';
        for (auto &t : s.topics) f << "T\t" << s.id << '\t' << t.id << '\t' << t.status << '\t' << esc(t.name) << '\n';
      }
    }
    std::remove(path_.c_str());
    std::rename(tmp.c_str(), path_.c_str());
  }

  std::map<std::string, int> perDay() {
    std::map<std::string, int> m;
    for (auto &s : skills_) for (auto &l : s.logs) m[l.date] += l.minutes;
    return m;
  }

 public:
  explicit Store(std::string path) : path_(std::move(path)) {
    std::ifstream f(path_);
    std::string line;
    while (std::getline(f, line)) {
      auto p = split(line, '\t');
      int id = 0, v = 0;
      if (p.size() >= 6 && p[0] == "S" && toInt(p[1], id) && toInt(p[4], v)) {
        skills_.push_back({id, unesc(p[2]), unesc(p[3]), p[5], v, {}, {}});
        nextId_ = std::max(nextId_, id + 1);
      } else if (p.size() >= 5 && p[0] == "L" && toInt(p[1], id) && toInt(p[3], v)) {
        if (Skill *s = find(id)) s->logs.push_back({p[2], v, unesc(p[4])});
      } else if (p.size() >= 5 && p[0] == "T" && toInt(p[1], id) && toInt(p[2], v)) {
        if (Skill *s = find(id)) s->topics.push_back({v, unesc(p[4]), p[3]});
      }
    }
  }

  std::string listJson(const std::string &q = "") {
    std::lock_guard<std::mutex> g(mu_);
    std::set<std::string> week;
    for (int i = 0; i < 7; i++) week.insert(dateStr(i));
    std::ostringstream o;
    o << '[';
    bool first = true;
    std::string ql = lower(trim(q));
    for (auto &s : skills_) {
      if (!ql.empty()) {  // search: skill name, category or any topic name
        bool hit = lower(s.name).find(ql) != std::string::npos || lower(s.category).find(ql) != std::string::npos;
        for (auto &t : s.topics) if (lower(t.name).find(ql) != std::string::npos) hit = true;
        if (!hit) continue;
      }
      int total = s.total(), wk = 0;
      std::string last;
      for (auto &l : s.logs) { if (week.count(l.date)) wk += l.minutes; last = std::max(last, l.date); }
      int pct = (int)(100.0 * total / (s.targetHours * 60.0));
      if (!first) o << ',';
      first = false;
      o << "{\"id\":" << s.id << ",\"name\":\"" << jesc(s.name) << "\",\"category\":\"" << jesc(s.category)
        << "\",\"targetHours\":" << s.targetHours << ",\"created\":\"" << s.created << "\",\"totalMinutes\":" << total
        << ",\"weekMinutes\":" << wk << ",\"lastPracticed\":\"" << last << "\",\"level\":\"" << levelFor(total)
        << "\",\"progress\":" << pct << ",\"recent\":[";
      int n = 0;
      for (auto it = s.logs.rbegin(); it != s.logs.rend() && n < 5; ++it, ++n) {
        if (n) o << ',';
        o << "{\"date\":\"" << it->date << "\",\"minutes\":" << it->minutes << ",\"note\":\"" << jesc(it->note) << "\"}";
      }
      o << "],\"topics\":[";
      int done = 0;
      for (size_t k = 0; k < s.topics.size(); k++) {
        auto &t = s.topics[k];
        if (t.status == "Done") done++;
        if (k) o << ',';
        o << "{\"id\":" << t.id << ",\"name\":\"" << jesc(t.name) << "\",\"status\":\"" << t.status << "\"}";
      }
      o << "],\"topicsDone\":" << done << '}';
    }
    o << ']';
    return o.str();
  }

  std::string statsJson() {
    std::lock_guard<std::mutex> g(mu_);
    auto pd = perDay();
    auto get = [&](const std::string &d) { auto it = pd.find(d); return it == pd.end() ? 0 : it->second; };
    int total = 0;
    for (auto &s : skills_) total += s.total();
    int week = 0;
    for (int i = 0; i < 7; i++) week += get(dateStr(i));
    int streak = 0, i = get(dateStr(0)) > 0 ? 0 : 1;  // a streak is still alive if you practiced yesterday
    while (get(dateStr(i)) > 0) { streak++; i++; }
    std::ostringstream o;
    o << "{\"totalMinutes\":" << total << ",\"weekMinutes\":" << week << ",\"streak\":" << streak
      << ",\"skillCount\":" << skills_.size() << ",\"days\":[";
    for (int d = 13; d >= 0; d--) {
      std::string ds = dateStr(d);
      o << "{\"date\":\"" << ds << "\",\"minutes\":" << get(ds) << '}' << (d ? "," : "");
    }
    o << "]}";
    return o.str();
  }

  std::string csv() {
    std::lock_guard<std::mutex> g(mu_);
    auto q = [](const std::string &s) {
      std::string o = "\"";
      for (char c : s) { if (c == '"') o += '"'; o += (c == '\n' ? ' ' : c); }
      return o + "\"";
    };
    std::string out = "skill,category,date,minutes,note\n";
    for (auto &s : skills_)
      for (auto &l : s.logs) out += q(s.name) + "," + q(s.category) + "," + l.date + "," + std::to_string(l.minutes) + "," + q(l.note) + "\n";
    return out;
  }

  bool addSkill(std::string name, std::string cat, int target, std::string &err) {
    name = trim(name); cat = trim(cat);
    if (name.empty() || name.size() > 60) { err = "Skill name must be 1-60 characters."; return false; }
    if (cat.size() > 30) { err = "Category must be 30 characters or fewer."; return false; }
    if (target < 1 || target > 10000) { err = "Target must be between 1 and 10000 hours."; return false; }
    std::lock_guard<std::mutex> g(mu_);
    for (auto &s : skills_)
      if (s.name == name) { err = "You already track a skill called \"" + name + "\"."; return false; }
    skills_.push_back({nextId_++, name, cat, dateStr(0), target, {}, {}});
    save();
    return true;
  }

  bool addLog(int id, std::string date, int minutes, std::string note, std::string &err) {
    if (minutes < 1 || minutes > 1440) { err = "Minutes must be between 1 and 1440."; return false; }
    if (date.empty()) date = dateStr(0);
    else if (!validDate(date)) { err = "Date must be YYYY-MM-DD and not in the future."; return false; }
    note = trim(note);
    if (note.size() > 120) note.resize(120);
    std::lock_guard<std::mutex> g(mu_);
    Skill *s = find(id);
    if (!s) { err = "Skill not found."; return false; }
    s->logs.push_back({date, minutes, note});
    save();
    return true;
  }

  bool addTopic(int id, std::string name, std::string &err) {
    name = trim(name);
    if (name.empty() || name.size() > 80) { err = "Topic name must be 1-80 characters."; return false; }
    std::lock_guard<std::mutex> g(mu_);
    Skill *s = find(id);
    if (!s) { err = "Skill not found."; return false; }
    int tid = 1;
    for (auto &t : s->topics) {
      if (lower(t.name) == lower(name)) { err = "That topic already exists for this skill."; return false; }
      tid = std::max(tid, t.id + 1);
    }
    s->topics.push_back({tid, name, "Not started"});
    save();
    return true;
  }

  bool setStatus(int id, int tid, const std::string &status, std::string &err) {
    if (status != "Not started" && status != "In progress" && status != "Done") {
      err = "Status must be Not started, In progress or Done."; return false;
    }
    std::lock_guard<std::mutex> g(mu_);
    Skill *s = find(id);
    if (!s) { err = "Skill not found."; return false; }
    for (auto &t : s->topics) if (t.id == tid) { t.status = status; save(); return true; }
    err = "Topic not found.";
    return false;
  }

  bool removeTopic(int id, int tid) {
    std::lock_guard<std::mutex> g(mu_);
    Skill *s = find(id);
    if (!s) return false;
    auto it = std::remove_if(s->topics.begin(), s->topics.end(), [&](const Topic &t) { return t.id == tid; });
    if (it == s->topics.end()) return false;
    s->topics.erase(it, s->topics.end());
    save();
    return true;
  }

  void saveNow() { std::lock_guard<std::mutex> g(mu_); save(); }

  bool remove(int id) {
    std::lock_guard<std::mutex> g(mu_);
    auto it = std::remove_if(skills_.begin(), skills_.end(), [&](const Skill &s) { return s.id == id; });
    if (it == skills_.end()) return false;
    skills_.erase(it, skills_.end());
    save();
    return true;
  }
};

static Store *g_store = nullptr;

// ---------------------------------------------------------------- HTTP layer

struct Resp { int status; std::string type; std::string body; };

static Resp json(int status, const std::string &body) { return {status, "application/json; charset=utf-8", body}; }
static Resp fail(int status, const std::string &msg) { return json(status, "{\"error\":\"" + jesc(msg) + "\"}"); }

static std::string queryParam(const std::string &query, const std::string &key) {
  for (auto &kv : split(query, '&')) {
    size_t eq = kv.find('=');
    if (kv.substr(0, eq) != key || eq == std::string::npos) continue;
    std::string v = kv.substr(eq + 1), o;
    for (size_t i = 0; i < v.size(); i++) {
      if (v[i] == '+') o += ' ';
      else if (v[i] == '%' && i + 2 < v.size() + 0 && isxdigit((unsigned char)v[i + 1]) && isxdigit((unsigned char)v[i + 2])) {
        o += (char)strtol(v.substr(i + 1, 2).c_str(), nullptr, 16);
        i += 2;
      } else o += v[i];
    }
    return o;
  }
  return "";
}

static Resp route(const std::string &method, std::string path, const std::string &body) {
  std::string query;
  size_t q = path.find('?');
  if (q != std::string::npos) { query = path.substr(q + 1); path.resize(q); }

  if (path == "/" && method == "GET") return {200, "text/html; charset=utf-8", indexHtml()};
  if (path == "/api/stats" && method == "GET") return json(200, g_store->statsJson());
  if (path == "/api/export.csv" && method == "GET") return {200, "text/csv; charset=utf-8", g_store->csv()};
  if (path == "/api/save" && method == "POST") { g_store->saveNow(); return json(200, "{\"ok\":true}"); }

  if (path == "/api/skills") {
    if (method == "GET") return json(200, g_store->listJson(queryParam(query, "q")));
    if (method == "POST") {
      auto m = parseFlatJson(body);
      int target = 100;
      if (m.count("targetHours") && !toInt(m["targetHours"], target)) return fail(400, "Target hours must be a whole number.");
      std::string err;
      if (!g_store->addSkill(m["name"], m["category"], target, err)) return fail(400, err);
      return json(201, "{\"ok\":true}");
    }
    return fail(405, "Method not allowed.");
  }

  const std::string prefix = "/api/skills/";
  if (path.compare(0, prefix.size(), prefix) == 0) {
    auto parts = split(path.substr(prefix.size()), '/');
    int id;
    if (parts.empty() || !toInt(parts[0], id)) return fail(404, "Not found.");
    if (parts.size() == 1 && method == "DELETE")
      return g_store->remove(id) ? json(200, "{\"ok\":true}") : fail(404, "Skill not found.");
    if (parts.size() == 2 && parts[1] == "logs" && method == "POST") {
      auto m = parseFlatJson(body);
      int minutes;
      if (!toInt(m["minutes"], minutes)) return fail(400, "Minutes must be a whole number.");
      std::string err;
      if (!g_store->addLog(id, m["date"], minutes, m["note"], err)) return fail(err == "Skill not found." ? 404 : 400, err);
      return json(201, "{\"ok\":true}");
    }
    if (parts.size() == 2 && parts[1] == "topics" && method == "POST") {
      auto m = parseFlatJson(body);
      std::string err;
      if (!g_store->addTopic(id, m["name"], err)) return fail(err == "Skill not found." ? 404 : 400, err);
      return json(201, "{\"ok\":true}");
    }
    int tid;
    if (parts.size() == 3 && parts[1] == "topics" && toInt(parts[2], tid)) {
      if (method == "POST") {
        auto m = parseFlatJson(body);
        std::string err;
        if (!g_store->setStatus(id, tid, m["status"], err)) return fail(err.find("not found") != std::string::npos ? 404 : 400, err);
        return json(200, "{\"ok\":true}");
      }
      if (method == "DELETE") return g_store->removeTopic(id, tid) ? json(200, "{\"ok\":true}") : fail(404, "Topic not found.");
    }
    return fail(405, "Method not allowed.");
  }
  return fail(404, "Not found.");
}

static const char *statusText(int s) {
  switch (s) {
    case 200: return "OK";
    case 201: return "Created";
    case 400: return "Bad Request";
    case 404: return "Not Found";
    case 405: return "Method Not Allowed";
    case 413: return "Payload Too Large";
    default: return "Error";
  }
}

static void sendAll(sock_t s, const std::string &data) {
  size_t off = 0;
  while (off < data.size()) {
    int n = (int)send(s, data.data() + off, (int)(data.size() - off), 0);
    if (n <= 0) return;
    off += (size_t)n;
  }
}

static void handleClient(sock_t c) {
  const size_t kMaxBody = 64 * 1024;
  std::string buf;
  char tmp[4096];
  size_t headerEnd = std::string::npos;
  while (headerEnd == std::string::npos && buf.size() < 16 * 1024) {
    int n = (int)recv(c, tmp, sizeof tmp, 0);
    if (n <= 0) { CLOSESOCK(c); return; }
    buf.append(tmp, (size_t)n);
    headerEnd = buf.find("\r\n\r\n");
  }
  Resp r;
  if (headerEnd == std::string::npos) {
    r = fail(400, "Malformed request.");
  } else {
    std::string head = buf.substr(0, headerEnd);
    std::istringstream hs(head);
    std::string method, path, version;
    hs >> method >> path >> version;
    size_t contentLength = 0;
    std::string line;
    std::getline(hs, line);
    while (std::getline(hs, line)) {
      std::string low = line;
      std::transform(low.begin(), low.end(), low.begin(), [](unsigned char ch) { return (char)tolower(ch); });
      if (low.compare(0, 15, "content-length:") == 0) contentLength = (size_t)strtoul(line.c_str() + 15, nullptr, 10);
    }
    if (contentLength > kMaxBody) {
      r = fail(413, "Request body too large.");
    } else {
      std::string body = buf.substr(headerEnd + 4);
      while (body.size() < contentLength) {
        int n = (int)recv(c, tmp, sizeof tmp, 0);
        if (n <= 0) break;
        body.append(tmp, (size_t)n);
      }
      if (body.size() > contentLength) body.resize(contentLength);
      r = route(method, path, body);
    }
  }
  std::string out = "HTTP/1.1 " + std::to_string(r.status) + " " + statusText(r.status) + "\r\n";
  out += "Content-Type: " + r.type + "\r\nContent-Length: " + std::to_string(r.body.size()) + "\r\n";
  out += "Cache-Control: no-store\r\nConnection: close\r\n\r\n" + r.body;
  sendAll(c, out);
  CLOSESOCK(c);
}

int main(int argc, char **argv) {
  int port = argc > 1 ? atoi(argv[1]) : 8080;
  if (port < 1 || port > 65535) { fprintf(stderr, "Invalid port.\n"); return 1; }

#ifdef _WIN32
  WSADATA wsa;
  WSAStartup(MAKEWORD(2, 2), &wsa);
#endif

  Store store("skills.db");
  g_store = &store;

  sock_t srv = socket(AF_INET, SOCK_STREAM, 0);
  if (srv == INVALID_SOCKET) { perror("socket"); return 1; }
#ifndef _WIN32
  int yes = 1;
  setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
#endif
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);  // local only: never exposed to the network
  addr.sin_port = htons((unsigned short)port);
  if (bind(srv, (sockaddr *)&addr, sizeof addr) < 0) { perror("bind (is the port already in use?)"); return 1; }
  if (listen(srv, 32) < 0) { perror("listen"); return 1; }

  printf("Skill Tracker running at http://localhost:%d  (data: skills.db, Ctrl+C to stop)\n", port);
  fflush(stdout);
  for (;;) {
    sock_t c = accept(srv, nullptr, nullptr);
    if (c == INVALID_SOCKET) continue;
    std::thread(handleClient, c).detach();
  }
}
