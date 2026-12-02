// scenarios.cpp - scripted fault scenarios with assertions (runner command `scenario <name>`).
//
// The scenarios drive the REAL EA through broker/terminal situations and check its behaviour
// only through what the spec documents: the files of DESIGN_SPEC sec 8 (data folder, blob
// files), the journals of sec 10 (events.csv, signals.csv, executions.csv, models.csv,
// observations.csv, dataset.dat) and the broker state (positions, deals, orders).
// Triggers are opportunistic ("run until a condition holds") with generous limits.
//
// Output: one line per assertion "PASS <scenario>: <check>" / "FAIL <scenario>: <check> -- <why>",
// INFO lines, and a final "SCENARIO <name> PASSED|FAILED".  Exit code 0 = passed.
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <sstream>

#include "mt5sim_run.h"

namespace mt5sim {

using namespace api;

namespace {

// ------------------------------------------------------------------------------------
// small file helpers
bool fileExists(const std::string& p) {
  struct stat st;
  return stat(p.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}
bool dirExists(const std::string& p) {
  struct stat st;
  return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}
bool readFile(const std::string& p, std::string& out) {
  std::ifstream f(p, std::ios::binary);
  if (!f) return false;
  out.assign((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
  return true;
}
bool writeFile(const std::string& p, const std::string& data) {
  std::ofstream f(p, std::ios::binary | std::ios::trunc);
  if (!f) return false;
  f << data;
  return (bool)f;
}
std::vector<std::string> listDir(const std::string& dir, bool dirs) {
  std::vector<std::string> v;
  DIR* d = opendir(dir.c_str());
  if (!d) return v;
  struct dirent* e;
  while ((e = readdir(d)) != nullptr) {
    std::string n = e->d_name;
    if (n == "." || n == "..") continue;
    if (dirExists(dir + "/" + n) == dirs) v.push_back(n);
  }
  closedir(d);
  std::sort(v.begin(), v.end());
  return v;
}
void findFoldersWith(const std::string& dir, const std::string& file, std::vector<std::string>& out, int depth = 0) {
  if (depth > 8) return;
  if (fileExists(dir + "/" + file)) out.push_back(dir);
  for (const std::string& n : listDir(dir, true)) findFoldersWith(dir + "/" + n, file, out, depth + 1);
}
uint32_t crc32(const unsigned char* p, size_t n) {
  static uint32_t table[256];
  static bool init = false;
  if (!init) {
    for (uint32_t i = 0; i < 256; i++) {
      uint32_t c = i;
      for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
      table[i] = c;
    }
    init = true;
  }
  uint32_t c = 0xFFFFFFFFu;
  for (size_t i = 0; i < n; i++) c = table[(c ^ p[i]) & 0xFF] ^ (c >> 8);
  return c ^ 0xFFFFFFFFu;
}

// ------------------------------------------------------------------------------------
// CSV journals (comma separated, header line; the last column may contain commas when
// maxFields is given, e.g. events.csv detail)
struct Csv {
  std::vector<std::string> header;
  std::vector<std::vector<std::string> > rows;
  int col(const std::string& n) const {
    for (size_t i = 0; i < header.size(); i++)
      if (header[i] == n) return (int)i;
    return -1;
  }
  std::string get(size_t r, const std::string& n) const {
    int c = col(n);
    if (c < 0 || r >= rows.size() || c >= (int)rows[r].size()) return "";
    return rows[r][(size_t)c];
  }
};
std::vector<std::string> splitFields(const std::string& line, size_t maxFields) {
  std::vector<std::string> f;
  std::string cur;
  for (size_t i = 0; i < line.size(); i++) {
    char ch = line[i];
    if (ch == ',' && (maxFields == 0 || f.size() + 1 < maxFields)) {
      f.push_back(cur);
      cur.clear();
    } else {
      cur.push_back(ch);
    }
  }
  f.push_back(cur);
  return f;
}
bool readCsv(const std::string& path, Csv& c, size_t maxFields = 0) {
  c = Csv();
  std::string data;
  if (!readFile(path, data)) return false;
  std::stringstream ss(data);
  std::string line;
  bool first = true;
  while (std::getline(ss, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.empty()) continue;
    if (first) {
      c.header = splitFields(line, 0);
      first = false;
    } else {
      c.rows.push_back(splitFields(line, maxFields));
    }
  }
  return !first;
}
struct Ev {
  int64_t ts = 0;
  std::string code, detail;
};
std::vector<Ev> readEvents(const std::string& folder) {
  std::vector<Ev> v;
  Csv c;
  if (!readCsv(folder + "/events.csv", c, 3)) return v;
  for (const auto& r : c.rows) {
    if (r.size() < 2) continue;
    Ev e;
    e.ts = atoll(r[0].c_str());
    e.code = r[1];
    if (r.size() > 2) e.detail = r[2];
    v.push_back(e);
  }
  return v;
}
// value of "key=value" in an event detail (space separated tokens)
std::string detailValue(const std::string& detail, const std::string& key) {
  std::stringstream ss(detail);
  std::string tok;
  while (ss >> tok)
    if (tok.compare(0, key.size() + 1, key + "=") == 0) return tok.substr(key.size() + 1);
  return "";
}
std::string fmtTime(int64_t sec) { return FormatServerTime(sec, true); }

// ------------------------------------------------------------------------------------
// Broker-side invariant: the SL of an EA position never moves against the position and is
// never removed (checked after every tick, across restarts).
struct SlMonitor {
  long magic = 0;
  std::map<ulong, std::pair<int, double> > last;  // ticket -> (type, sl)
  int violations = 0;
  std::string first;
  int64_t checks = 0;
  void check(Terminal& t) {
    checks++;
    std::set<ulong> seen;
    const double eps = t.cfg.sym.point * 0.01;
    for (const Position& p : t.positions) {
      if (p.magic != magic) continue;
      seen.insert(p.ticket);
      auto it = last.find(p.ticket);
      if (it != last.end()) {
        double old = it->second.second;
        bool bad = false;
        if (old > 0 && p.sl <= 0) bad = true;
        if (old > 0 && p.sl > 0) bad = p.type == POSITION_TYPE_BUY ? p.sl < old - eps : p.sl > old + eps;
        if (bad) {
          violations++;
          if (first.empty()) {
            char b[256];
            snprintf(b, sizeof b, "#%lu %s SL %.2f -> %.2f at %s", (unsigned long)p.ticket,
                     p.type == POSITION_TYPE_BUY ? "long" : "short", old, p.sl, fmtTime(t.nowMsc / 1000).c_str());
            first = b;
          }
        }
      }
      last[p.ticket] = std::make_pair(p.type, p.sl);
    }
    for (auto it = last.begin(); it != last.end();) {
      if (!seen.count(it->first))
        it = last.erase(it);
      else
        ++it;
    }
  }
};

// ------------------------------------------------------------------------------------
class Scenario {
 public:
  std::string name, out;
  RunOptions opt;
  Session S;
  int fails = 0, passes = 0;
  long magic = 0;
  SlMonitor mon;
  std::vector<std::function<void(Terminal&)> > tickHooks;

  Scenario(const std::string& n, const RunOptions& base, const std::string& outDir, bool live, const char* world,
           int seed, const char* from, int days)
      : name(n), out(outDir), opt(base) {
    opt.live = live;
    if (!opt.ticksExplicit) opt.ticksSpec = std::string("synth:world=") + world + ",seed=" + std::to_string(seed);
    if (!opt.rangeExplicit) {
      ParseServerTime(from, opt.fromSec);
      opt.toSec = opt.fromSec + (int64_t)days * 86400;
    }
    opt.cfg.out = out;
    opt.cfg.root = out + "/sim";
    opt.cleanRoot = true;
    opt.restartAt.clear();
    opt.restartEveryDays = 0;
  }
  Terminal& T() { return *S.term; }
  void check(bool ok, const std::string& what, const std::string& detail = "") {
    if (ok) {
      passes++;
      printf("PASS %s: %s%s%s\n", name.c_str(), what.c_str(), detail.empty() ? "" : "  (", detail.empty() ? "" : (detail + ")").c_str());
    } else {
      fails++;
      printf("FAIL %s: %s -- %s\n", name.c_str(), what.c_str(), detail.c_str());
    }
    fflush(stdout);
  }
  void info(const std::string& s) {
    printf("INFO %s: %s\n", name.c_str(), s.c_str());
    fflush(stdout);
  }
  void input(const std::string& k, const std::string& v) {
    g_inputs.overrides[k] = v;
    info("input override " + k + "=" + v);
  }
  // opens the session and starts the EA; installs the SL monitor
  bool start() {
    std::string err;
    MakeDirs(out);
    printf("==== scenario %s (%s, %s .. %s, ticks %s)\n", name.c_str(), opt.live ? "live" : "backtest",
           fmtTime(opt.fromSec).c_str(), fmtTime(opt.toSec).c_str(), opt.ticksSpec.c_str());
    if (!S.open(opt, err)) {
      check(false, "session opens", err);
      return false;
    }
    if (!S.startEA(err)) {
      check(false, "EA starts", err);
      return false;
    }
    magic = atol(g_inputs.effective("InpMagic").c_str());
    mon.magic = magic;
    T().afterTick = [this](Terminal& t) {
      mon.check(t);
      for (auto& h : tickHooks) h(t);
    };
    return true;
  }
  std::string sandbox() const { return opt.cfg.root + (opt.live ? "/terminal/MQL5/Files" : "/agent/MQL5/Files"); }
  std::string folder() const {
    std::vector<std::string> v;
    findFoldersWith(sandbox(), "events.csv", v);
    return v.empty() ? "" : v[0];
  }
  // run until cond() (evaluated every `everyMs` of simulated time) or untilMsc
  bool runUntil(int64_t untilMsc, const std::function<bool(Terminal&)>& cond, int64_t everyMs = 0) {
    int64_t next = 0;
    return S.runUntil(untilMsc, [&](Terminal& t) {
      if (everyMs > 0) {
        if (t.nowMsc < next) return false;
        next = t.nowMsc + everyMs;
      }
      return cond(t);
    }) && !T().eaCrashed;
  }
  bool crashed() { return T().eaCrashed; }
  // the EA's clock: TimeCurrent() = time of the last quote (live) - journal timestamps use it
  int64_t eaNow() { return T().haveTick ? std::min<int64_t>((int64_t)T().cur.time, T().nowMsc / 1000) : T().nowMsc / 1000; }
  std::vector<Ev> events() { return readEvents(folder()); }
  int countEvents(const std::string& code, int64_t fromTs = INT64_MIN, const std::string& needle = "") {
    int n = 0;
    for (const Ev& e : events())
      if (e.code == code && e.ts >= fromTs && (needle.empty() || e.detail.find(needle) != std::string::npos)) n++;
    return n;
  }
  const Position* eaPosition(ulong ticket = 0) {
    for (const Position& p : T().positions)
      if (p.magic == magic && (ticket == 0 || p.ticket == ticket)) return &p;
    return nullptr;
  }
  const HistOrder* order(ulong ticket) {
    auto it = T().orderIndex.find(ticket);
    return it == T().orderIndex.end() ? nullptr : &T().orders[it->second];
  }
  // common end-of-scenario checks
  void commonChecks() {
    check(!T().eaCrashed, "EA did not crash", T().crashMsg);
    check(mon.violations == 0, "broker SL never moved against an EA position", mon.first);
    std::string f = folder();
    // unique observation ids (observations.csv and dataset.dat)
    Csv oc;
    if (readCsv(f + "/observations.csv", oc)) {
      std::set<std::string> ids;
      int dup = 0;
      std::string dupId;
      int c = oc.col("id");
      for (const auto& r : oc.rows)
        if (c >= 0 && c < (int)r.size() && !ids.insert(r[(size_t)c]).second) {
          dup++;
          dupId = r[(size_t)c];
        }
      check(dup == 0, "no duplicate observation ids in observations.csv",
            dup ? std::to_string(dup) + " duplicates, e.g. " + dupId : std::to_string(ids.size()) + " ids");
    }
    std::string ds;
    size_t rec = EaStructSize("GMLObs") + 4;
    if (rec > 4 && readFile(f + "/dataset.dat", ds)) {
      std::set<long long> ids;
      int dup = 0;
      size_t n = ds.size() / rec;
      for (size_t i = 0; i < n; i++) {
        long long id = 0;
        memcpy(&id, ds.data() + i * rec, sizeof id);
        if (!ids.insert(id).second) dup++;
      }
      check(dup == 0 && ds.size() % rec == 0, "dataset.dat: complete records, no duplicate ids",
            std::to_string(n) + " records" + (dup ? ", " + std::to_string(dup) + " duplicates" : ""));
    }
  }
  int finish() {
    if (S.term) {
      S.finish();
      std::string err;
      S.writeReports(out, err);
    }
    printf("SCENARIO %s %s (%d passed, %d failed checks)\n", name.c_str(), fails ? "FAILED" : "PASSED", passes, fails);
    fflush(stdout);
    return fails ? 1 : 0;
  }
};

const int64_t MIN = 60 * 1000;
const int64_t HOUR = 60 * MIN;
const int64_t DAY = 24 * HOUR;

// a position whose broker SL lies beyond the entry (stage >= 1 confirmed by the broker)
bool stageConfirmed(const Position& p, double point) {
  if (p.sl <= 0) return false;
  return p.type == POSITION_TYPE_BUY ? p.sl > p.priceOpen + point * 0.5 : p.sl < p.priceOpen - point * 0.5;
}

// executions.csv rows of a ticket
int execRows(const std::string& folder, ulong ticket, Csv* out = nullptr) {
  Csv ex;
  int rows = 0;
  if (readCsv(folder + "/executions.csv", ex))
    for (size_t i = 0; i < ex.rows.size(); i++)
      if (ex.get(i, "ticket") == std::to_string(ticket)) rows++;
  if (out) *out = ex;
  return rows;
}

// ====================================================================================
// restart_open_trade
int scnRestartOpenTrade(const RunOptions& base, const std::string& outDir) {
  Scenario s("restart_open_trade", base, outDir, true, "edge", 7, "2021.01.04", 150);
  if (!s.start()) return s.finish();
  Terminal& t = s.T();
  const double pt = t.cfg.sym.point;
  ulong ticket = 0;
  s.runUntil(s.S.endMsc(), [&](Terminal& tt) {
    for (const Position& p : tt.positions)
      if (p.magic == s.magic && stageConfirmed(p, pt)) {
        ticket = p.ticket;
        return true;
      }
    return false;
  });
  s.check(ticket != 0, "an EA position with confirmed stage >= 1 (broker SL beyond entry) occurs",
          ticket ? "#" + std::to_string(ticket) + " at " + fmtTime(t.nowMsc / 1000) : "none until " + fmtTime(t.nowMsc / 1000));
  if (!ticket) return s.finish();
  const Position* p = s.eaPosition(ticket);
  double slBefore = p->sl;
  int inits0 = s.countEvents("INIT");
  // restart 1: immediate, normal close of the terminal
  int64_t r1 = s.eaNow();
  s.info("restart 1 (no downtime) at " + fmtTime(r1) + ", position #" + std::to_string(ticket) + " SL " +
         std::to_string(slBefore));
  s.check(s.S.restart(0, false), "EA restarts (1)");
  s.check(s.countEvents("POS_RESTORED", r1, "ticket=" + std::to_string(ticket)) >= 1,
          "events.csv: POS_RESTORED for the open position after restart 1");
  s.check(s.countEvents("INIT", r1) >= 1 && s.countEvents("INIT") == inits0 + 1, "journal continues: INIT after restart 1");
  p = s.eaPosition(ticket);
  s.check(p && p->sl == slBefore, "broker SL unchanged by the restart", p ? std::to_string(p->sl) : "position gone");
  // keep running for a while, then restart 2 with downtime (terminal killed, no OnDeinit)
  s.runUntil(t.nowMsc + 2 * HOUR, [&](Terminal&) { return s.eaPosition(ticket) == nullptr; });
  bool openAt2 = s.eaPosition(ticket) != nullptr;
  int64_t r2 = s.eaNow();
  s.info(std::string("restart 2 (killed, 15 min downtime) at ") + fmtTime(r2) + ", position " +
         (openAt2 ? "still open" : "already closed"));
  s.check(s.S.restart(15 * MIN, true), "EA restarts (2, after crash + downtime)");
  bool openAfter2 = s.eaPosition(ticket) != nullptr;
  if (openAt2) {
    if (openAfter2)
      s.check(s.countEvents("POS_RESTORED", r2, "ticket=" + std::to_string(ticket)) >= 1,
              "events.csv: POS_RESTORED after restart 2");
    else
      s.check(s.countEvents("POS_CLOSED_OFFLINE", r2, "ticket=" + std::to_string(ticket)) >= 1,
              "events.csv: POS_CLOSED_OFFLINE for the position closed by the broker during the downtime");
  }
  // run until the position is closed and its executions.csv row is written (the row waits for
  // the matching observation to close, spec 5.3), then one more day
  s.runUntil(s.S.endMsc(), [&](Terminal&) { return s.eaPosition(ticket) == nullptr; });
  int64_t closedAt = t.nowMsc;
  const std::string f = s.folder();
  s.runUntil(std::min(s.S.endMsc(), closedAt + 10 * DAY), [&](Terminal&) { return execRows(f, ticket) > 0; }, 30 * MIN);
  s.info("position closed " + fmtTime(closedAt / 1000) + ", executions row by " + fmtTime(t.nowMsc / 1000));
  s.runUntil(std::min(s.S.endMsc(), t.nowMsc + DAY), [](Terminal&) { return false; });
  int rows = execRows(f, ticket);
  s.check(rows == 1, "executions.csv: exactly one row for the position", std::to_string(rows) + " rows");
  Csv sig;
  int after = 0;
  if (readCsv(s.folder() + "/signals.csv", sig))
    for (size_t i = 0; i < sig.rows.size(); i++)
      if (atoll(sig.get(i, "ts").c_str()) > r2) after++;
  s.check(after > 0, "journal continues: signals.csv rows after the restarts", std::to_string(after) + " rows");
  s.check(s.countEvents("INIT") == inits0 + 2, "one INIT per start", std::to_string(s.countEvents("INIT")));
  s.commonChecks();
  return s.finish();
}

// ====================================================================================
// restart_state_lost
int scnRestartStateLost(const RunOptions& base, const std::string& outDir) {
  Scenario s("restart_state_lost", base, outDir, true, "edge", 7, "2021.01.04", 150);
  if (!s.start()) return s.finish();
  Terminal& t = s.T();
  const double pt = t.cfg.sym.point;
  ulong ticket = 0;
  s.runUntil(s.S.endMsc(), [&](Terminal& tt) {
    for (const Position& p : tt.positions)
      if (p.magic == s.magic && stageConfirmed(p, pt)) {
        ticket = p.ticket;
        return true;
      }
    return false;
  });
  s.check(ticket != 0, "an EA position whose SL was moved (stage >= 1) occurs",
          ticket ? "#" + std::to_string(ticket) : "none");
  if (!ticket) return s.finish();
  const HistOrder* o = s.order(ticket);  // opening order: ticket == POSITION_IDENTIFIER
  double orderSl = o ? o->sl : 0;
  double slNow = s.eaPosition(ticket)->sl;
  s.info("position #" + std::to_string(ticket) + ": opening ORDER_SL " + std::to_string(orderSl) + ", current SL " +
         std::to_string(slNow));
  std::string folder = s.folder();
  int64_t r = s.eaNow();
  bool removed = false;
  s.check(s.S.restart(2 * MIN, false, [&] {
            removed = unlink((folder + "/state.bin").c_str()) == 0;
            removed = (unlink((folder + "/state.mir").c_str()) == 0) && removed;
          }),
          "EA restarts after state.bin + state.mir were deleted");
  s.check(removed, "state.bin and state.mir existed and were deleted");
  bool fresh = s.countEvents("STATE_NEW", r) + s.countEvents("STATE_RESET", r) >= 1;
  s.check(fresh, "events.csv: EA starts with a fresh state (STATE_NEW/STATE_RESET)");
  if (s.eaPosition(ticket)) {
    std::string sl0s;
    for (const Ev& e : s.events())
      if (e.code == "POS_RECONSTRUCTED" && e.ts >= r && detailValue(e.detail, "ticket") == std::to_string(ticket))
        sl0s = detailValue(e.detail, "sl0");
    s.check(!sl0s.empty(), "events.csv: POS_RECONSTRUCTED for the open position");
    if (!sl0s.empty())
      s.check(std::fabs(atof(sl0s.c_str()) - orderSl) < pt * 0.5, "reconstructed sl0 == ORDER_SL of the opening order",
              "sl0=" + sl0s + " order SL=" + std::to_string(orderSl));
  } else {
    s.info("position closed during the downtime; the reconstruction from history is checked via executions.csv");
  }
  s.runUntil(s.S.endMsc(), [&](Terminal&) { return s.eaPosition(ticket) == nullptr; });
  int64_t closedAt = t.nowMsc;
  s.runUntil(std::min(s.S.endMsc(), closedAt + 10 * DAY), [&](Terminal&) { return execRows(folder, ticket) > 0; },
             30 * MIN);
  bool rowWritten = execRows(folder, ticket) > 0;
  s.info("position closed " + fmtTime(closedAt / 1000) +
         (rowWritten ? ", executions row by " + fmtTime(t.nowMsc / 1000) : ", no executions row until " + fmtTime(t.nowMsc / 1000)));
  // diagnostics for a missing row: state of the observation the position belongs to
  std::string diag;
  if (!rowWritten) {
    std::string obsId;
    for (const Ev& e : s.events())
      if (e.code == "POS_RECONSTRUCTED" && detailValue(e.detail, "ticket") == std::to_string(ticket))
        obsId = detailValue(e.detail, "obs");
    Csv oc;
    if (!obsId.empty() && readCsv(folder + "/observations.csv", oc))
      for (size_t i = 0; i < oc.rows.size(); i++)
        if (oc.get(i, "id") == obsId)
          diag = "observation " + obsId + " (source=" + oc.get(i, "source") + ", executed=" + oc.get(i, "executed") +
                 ") closed at " + fmtTime(atoll(oc.get(i, "exit_ts").c_str())) +
                 " but the closed position was never linked to it";
    if (diag.empty()) diag = "observation " + (obsId.empty() ? std::string("?") : obsId) + " not closed";
  }
  Csv ex;
  bool found = false;
  if (execRows(folder, ticket, &ex) > 0)
    for (size_t i = 0; i < ex.rows.size(); i++)
      if (ex.get(i, "ticket") == std::to_string(ticket)) {
        found = true;
        s.check(ex.get(i, "reconstructed") == "1", "executions.csv: reconstructed=1", ex.get(i, "reconstructed"));
        s.check(std::fabs(atof(ex.get(i, "sl0").c_str()) - orderSl) < pt * 0.5, "executions.csv: sl0 == ORDER_SL",
                ex.get(i, "sl0"));
      }
  s.check(found, "executions.csv: row for the reconstructed position", diag);
  s.commonChecks();
  return s.finish();
}

// ====================================================================================
// corrupt_model
struct ModelFile {
  bool exists = false, valid = false;
  long long version = 0;
};
ModelFile inspectModel(const std::string& path) {
  ModelFile m;
  std::string d;
  if (!readFile(path, d)) return m;
  m.exists = true;
  if (d.size() < 24 + 32) return m;
  int32_t hdr[6];
  memcpy(hdr, d.data(), sizeof hdr);
  uint32_t crc = (uint32_t)hdr[4];
  int32_t len = hdr[3];
  if (len < 0 || (size_t)len != d.size() - 24) return m;
  if (crc32((const unsigned char*)d.data() + 24, (size_t)len) != crc) return m;
  m.valid = true;
  memcpy(&m.version, d.data() + 24 + 24, sizeof m.version);  // GMLModel: 6 ints, then long version
  return m;
}
bool corruptFile(const std::string& path) {
  std::string d;
  if (!readFile(path, d) || d.size() < 80) return false;
  for (size_t i = 60; i < 76 && i < d.size(); i++) d[i] = (char)(d[i] ^ 0x5A);  // payload bytes
  return writeFile(path, d);
}

int scnCorruptModel(const RunOptions& base, const std::string& outDir) {
  Scenario s("corrupt_model", base, outDir, true, "edge", 7, "2021.01.04", 150);
  // documented overrides: a permissive gate so that models are accepted quickly (the scenario
  // tests the persistence of models, not the learning); variant ADAPTIVE so the restored model trades
  s.input("InpVariant", "2");
  s.input("InpMinTrainObs", "100");
  s.input("InpUpdateEveryObs", "10");
  s.input("InpMinTrainSamples", "40");
  s.input("InpGateMinSignals", "20");
  s.input("InpGateMinTrades", "1");
  s.input("InpGateMinImproveR", "-100");
  s.input("InpGateRequirePositive", "false");
  s.input("InpGateMaxDDRatio", "100");
  s.input("InpGateDDTolR", "1000");
  s.input("InpGateMinTStat", "-1000");
  s.input("InpModelThresholdR", "-1000");
  if (!s.start()) return s.finish();
  Terminal& t = s.T();
  // wait for two accepted models (so that model_prev.bin exists)
  std::vector<long long> accepted;
  auto readAccepted = [&]() {
    accepted.clear();
    Csv m;
    if (readCsv(s.folder() + "/models.csv", m))
      for (size_t i = 0; i < m.rows.size(); i++)
        if (m.get(i, "accepted") == "1") accepted.push_back(atoll(m.get(i, "version").c_str()));
    return accepted.size();
  };
  s.runUntil(s.S.endMsc(), [&](Terminal&) { return readAccepted() >= 2; }, 30 * MIN);
  readAccepted();
  s.check(accepted.size() >= 1, "models.csv has an accepted model",
          std::to_string(accepted.size()) + " accepted until " + fmtTime(t.nowMsc / 1000));
  if (accepted.empty()) return s.finish();
  const std::string f = s.folder();
  const long long V = accepted.back();
  ModelFile act = inspectModel(f + "/model_active.bin");
  ModelFile prev = inspectModel(f + "/model_prev.bin");
  s.check(act.valid && act.version == V, "model_active.bin is a valid blob of the last accepted version",
          "file v" + std::to_string(act.version) + ", models.csv v" + std::to_string(V));
  s.info("model_prev.bin: " + std::string(prev.exists ? (prev.valid ? "valid v" + std::to_string(prev.version) : "invalid") : "missing"));

  // phase 1: corrupt model_active.bin -> restored from the mirror, same version
  int64_t r1 = s.eaNow();
  bool c1 = false;
  s.S.restart(0, false, [&] { c1 = corruptFile(f + "/model_active.bin"); });
  s.check(c1, "phase 1: model_active.bin corrupted while the EA was stopped");
  int restored = 0;
  std::string restoredDetail;
  for (const Ev& e : s.events())
    if (e.ts >= r1 && e.code.compare(0, 6, "MODEL_") == 0 && e.code.find("RESTORED") != std::string::npos &&
        e.code.find("MIRROR_RESTORED_FROM_MAIN") == std::string::npos) {
      restored++;
      restoredDetail = e.code + " " + e.detail;
    }
  s.check(restored >= 1, "phase 1: events.csv MODEL_*_RESTORED_* after restart", restoredDetail);
  ModelFile a1 = inspectModel(f + "/model_active.bin");
  s.check(a1.valid && a1.version == V, "phase 1: model_active.bin repaired, same active version",
          "v" + std::to_string(a1.version));
  std::string initDetail;
  for (const Ev& e : s.events())
    if (e.ts >= r1 && e.code == "INIT") initDetail = e.detail;
  s.check(detailValue(initDetail, "model") == "v" + std::to_string(V), "phase 1: INIT reports the same active model",
          detailValue(initDetail, "model"));
  s.runUntil(t.nowMsc + HOUR, [](Terminal&) { return false; });

  // phase 2: corrupt active + mirror -> restored from prev (or baseline when there is no prev)
  prev = inspectModel(f + "/model_prev.bin");
  int64_t r2 = s.eaNow();
  s.S.restart(0, false, [&] {
    corruptFile(f + "/model_active.bin");
    corruptFile(f + "/model_active.mir");
  });
  if (prev.valid) {
    std::string d;
    for (const Ev& e : s.events())
      if (e.ts >= r2 && e.code == "MODEL_ACTIVE_RESTORED_FROM_PREV") d = e.detail;
    s.check(!d.empty(), "phase 2: MODEL_ACTIVE_RESTORED_FROM_PREV", d);
    ModelFile a2 = inspectModel(f + "/model_active.bin");
    s.check(a2.valid && a2.version == prev.version, "phase 2: active model = previous version",
            "v" + std::to_string(a2.version) + " prev v" + std::to_string(prev.version));
  } else {
    s.check(s.countEvents("MODEL_CORRUPT_ALL_BASELINE", r2) >= 1, "phase 2: no prev -> MODEL_CORRUPT_ALL_BASELINE");
  }
  s.runUntil(t.nowMsc + HOUR, [](Terminal&) { return false; });

  // phase 3: corrupt all model copies -> baseline, EA keeps running
  int64_t r3 = s.eaNow();
  int corrupted = 0;
  s.S.restart(0, false, [&] {
    for (const char* n : {"/model_active.bin", "/model_active.mir", "/model_prev.bin"})
      if (corruptFile(f + n)) corrupted++;
  });
  s.info("phase 3: corrupted " + std::to_string(corrupted) + " model files");
  s.check(s.countEvents("MODEL_CORRUPT_ALL_BASELINE", r3) >= 1, "phase 3: events.csv MODEL_CORRUPT_ALL_BASELINE");
  initDetail.clear();
  for (const Ev& e : s.events())
    if (e.ts >= r3 && e.code == "INIT") initDetail = e.detail;
  s.check(detailValue(initDetail, "model") == "v0", "phase 3: INIT reports no active model (baseline)",
          detailValue(initDetail, "model"));
  int64_t endP3 = std::min(s.S.endMsc(), t.nowMsc + 3 * DAY);
  s.runUntil(endP3, [](Terminal&) { return false; });
  s.check(t.eaAlive && !t.eaCrashed, "phase 3: EA keeps running for 3 more days");
  Csv sig;
  int after = 0;
  if (readCsv(f + "/signals.csv", sig))
    for (size_t i = 0; i < sig.rows.size(); i++)
      if (atoll(sig.get(i, "ts").c_str()) > r3) after++;
  s.info("signals after phase 3: " + std::to_string(after));
  s.commonChecks();
  return s.finish();
}

// ====================================================================================
// sl_reject_fast_move
int scnSlRejectFastMove(const RunOptions& base, const std::string& outDir) {
  Scenario s("sl_reject_fast_move", base, outDir, false, "edge", 11, "2021.01.04", 240);
  if (!s.start()) return s.finish();
  Terminal& t = s.T();
  std::set<ulong> seen;
  auto newPosition = [&]() -> const Position* {
    for (const Position& p : t.positions)
      if (p.magic == s.magic && !seen.count(p.ticket)) return &p;
    return nullptr;
  };
  // per-ticket SL history (to check that the SL stays at sl0 while SLTP requests are rejected)
  std::map<ulong, std::vector<std::pair<int64_t, double> > > slHist;
  s.tickHooks.push_back([&](Terminal& tt) {
    for (const Position& p : tt.positions)
      if (p.magic == s.magic) {
        auto& h = slHist[p.ticket];
        if (h.empty() || h.back().second != p.sl) h.push_back(std::make_pair(tt.nowMsc, p.sl));
      }
  });
  auto addReject = [&](int64_t from, int64_t to) {
    Fault f;
    std::string err;
    ParseFault("sltp_reject:retcodes=10016/10004/10012/10029", f, err);
    f.fromMsc = from;
    f.toMsc = to;
    t.cfg.faults.push_back(f);
  };
  // ---- case A: rejected during a fast move up (+2.5R) and back down (+0.3R) -> EMERGENCY_CLOSE
  bool caseA = false;
  for (int attempt = 1; attempt <= 5 && !caseA; attempt++) {
    const Position* np = nullptr;
    s.runUntil(s.S.endMsc(), [&](Terminal&) { return (np = newPosition()) != nullptr; });
    if (!np) break;
    seen.insert(np->ticket);
    const ulong tk = np->ticket;
    const int dir = np->type == POSITION_TYPE_BUY ? 1 : -1;
    const double entry = np->priceOpen, sl0 = np->sl, R = std::fabs(entry - sl0);
    if (R <= 0) continue;
    const int64_t t0 = t.nowMsc;
    const int64_t W = 120 * 1000;
    addReject(t0, t0 + W);
    Overlay ov;  // offsets relative to the current price path (the last knot persists)
    ov.knots = {{t0, 0.0}, {t0 + 45000, dir * 2.5 * R}, {t0 + 75000, dir * 2.5 * R}, {t0 + 105000, dir * 0.3 * R}};
    t.overlays.push_back(ov);
    s.info("case A attempt " + std::to_string(attempt) + ": position #" + std::to_string(tk) + " R=" + std::to_string(R) +
           ", SLTP rejected for 120 s, price +2.5R then back to +0.3R");
    s.runUntil(t0 + W, [&](Terminal&) { return s.eaPosition(tk) == nullptr; });
    // during the rejection window the broker SL must stay at sl0
    bool slKept = true;
    for (const auto& h : slHist[tk])
      if (h.first >= t0 && h.first < t0 + W && std::fabs(h.second - sl0) > t.cfg.sym.point * 0.5) slKept = false;
    std::vector<Ev> ev = s.events();
    int rej = 0, emerg = 0, confirmedInWindow = 0;
    for (const Ev& e : ev) {
      if (detailValue(e.detail, "ticket") != std::to_string(tk)) continue;
      if (e.code == "SL_MODIFY_REJECT") rej++;
      if (e.code == "EMERGENCY_CLOSE") emerg++;
      if ((e.code == "SL_STAGE_CONFIRMED" || e.code == "SL_MODIFY_OK") && e.ts * 1000 >= t0 && e.ts * 1000 < t0 + W)
        confirmedInWindow++;
    }
    const Deal* out = nullptr;
    for (const Deal& d : t.deals)
      if (d.positionId == (long)tk && d.entry == DEAL_ENTRY_OUT) out = &d;
    if (!out || out->reason != DEAL_REASON_EXPERT) {
      s.info("case A attempt " + std::to_string(attempt) + " inconclusive (position not closed by the EA in the window: " +
             (out ? "closed by reason " + std::to_string(out->reason) : std::string("still open")) + ")");
      if (rej == 0) s.info("case A attempt " + std::to_string(attempt) + ": no SL_MODIFY_REJECT either");
      continue;
    }
    caseA = true;
    s.check(rej >= 1, "case A: events.csv SL_MODIFY_REJECT during the rejection window", std::to_string(rej));
    s.check(slKept, "case A: broker SL stays at sl0 while rejected");
    s.check(confirmedInWindow == 0, "case A: stage not confirmed while rejected");
    s.check(emerg >= 1, "case A: EMERGENCY_CLOSE when the price crosses the pending stop");
    s.check(dir * (out->price - sl0) > 0, "case A: emergency exit better than the initial stop",
            "exit " + std::to_string(out->price) + " sl0 " + std::to_string(sl0));
  }
  s.check(caseA, "case A observed (EMERGENCY_CLOSE path)");

  // ---- case B: rejected for 90 s during a move to +1.8R that holds -> confirmed afterwards
  bool caseB = false;
  for (int attempt = 1; attempt <= 6 && !caseB; attempt++) {
    const Position* np = nullptr;
    s.runUntil(s.S.endMsc(), [&](Terminal&) { return (np = newPosition()) != nullptr; });
    if (!np) break;
    seen.insert(np->ticket);
    const ulong tk = np->ticket;
    const int dir = np->type == POSITION_TYPE_BUY ? 1 : -1;
    const double entry = np->priceOpen, sl0 = np->sl, R = std::fabs(entry - sl0);
    if (R <= 0) continue;
    const int64_t t0 = t.nowMsc;
    const int64_t W = 90 * 1000;
    addReject(t0, t0 + W);
    Overlay ov;
    ov.knots = {{t0, 0.0}, {t0 + 30000, dir * 1.8 * R}};
    t.overlays.push_back(ov);
    s.info("case B attempt " + std::to_string(attempt) + ": position #" + std::to_string(tk) +
           ", SLTP rejected for 90 s, price +1.8R and holding");
    s.runUntil(t0 + W, [&](Terminal&) { return s.eaPosition(tk) == nullptr; });
    if (!s.eaPosition(tk)) {
      s.info("case B attempt inconclusive (position closed during the window)");
      continue;
    }
    const double slInWindow = s.eaPosition(tk)->sl;
    s.runUntil(t0 + W + 10 * MIN, [&](Terminal&) {
      const Position* p = s.eaPosition(tk);
      return !p || dir * (p->sl - entry) >= 0;
    });
    const Position* p = s.eaPosition(tk);
    if (!p) {
      s.info("case B attempt inconclusive (position closed before the stage was confirmed)");
      continue;
    }
    caseB = true;
    int ok = 0, rej = 0;
    for (const Ev& e : s.events())
      if (detailValue(e.detail, "ticket") == std::to_string(tk)) {
        if (e.code == "SL_MODIFY_OK" && e.ts * 1000 >= t0 + W) ok++;
        if (e.code == "SL_MODIFY_REJECT" && e.ts * 1000 < t0 + W) rej++;
      }
    s.check(std::fabs(slInWindow - sl0) < t.cfg.sym.point * 0.5, "case B: broker SL unchanged during the rejections");
    s.check(rej >= 1, "case B: SL_MODIFY_REJECT during the window", std::to_string(rej));
    s.check(ok >= 1, "case B: SL_MODIFY_OK after the rejections stop", std::to_string(ok));
    s.check(dir * (p->sl - entry) >= 0, "case B: broker SL at or beyond break-even after the window",
            "sl " + std::to_string(p->sl) + " entry " + std::to_string(entry));
  }
  s.check(caseB, "case B observed (confirmation after the rejections stop)");
  s.commonChecks();
  return s.finish();
}

// ====================================================================================
// netting_foreign_position
int scnNettingForeign(const RunOptions& base, const std::string& outDir) {
  Scenario s("netting_foreign_position", base, outDir, false, "edge", 3, "2021.01.04", 90);
  s.opt.cfg.acc.hedging = false;
  Fault f;
  std::string err;
  ParseFault("foreign:type=buy,volume=0.10,magic=0,comment=manual", f, err);
  f.fromMsc = s.opt.fromSec * 1000;
  s.opt.cfg.faults.push_back(f);
  if (!s.start()) return s.finish();
  Terminal& t = s.T();
  // the manual position must stay untouched on every tick
  long ident = 0;
  int touched = 0;
  std::string touchedWhy;
  s.tickHooks.push_back([&](Terminal& tt) {
    if (tt.positions.empty()) {
      if (ident != 0 && touched++ == 0) touchedWhy = "manual position disappeared at " + fmtTime(tt.nowMsc / 1000);
      return;
    }
    const Position& p = tt.positions[0];
    if (ident == 0) ident = p.identifier;
    if (p.identifier != ident || std::fabs(p.volume - 0.10) > 1e-9 || p.type != POSITION_TYPE_BUY || p.magic != 0 ||
        p.sl != 0 || p.tp != 0) {
      if (touched++ == 0) touchedWhy = "manual position changed at " + fmtTime(tt.nowMsc / 1000);
    }
  });
  int foreignRows = 0;
  auto count = [&]() {
    Csv sig;
    foreignRows = 0;
    if (readCsv(s.folder() + "/signals.csv", sig))
      for (size_t i = 0; i < sig.rows.size(); i++)
        if (sig.get(i, "status") == "VALID" && sig.get(i, "reason") == "FOREIGN_POSITION_NETTING") foreignRows++;
    return foreignRows;
  };
  s.runUntil(s.S.endMsc(), [&](Terminal&) { return count() >= 3; }, HOUR);
  count();
  s.check(ident != 0, "manual position (magic 0, BUY 0.10) opened on the netting account");
  s.check(foreignRows >= 1, "signals.csv: VALID signals with reason FOREIGN_POSITION_NETTING",
          std::to_string(foreignRows) + " rows until " + fmtTime(t.nowMsc / 1000));
  s.check(touched == 0, "manual position untouched", touchedWhy);
  int eaDeals = 0;
  for (const Deal& d : t.deals)
    if (d.magic == s.magic && d.type != DEAL_TYPE_BALANCE) eaDeals++;
  s.check(eaDeals == 0, "no deals by the EA", std::to_string(eaDeals));
  Csv sig;
  int executed = 0;
  if (readCsv(s.folder() + "/signals.csv", sig))
    for (size_t i = 0; i < sig.rows.size(); i++)
      if (sig.get(i, "status") == "VALID" && sig.get(i, "reason") == "EXECUTED") executed++;
  s.check(executed == 0, "no EXECUTED signals", std::to_string(executed));
  s.commonChecks();
  return s.finish();
}

// ====================================================================================
// min_lot_too_large
int scnMinLotTooLarge(const RunOptions& base, const std::string& outDir) {
  Scenario s("min_lot_too_large", base, outDir, false, "edge", 5, "2021.01.04", 90);
  s.opt.cfg.acc.deposit = 100.0;
  s.info("deposit 100 USD: risk 0.25% = 0.25 USD per trade, far below the risk of 0.01 lot");
  if (!s.start()) return s.finish();
  Terminal& t = s.T();
  int tooSmall = 0;
  auto count = [&]() {
    Csv sig;
    tooSmall = 0;
    if (readCsv(s.folder() + "/signals.csv", sig))
      for (size_t i = 0; i < sig.rows.size(); i++)
        if (sig.get(i, "status") == "VALID" && sig.get(i, "reason") == "LOT_TOO_SMALL") tooSmall++;
    return tooSmall;
  };
  s.runUntil(s.S.endMsc(), [&](Terminal&) { return count() >= 3; }, HOUR);
  count();
  s.check(tooSmall >= 2, "signals.csv: VALID signals rejected with LOT_TOO_SMALL",
          std::to_string(tooSmall) + " until " + fmtTime(t.nowMsc / 1000));
  int eaDeals = 0;
  for (const Deal& d : t.deals)
    if (d.magic == s.magic && d.type != DEAL_TYPE_BALANCE) eaDeals++;
  s.check(eaDeals == 0 && t.orders.empty(), "no orders/deals sent (never rounded up to the minimum lot)",
          std::to_string(eaDeals) + " deals");
  Csv sig;
  int executed = 0;
  if (readCsv(s.folder() + "/signals.csv", sig))
    for (size_t i = 0; i < sig.rows.size(); i++)
      if (sig.get(i, "status") == "VALID" &&
          (sig.get(i, "reason") == "EXECUTED" || sig.get(i, "reason").compare(0, 12, "ORDER_FAILED") == 0))
        executed++;
  s.check(executed == 0, "no EXECUTED / ORDER_FAILED signals", std::to_string(executed));
  s.commonChecks();
  return s.finish();
}

// ====================================================================================
// eur_account
int scnEurAccount(const RunOptions& base, const std::string& outDir) {
  Scenario s("eur_account", base, outDir, false, "edge", 3, "2021.01.04", 120);
  s.opt.cfg.acc.currency = "EUR";
  if (s.opt.cfg.acc.usdPerAccountCcy == 1.0) s.opt.cfg.acc.usdPerAccountCcy = 1.25;
  s.opt.cfg.acc.deposit = 100000.0;
  s.info("EUR account, EURUSD " + std::to_string(s.opt.cfg.acc.usdPerAccountCcy) + ", deposit 100000 EUR");
  if (!s.start()) return s.finish();
  const double riskPct = atof(g_inputs.effective("InpRiskPercent").c_str());
  size_t idx = 0;
  TradeRecord hit;
  bool found = false;
  int examined = 0;
  s.runUntil(s.S.endMsc(), [&](Terminal& tt) {
    for (; idx < tt.trades.size(); idx++) {
      const TradeRecord& r = tt.trades[idx];
      if (r.magic != s.magic) continue;
      examined++;
      double R = std::fabs(r.openPrice - r.slInitial);
      // closed by the broker SL while the SL was still the initial stop, without a large gap
      const Deal* out = nullptr;
      for (size_t k = tt.deals.size(); k-- > 0;)
        if (tt.deals[k].positionId == r.positionId && tt.deals[k].entry == DEAL_ENTRY_OUT) {
          out = &tt.deals[k];
          break;
        }
      bool atInitial = r.closeReason == DEAL_REASON_SL && out && std::fabs(out->sl - r.slInitial) < tt.cfg.sym.point * 0.5 &&
                       R > 0 && std::fabs(r.closePrice - r.slInitial) <= 0.1 * R;
      if (atInitial) {
        hit = r;
        found = true;
        return true;
      }
    }
    return false;
  });
  s.check(found, "an EA trade closed by its initial stop",
          found ? "position #" + std::to_string(hit.positionId) : std::to_string(examined) + " trades examined");
  if (found) {
    double loss = -(hit.profit + hit.commission + hit.swap);
    double expected = hit.equityAtOpen * riskPct / 100.0;
    double ratio = expected > 0 ? loss / expected : 0;
    char b[256];
    snprintf(b, sizeof b, "loss %.2f EUR, equity at open %.2f EUR x %.2f%% = %.2f EUR, ratio %.3f", loss,
             hit.equityAtOpen, riskPct, expected, ratio);
    s.check(ratio >= 0.85 && ratio <= 1.10, "realized loss at the initial stop ~ risk% of equity (in EUR)", b);
    s.check(std::fabs(ratio - 1.25) > 0.1 && std::fabs(ratio - 0.8) > 0.05,
            "no missing/double currency conversion (ratio not ~1.25 / ~0.8)", b);
  }
  std::string ri, ccy;
  if (readFile(s.folder() + "/run_info.csv", ri)) {
    std::stringstream ss(ri);
    std::string line;
    while (std::getline(ss, line)) {
      if (!line.empty() && line.back() == '\r') line.pop_back();
      if (line.compare(0, 17, "account_currency,") == 0) ccy = line.substr(17);
    }
  }
  s.check(ccy == "EUR", "run_info.csv: account_currency,EUR", ccy);
  s.commonChecks();
  return s.finish();
}

// ====================================================================================
// loss_lock_persist
int scnLossLockPersist(const RunOptions& base, const std::string& outDir) {
  Scenario s("loss_lock_persist", base, outDir, true, "edge", 7, "2021.01.04", 150);
  if (!s.start()) return s.finish();
  Terminal& t = s.T();
  const double maxDaily = atof(g_inputs.effective("InpMaxDailyLossPct").c_str());
  const double riskPct = atof(g_inputs.effective("InpRiskPercent").c_str());
  // gap size in R so that one stop-out loses clearly more than the daily limit
  const double gapR = std::max(3.0, 1.5 * maxDaily / std::max(0.01, riskPct));
  std::set<ulong> seen;
  std::set<int64_t> triedDays;
  bool lockedOnce = false, persisted = false, signalChecked = false;
  int attempts = 0;
  while (attempts < 6 && t.idx < t.endIdx && !t.eaCrashed) {
    const Position* np = nullptr;
    s.runUntil(s.S.endMsc(), [&](Terminal& tt) {
      for (const Position& p : tt.positions)
        if (p.magic == s.magic && !seen.count(p.ticket)) {
          seen.insert(p.ticket);
          int64_t sec = tt.nowMsc / 1000;
          int64_t day = sec / 86400;
          if (sec - day * 86400 < 13 * 3600 && !triedDays.count(day)) {
            np = &p;
            return true;
          }
        }
      return false;
    });
    if (!np) break;
    attempts++;
    const ulong tk = np->ticket;
    const int dir = np->type == POSITION_TYPE_BUY ? 1 : -1;
    const double R = std::fabs(np->priceOpen - np->sl);
    const int64_t day = t.nowMsc / 1000 / 86400;
    const int64_t dayEndMsc = (day + 1) * 86400 * 1000;
    triedDays.insert(day);
    // price gap against the position: the broker SL fills at the gap price
    Overlay ov;
    ov.knots = {{t.nowMsc + 1, 0.0}, {t.nowMsc + 2, -dir * gapR * R}};
    t.overlays.push_back(ov);
    s.info("attempt " + std::to_string(attempts) + ": position #" + std::to_string(tk) + " opened " +
           fmtTime(t.nowMsc / 1000) + ", price gap of " + std::to_string(gapR) + "R against it");
    int64_t gapAt = s.eaNow();
    s.runUntil(dayEndMsc, [&](Terminal&) { return s.countEvents("LOCK_DAY", gapAt) > 0; }, 10 * 1000);
    if (s.countEvents("LOCK_DAY", gapAt) == 0) {
      s.info("no LOCK_DAY after the gap (loss too small?) - next attempt");
      continue;
    }
    lockedOnce = true;
    int64_t lockAt = t.nowMsc;
    // restart (normal close, 2 min downtime) while the day is locked
    s.S.restart(2 * MIN, false);
    int64_t r = s.eaNow();
    int newIn = 0, samples = 0, unlockedPanel = 0, lockedPanel = 0;
    size_t dealsBefore = t.deals.size();
    s.runUntil(dayEndMsc - 1, [&](Terminal& tt) {
      if (!tt.comment.empty()) {
        samples++;
        if (tt.comment.find("Sperre: keine") != std::string::npos) unlockedPanel++;
        if (tt.comment.find("Sperre: Tag") != std::string::npos) lockedPanel++;
      }
      return false;
    }, MIN);
    for (size_t i = dealsBefore; i < t.deals.size(); i++)
      if (t.deals[i].magic == s.magic && t.deals[i].entry == DEAL_ENTRY_IN && t.deals[i].msc < dayEndMsc) newIn++;
    int opensAfter = s.countEvents("TRADE_OPEN", r);
    Csv sig;
    int validAfter = 0, lockReason = 0;
    std::string other;
    if (readCsv(s.folder() + "/signals.csv", sig))
      for (size_t i = 0; i < sig.rows.size(); i++) {
        int64_t ts = atoll(sig.get(i, "ts").c_str());
        if (ts >= r && ts * 1000 < dayEndMsc && sig.get(i, "status") == "VALID") {
          validAfter++;
          if (sig.get(i, "reason") == "LOCK_DAY")
            lockReason++;
          else
            other = sig.get(i, "reason");
        }
      }
    std::string a = " (attempt " + std::to_string(attempts) + ", locked " + fmtTime(lockAt / 1000) + ")";
    s.check(newIn == 0 && opensAfter == 0, "no new EA trades for the rest of the locked day after the restart" + a,
            std::to_string(newIn) + " IN deals, " + std::to_string(opensAfter) + " TRADE_OPEN");
    s.check(samples > 0 && unlockedPanel == 0 && lockedPanel > 0, "panel shows the day lock after the restart" + a,
            std::to_string(samples) + " samples, " + std::to_string(lockedPanel) + " locked, " +
                std::to_string(unlockedPanel) + " 'Sperre: keine'");
    persisted = true;
    if (validAfter > 0) {
      signalChecked = true;
      s.check(lockReason == validAfter, "VALID signals after the restart are rejected with LOCK_DAY" + a,
              std::to_string(lockReason) + "/" + std::to_string(validAfter) + (other.empty() ? "" : " other: " + other));
      break;
    }
    s.info("no VALID signal after the restart on that day - trying another day");
  }
  s.check(lockedOnce, "LOCK_DAY reached after a forced loss");
  s.check(persisted, "lock persisted across the restart (checked)");
  if (!signalChecked) s.info("no post-restart VALID signal on a locked day within " + std::to_string(attempts) + " attempts");
  s.check(signalChecked, "a post-restart signal on a locked day was observed and rejected");
  s.commonChecks();
  return s.finish();
}

// ====================================================================================
// tester_isolation
int scnTesterIsolation(const RunOptions& base, const std::string& outDir) {
  printf("==== scenario tester_isolation\n");
  int fails = 0, passes = 0;
  auto check = [&](bool ok, const std::string& what, const std::string& detail) {
    printf("%s tester_isolation: %s%s%s\n", ok ? "PASS" : "FAIL", what.c_str(), detail.empty() ? "" : (ok ? "  (" : " -- "),
           detail.empty() ? "" : (detail + (ok ? ")" : "")).c_str());
    (ok ? passes : fails)++;
  };
  RunOptions o = base;
  o.live = false;
  if (!o.ticksExplicit) o.ticksSpec = "synth:world=edge,seed=3";
  if (!o.rangeExplicit) {
    ParseServerTime("2021.01.04", o.fromSec);
    ParseServerTime("2021.02.15", o.toSec);
  }
  int64_t mid = o.fromSec + (o.toSec - o.fromSec) / 2;
  std::string holdout = FormatServerTime(mid, false).substr(0, 16);
  g_inputs.overrides["InpRunTag"] = "ISO";
  g_inputs.overrides["InpHoldoutStart"] = holdout;  // "yyyy.mm.dd hh:mi"
  printf("INFO tester_isolation: inputs InpRunTag=ISO InpHoldoutStart=\"%s\"\n", holdout.c_str());
  o.cfg.root = outDir + "/sim";
  o.cleanRoot = false;
  RemoveTree(o.cfg.root);
  const std::string agent = o.cfg.root + "/agent/MQL5/Files/GMLT";
  const std::string reports = o.cfg.root + "/common/Files/GML_Reports";
  double net[2] = {0, 0};
  size_t trades[2] = {0, 0};
  std::vector<std::string> before, after;
  std::string run2Folder;
  for (int run = 0; run < 2; run++) {
    o.cfg.out = outDir + "/run" + std::to_string(run + 1);
    before = listDir(agent, true);
    std::vector<std::string> repBefore = listDir(reports, true);
    Session S;
    std::string err;
    if (!S.open(o, err) || !S.startEA(err)) {
      check(false, "backtest " + std::to_string(run + 1) + " starts", err);
      return 1;
    }
    S.runToEnd();
    S.finish();
    S.writeReports(o.cfg.out, err);
    check(!S.term->eaCrashed, "run " + std::to_string(run + 1) + ": EA did not crash", S.term->crashMsg);
    net[run] = S.term->balance - S.term->cfg.acc.deposit;
    trades[run] = S.term->trades.size();
    after = listDir(agent, true);
    std::vector<std::string> added;
    for (const std::string& d : after)
      if (std::find(before.begin(), before.end(), d) == before.end()) added.push_back(d);
    check(added.size() == 1, "run " + std::to_string(run + 1) + ": exactly one new GMLT folder",
          added.empty() ? "none" : added[0]);
    if (added.size() == 1 && run == 1) run2Folder = agent + "/" + added[0];
    if (!added.empty()) check(added[0].compare(0, 4, "ISO_") == 0, "folder named <runTag>_<nonce>", added[0]);
    std::vector<std::string> repAfter = listDir(reports, true);
    check(repAfter.size() == repBefore.size() + 1, "run " + std::to_string(run + 1) + ": reports copied to COMMON GML_Reports",
          std::to_string(repAfter.size()) + " report folders");
    S.term.reset();
  }
  check(listDir(agent, true).size() == 2, "two separate GMLT folders", std::to_string(listDir(agent, true).size()));
  std::string initDetail;
  for (const Ev& e : readEvents(run2Folder))
    if (e.code == "INIT") initDetail = e.detail;
  check(detailValue(initDetail, "dataset") == "0", "second run starts with an empty dataset", initDetail);
  char b[160];
  snprintf(b, sizeof b, "run1 %zu trades %.2f, run2 %zu trades %.2f", trades[0], net[0], trades[1], net[1]);
  check(trades[0] == trades[1] && std::fabs(net[0] - net[1]) < 0.005, "identical results of both runs", b);
  check(!dirExists(o.cfg.root + "/terminal"), "nothing written to the live terminal sandbox", "");
  printf("SCENARIO tester_isolation %s (%d passed, %d failed checks)\n", fails ? "FAILED" : "PASSED", passes, fails);
  return fails ? 1 : 0;
}

// ====================================================================================
// fixed_target_tp_repair (review finding BRK-1): Fixed-Target exit, every market fill slips by
// 0.30, and every SLTP request is rejected until 60 s after the fill - the one-shot TP
// correction at entry fails. The EA must keep the TP at fill + 3R (1R from the real fill) and set it
// as soon as the broker accepts modifications again.
int scnFixedTargetTpRepair(const RunOptions& base, const std::string& outDir) {
  Scenario s("fixed_target_tp_repair", base, outDir, true, "edge", 11, "2021.01.04", 120);
  s.opt.cfg.slippage = 0.30;
  s.input("InpExitMode", "1");
  if (!s.start()) return s.finish();
  Terminal& t = s.T();
  const double tick = t.cfg.sym.tickSize > 0 ? t.cfg.sym.tickSize : t.cfg.sym.point;
  Fault f;
  std::string err;
  ParseFault("sltp_reject:retcodes=10016/10004", f, err);
  t.cfg.faults.push_back(f);
  const size_t fi = t.cfg.faults.size() - 1;
  std::set<ulong> seen;
  bool done = false;
  for (int attempt = 1; attempt <= 5 && !done; attempt++) {
    t.cfg.faults[fi].fromMsc = INT64_MIN;
    t.cfg.faults[fi].toMsc = INT64_MAX;
    const Position* np = nullptr;
    s.runUntil(s.S.endMsc(), [&](Terminal& tt) {
      for (const Position& p : tt.positions)
        if (p.magic == s.magic && !seen.count(p.ticket)) {
          np = &p;
          return true;
        }
      return false;
    });
    if (!np) break;
    const ulong tk = np->ticket;
    seen.insert(tk);
    const int dir = np->type == POSITION_TYPE_BUY ? 1 : -1;
    const double fill = np->priceOpen, sl0 = np->sl, tp0 = np->tp;
    const double want = std::round((fill + dir * 3.0 * std::fabs(fill - sl0)) / tick) * tick;
    const int64_t t0 = t.nowMsc;
    t.cfg.faults[fi].toMsc = t0 + 60 * 1000;
    s.info("attempt " + std::to_string(attempt) + ": position #" + std::to_string(tk) + " fill " + std::to_string(fill) +
           " sl " + std::to_string(sl0) + " tp " + std::to_string(tp0) + ", target from the fill " + std::to_string(want) +
           "; SLTP rejected until fill + 60 s");
    const std::string tks = "ticket=" + std::to_string(tk);
    // wait for the correction (or the end of the position)
    s.runUntil(std::min(s.S.endMsc(), t0 + 2 * HOUR), [&](Terminal&) {
      const Position* p = s.eaPosition(tk);
      return p == nullptr || std::fabs(p->tp - want) <= tick * 1.01;
    });
    const Position* p = s.eaPosition(tk);
    if (!p) {
      s.info("attempt " + std::to_string(attempt) + " inconclusive: position closed before the TP was corrected (" +
             std::to_string(s.countEvents("TP_REACHED_CLOSE", INT64_MIN, tks)) + " TP_REACHED_CLOSE)");
      continue;
    }
    done = true;
    s.check(std::fabs(tp0 - want) > tick * 1.01, "fill differs from the request: TP of the order is not the target",
            "tp " + std::to_string(tp0) + " target " + std::to_string(want));
    s.check(s.countEvents("TP_CORRECT_REJECT", INT64_MIN, tks) >= 1, "events.csv: TP_CORRECT_REJECT while rejected");
    int okEv = 0;
    for (const Ev& e : s.events())
      if (e.code == "TP_CORRECTED" && e.detail.find(tks) != std::string::npos && e.ts * 1000 >= t0 + 60 * 1000 - 1000) okEv++;
    s.check(okEv >= 1, "events.csv: TP_CORRECTED after the rejection window", std::to_string(okEv));
    s.check(std::fabs(p->tp - want) <= tick * 1.01, "broker TP = fill + 3R from the real fill",
            "tp " + std::to_string(p->tp) + " target " + std::to_string(want));
    s.check(std::fabs(p->sl - sl0) < tick * 0.5 || dir * (p->sl - sl0) > 0, "broker SL kept (or improved) by the TP repair");
  }
  s.check(done, "a position whose TP correction was rejected at entry occurs and stays open until the repair");
  s.commonChecks();
  return s.finish();
}

// ====================================================================================
// trades_cap_state_lost (review findings PERS-4 / BRK-3): InpMaxTradesPerDay = 1, state.bin and
// state.mir lost after the first trade of a day. The trade counter of the day must come from the
// broker history: no second entry on that day.
int scnTradesCapStateLost(const RunOptions& base, const std::string& outDir) {
  Scenario s("trades_cap_state_lost", base, outDir, true, "edge", 7, "2021.01.04", 90);
  s.input("InpMaxTradesPerDay", "1");
  if (!s.start()) return s.finish();
  Terminal& t = s.T();
  // the first EA trade that opens and closes on the same day, with >= 6 h of that day left: the
  // position limit no longer blocks a second entry, only the trade counter does
  ulong ticket = 0;
  int64_t day = 0;
  for (int attempt = 0; attempt < 20 && ticket == 0; attempt++) {
    ulong tk = 0;
    s.runUntil(s.S.endMsc(), [&](Terminal& tt) {
      for (const Position& p : tt.positions)
        if (p.magic == s.magic) {
          tk = p.ticket;
          return true;
        }
      return false;
    });
    if (!tk) break;
    const int64_t d0 = (t.nowMsc / 1000) / 86400;
    s.runUntil(s.S.endMsc(), [&](Terminal&) { return s.eaPosition(tk) == nullptr; });
    const int64_t d1 = (t.nowMsc / 1000) / 86400;
    if (d0 == d1 && (d1 + 1) * 86400 * 1000 - t.nowMsc >= 6 * HOUR) {
      ticket = tk;
      day = d0;
    }
  }
  s.check(ticket != 0, "an EA trade opens and closes early on the same day", ticket ? "#" + std::to_string(ticket) : "none");
  if (!ticket) return s.finish();
  const int64_t dayEndMsc = (day + 1) * 86400 * 1000;
  std::string folder = s.folder();
  int64_t r = s.eaNow();
  bool removed = false;
  s.check(s.S.restart(2 * MIN, false, [&] {
            removed = unlink((folder + "/state.bin").c_str()) == 0;
            removed = (unlink((folder + "/state.mir").c_str()) == 0) && removed;
          }),
          "EA restarts after state.bin + state.mir were deleted");
  s.check(removed, "state.bin and state.mir existed and were deleted");
  s.check(s.countEvents("STATE_NEW", r) + s.countEvents("STATE_RESET", r) >= 1, "events.csv: fresh state after the restart");
  s.runUntil(std::min(s.S.endMsc(), dayEndMsc - 1), [&](Terminal&) { return false; }, 10 * MIN);
  std::string tr;
  for (const Ev& e : s.events())
    if (e.code == "NEW_DAY" && e.ts >= r) {
      tr = detailValue(e.detail, "trades");
      break;
    }
  s.check(tr == "1", "events.csv: NEW_DAY after the restart counts the trade of the day from the broker history",
          "trades=" + tr);
  int entries = 0;
  for (const Deal& d : t.deals)
    if (d.magic == s.magic && d.entry == DEAL_ENTRY_IN && d.msc / 1000 / 86400 == day) entries++;
  Csv sig;
  int capped = 0;
  if (readCsv(folder + "/signals.csv", sig))
    for (size_t i = 0; i < sig.rows.size(); i++)
      if (atoll(sig.get(i, "ts").c_str()) >= r && sig.get(i, "reason") == "MAX_TRADES_DAY") capped++;
  s.info("signals rejected with MAX_TRADES_DAY after the restart on that day: " + std::to_string(capped));
  s.check(entries == 1, "exactly one EA entry on that day", std::to_string(entries));
  s.commonChecks();
  return s.finish();
}

// ====================================================================================
// period_reference_restart (review findings PERS-4a / PERS-4b, spec 6.2)
// A: restart during the daily break while an EA position has a floating loss: the EA sees the first
//    tick of the new day, so the day reference must be the equity at that tick (not the balance).
// B: account with credit 500, an EA trade closed with a loss today, state.bin + state.mir lost:
//    the EA did not see the day start, the reference is estimated as equity - floating - realized
//    P/L of the day (credit included) - the loss must count although credit > loss.
int scnPeriodReferenceRestart(const RunOptions& base, const std::string& outDir) {
  Scenario s("period_reference_restart", base, outDir, true, "edge", 7, "2021.01.04", 300);
  if (!s.start()) return s.finish();
  Terminal& t = s.T();
  auto tod = [&](int64_t msc) { return (int)((msc / 1000) % 86400); };
  auto newDayAfter = [&](int64_t r, std::string& eq, std::string& ref, int64_t* ts = nullptr) {
    for (const Ev& e : s.events())
      if (e.code == "NEW_DAY" && e.ts >= r) {
        eq = detailValue(e.detail, "equity");
        ref = detailValue(e.detail, "reference");
        if (ts) *ts = e.ts;
        return true;
      }
    return false;
  };
  auto isFriday = [](int64_t msc) { return (((msc / 1000 / 86400) + 4) % 7) == 5; };  // next open: Monday
  // ---- A
  bool caseA = false;
  const int64_t limitA = s.S.endMsc() - 170 * DAY;  // leave time for cases D, B, C
  for (int attempt = 1; attempt <= 60 && !caseA && t.nowMsc < limitA; attempt++) {
    // last ticks before the session end 23:55 (no ticks in the break: the condition is checked on ticks)
    bool ok = s.runUntil(limitA, [&](Terminal& tt) {
      int x = tod(tt.nowMsc);
      if (x < 23 * 3600 + 50 * 60 || x >= 23 * 3600 + 55 * 60 || isFriday(tt.nowMsc)) return false;
      return s.eaPosition() != nullptr && tt.equity < tt.balance - 1.0;
    }, MIN);
    if (!ok || !s.eaPosition() || t.nowMsc >= limitA) break;
    const int64_t brk = (t.nowMsc / 1000 / 86400) * 86400 * 1000 + (23 * 3600 + 57 * 60) * 1000LL;
    s.runUntil(brk, [&](Terminal&) { return false; });
    if (!s.eaPosition() || !(t.equity < t.balance - 1.0)) continue;
    int64_t r = s.eaNow();
    // balance + credit at the day start (no deals between 23:57 and 00:00, the market is closed) = the
    // EA's estimate equity - floating - realized P/L of the day if it treated the day start as missed
    const double estA = t.balance + t.credit;
    s.info("case A attempt " + std::to_string(attempt) + ": " + fmtTime(t.nowMsc / 1000) + " balance " +
           std::to_string(t.balance) + " equity " + std::to_string(t.equity) + " (EA position open, market closed)");
    // during the downtime: a foreign deal on another symbol at 00:05 of the new day, i.e. after the
    // day start but before the first gold tick (other markets trade in the gold daily break)
    int64_t foreignMsc = 0;
    if (!s.S.restart(20 * MIN, false, [&] {
          Deal fd;
          fd.ticket = t.nextDealTicket++;
          fd.msc = ((t.nowMsc / 1000 / 86400) + 1) * 86400 * 1000 + 5 * 60 * 1000;
          fd.type = DEAL_TYPE_BUY;
          fd.entry = DEAL_ENTRY_IN;
          fd.magic = 0;
          fd.positionId = (long)fd.ticket;
          fd.volume = 0.01;
          fd.price = 1.2;
          fd.commission = -0.07;
          fd.symbol = "EURUSD";
          fd.comment = "foreign";
          t.balance += fd.commission;
          fd.balanceAfter = t.balance;
          t.dealIndex[fd.ticket] = t.deals.size();
          t.deals.push_back(fd);
          foreignMsc = fd.msc;
        }))
      break;
    s.runUntil(s.S.endMsc(), [&](Terminal&) { return s.countEvents("NEW_DAY", r) > 0; }, MIN);
    std::string eq, ref;
    int64_t evTs = 0;
    if (!newDayAfter(r, eq, ref, &evTs)) continue;
    if (!(estA > atof(eq.c_str()) + 0.02)) {  // the gap moved the EA position out of the loss: not discriminating
      s.info("case A attempt " + std::to_string(attempt) + ": balance estimate " + std::to_string(estA) +
             " not above the equity " + eq + " at the first tick - skipped");
      continue;
    }
    caseA = true;
    s.check(foreignMsc >= (evTs - evTs % 86400) * 1000 && foreignMsc < evTs * 1000,
            "case A: foreign EURUSD deal booked in the daily break, in [day start, first gold tick)",
            "deal " + fmtTime(foreignMsc / 1000) + ", first tick " + fmtTime(evTs));
    s.check(!eq.empty() && eq == ref,
            "case A: NEW_DAY reference = equity at the first tick of the day (no balance estimate, a foreign "
            "deal in the break does not count as a missed day start)",
            "equity=" + eq + " reference=" + ref);
  }
  s.check(caseA, "case A observed (restart in the daily break with an EA position in floating loss and a foreign deal)");
  // ---- D: as A, but a fill on this symbol (manual BUY) at the session open + 10 ms, and the EA comes
  //         back 1.2 s / 5 s / 30 s later, still in the first minute of the day: the fill does not
  //         mark the day start as missed (reference = equity at the first tick, as for a running EA)
  // D4: as D (EA back 5 s after the open), but CopyTicks times out (hook copyTicksTimeout): the session
  //     table must say that 01:00 is the first trading minute, so the fill at the open does not count
  //     (an EA that skips the session check on a timeout fails). Only with a table whose sessions all
  //     open at or after 01:00: with an earlier-opening table the fill counts (documented limitation)
  const int64_t limitD = s.S.endMsc() - 110 * DAY;  // leave time for cases B and C
  bool anySess = false, table0100 = true;
  for (int d = 0; d < 7; d++)
    for (const auto& se : t.cfg.sym.sessions[d]) {
      anySess = true;
      if (se.first < 3600 || se.second <= se.first) table0100 = false;
    }
  const int needD = (anySess && table0100) ? 4 : 3;
  if (needD == 3) s.info("case D4 not run: the session table opens before 01:00");
  const int64_t backs[] = {1200, 5000, 30000, 5000};
  int doneD = 0;
  for (int attempt = 1; attempt <= 80 && doneD < needD && t.nowMsc < limitD; attempt++) {
    bool ok = s.runUntil(limitD, [&](Terminal& tt) {
      int x = tod(tt.nowMsc);
      if (x < 23 * 3600 + 50 * 60 || x >= 23 * 3600 + 55 * 60) return false;
      if (isFriday(tt.nowMsc)) return false;
      return s.eaPosition() != nullptr && tt.equity < tt.balance - 1.0;
    }, MIN);
    if (!ok || !s.eaPosition() || t.nowMsc >= limitD) break;
    const int64_t day0 = t.nowMsc / 1000 / 86400;
    s.runUntil(day0 * 86400 * 1000 + (23 * 3600 + 57 * 60) * 1000LL, [&](Terminal&) { return false; });
    if (!s.eaPosition() || !(t.equity < t.balance - 1.0)) continue;
    const int64_t r = s.eaNow();
    const double estD = t.balance + t.credit;  // balance + credit at the day start (see case A)
    const int64_t openMsc = (day0 + 1) * 86400 * 1000 + 3600 * 1000LL;  // session open 01:00
    const int64_t back = backs[doneD];
    const bool noTicks = (doneD == 3);
    // restart() measures the downtime from the clock after whileDown, which runs the broker alone up to
    // the fill time (an SL/TP on the session-open tick is booked first: deal history stays in time
    // order), so the EA is back at openMsc + back
    if (!s.S.restart(back - 10, false, [&] {
          t.copyTicksTimeout = noTicks;
          while (t.idx < t.endIdx && s.S.store.at(t.idx).msc < openMsc + 10) t.step();
          if (t.nowMsc < openMsc + 10) t.nowMsc = openMsc + 10;
          Deal fd;
          fd.ticket = t.nextDealTicket++;
          fd.msc = openMsc + 10;
          fd.type = DEAL_TYPE_BUY;
          fd.entry = DEAL_ENTRY_IN;
          fd.magic = 0;
          fd.positionId = (long)fd.ticket;
          fd.volume = 0.01;
          fd.price = 1800.0;
          fd.commission = -0.07;
          fd.symbol = t.cfg.sym.name;
          fd.comment = "manual";
          t.balance += fd.commission;
          fd.balanceAfter = t.balance;
          t.dealIndex[fd.ticket] = t.deals.size();
          t.deals.push_back(fd);
        })) {
      t.copyTicksTimeout = false;
      break;
    }
    s.runUntil(s.S.endMsc(), [&](Terminal&) { return s.countEvents("NEW_DAY", r) > 0; }, MIN);
    t.copyTicksTimeout = false;
    std::string eq, ref;
    int64_t evTs = 0;
    for (const Ev& e : s.events())
      if (e.code == "NEW_DAY" && e.ts >= r) {
        eq = detailValue(e.detail, "equity");
        ref = detailValue(e.detail, "reference");
        evTs = e.ts;
        break;
      }
    if (eq.empty()) continue;
    const int x = (int)(evTs % 86400);
    if (x < 3600 || x >= 3660) {  // first tick not in the first minute (tick gap): not this case
      s.info("case D attempt " + std::to_string(attempt) + ": first tick " + fmtTime(evTs) + " after the first minute - skipped");
      continue;
    }
    if (!(estD > atof(eq.c_str()) + 0.02)) {  // the gap moved the EA position out of the loss: not discriminating
      s.info("case D attempt " + std::to_string(attempt) + ": balance estimate " + std::to_string(estD) +
             " not above the equity " + eq + " at the first tick - skipped");
      continue;
    }
    doneD++;
    s.info("case D" + std::string(noTicks ? "4" : "") + ": own-symbol fill at the open, EA back at open + " +
           std::to_string(back) + " ms, first tick " + fmtTime(evTs) + (noTicks ? ", CopyTicks timeout" : ""));
    s.check(eq == ref,
            std::string(noTicks ? "case D4 (CopyTicks timeout: the session table decides" : "case D (") + "back +" +
                std::to_string(back) + " ms): NEW_DAY reference = equity at the first tick",
            "equity=" + eq + " reference=" + ref);
  }
  s.check(doneD == needD,
          "case D observed " + std::to_string(needD) +
              " times (own-symbol fill at the session open, EA back in the first minute" +
              (needD == 4 ? "; D4 with CopyTicks timeout)" : ")"),
          std::to_string(doneD) + " of " + std::to_string(needD));
  // ---- B: losing EA trade closed today, state lost, restart the same day (credit account)
  // ---- C: as B, but the terminal's local M1 history is still stale at the restart (newest bar from
  //         the previous day): the realized loss of the day must still count (finding PERS-4a-stale-m1)
  t.credit = 500.0;
  s.info("credit set to 500");
  std::set<ulong> seenOut;
  for (const Deal& d : t.deals) seenOut.insert(d.ticket);
  // C2: as C, but the loss is in the first 30 s of a minute and the EA is back 20 s later, so its first
  //     tick is in the same minute as the loss (mid-session: the loss still counts with stale history).
  //     An attempt counts only if the loss is the only own-symbol trade deal of the day before its minute
  //     (losing position opened on an earlier day): otherwise an earlier deal marks the day as missed even
  //     for an EA that ignores the current minute.
  // C3: as C2, but the tick history is not available at the restart (scenario hook
  //     Terminal::copyTicksTimeout: CopyTicks returns no tick with ERR_HISTORY_TIMEOUT): the session table
  //     is already open before the current minute, so the loss still counts (the opposite outcome of the
  //     session table is case D4).
  // B, C, C2 and C3 count an attempt only if the realized P/L of the day is a net loss of more than 1.05
  // (the checks assert reference > equity + 1; a smaller net loss L gives reference = equity + L, not
  // clearly above the equity + 1 in the 2-decimal NEW_DAY values; with a net gain the EA keeps the equity)
  // and smaller than the credit (a loss >= credit puts even a balance-based estimate at or above the
  // equity, so it does not test that the loss counts although credit > loss).
  auto lossRestart = [&](const char* tag, bool staleM1, bool sameMin, bool noTicks) {
    for (int attempt = 1; attempt <= 60; attempt++) {
      const Deal* lossOut = nullptr;
      bool ok = s.runUntil(s.S.endMsc(), [&](Terminal& tt) {
        for (const Deal& d : tt.deals)
          if (d.magic == s.magic && d.entry == DEAL_ENTRY_OUT && !seenOut.count(d.ticket)) {
            seenOut.insert(d.ticket);
            if (d.profit + d.commission < -1.0 && tod(d.msc) >= 2 * 3600 && tod(d.msc) < 20 * 3600 &&
                s.eaPosition() == nullptr && (!sameMin || (d.msc / 1000) % 60 < 30)) {
              lossOut = &d;
              return true;
            }
          }
        return false;
      });
      if (!ok || !lossOut) return false;
      const Deal loss = *lossOut;  // t.deals can grow (and reallocate) after the restart
      const int64_t day = (t.nowMsc / 1000) / 86400;
      if (sameMin) {
        const int64_t lossMin = loss.msc / 60000 * 60000;
        bool earlier = false;
        for (const Deal& d : t.deals)
          if (d.symbol == t.cfg.sym.name && (d.type == DEAL_TYPE_BUY || d.type == DEAL_TYPE_SELL) &&
              d.reason != DEAL_REASON_ROLLOVER && d.reason != DEAL_REASON_VMARGIN && d.reason != DEAL_REASON_SPLIT &&
              d.msc >= day * 86400 * 1000 && d.msc < lossMin) {
            earlier = true;
            break;
          }
        if (earlier) {
          s.info(std::string("case ") + tag + " attempt " + std::to_string(attempt) +
                 ": own-symbol deal of the day before the minute of the loss at " + fmtTime(loss.msc / 1000) +
                 " - skipped");
          continue;
        }
      }
      double pl = 0;
      for (const Deal& d : t.deals)
        if ((d.type == DEAL_TYPE_BUY || d.type == DEAL_TYPE_SELL) && d.msc / 1000 / 86400 == day)
          pl += d.profit + d.commission + d.swap + d.fee;
      // the EA uses max(equity, equity - floating - P/L): only a net loss of the day of more than 1 (margin
      // for the 2-decimal NEW_DAY values) puts the estimate above the equity + 1; a loss >= credit is not this case
      if (!(pl < -1.05) || -pl >= t.credit) {
        s.info(std::string("case ") + tag + " attempt " + std::to_string(attempt) + ": realized P/L of the day " +
               std::to_string(pl) + " not in (-credit, -1.05) - skipped");
        continue;
      }
      std::string folder = s.folder();
      int64_t r = s.eaNow();
      s.info(std::string("case ") + tag + " attempt " + std::to_string(attempt) + ": " + fmtTime(t.nowMsc / 1000) +
             " loss " + std::to_string(loss.profit + loss.commission) + " at " + fmtTime(loss.msc / 1000) +
             ", realized P/L today " + std::to_string(pl) + ", balance " + std::to_string(t.balance) + " credit " +
             std::to_string(t.credit) + " equity " + std::to_string(t.equity) + "; state deleted, restart in " +
             (sameMin ? "20 s" : "2 min") +
             (staleM1 ? ", local M1 history stale (newest bar before the day start)" : "") +
             (noTicks ? ", tick history not available (CopyTicks timeout)" : ""));
      bool removed = false;
      if (!s.S.restart(sameMin ? 20000 : 2 * MIN, false, [&] {
            removed = unlink((folder + "/state.bin").c_str()) == 0;
            removed = (unlink((folder + "/state.mir").c_str()) == 0) && removed;
            if (staleM1) t.staleM1BeforeSec = day * 86400;
            t.copyTicksTimeout = noTicks;
          })) {
        t.staleM1BeforeSec = 0;
        t.copyTicksTimeout = false;
        return false;
      }
      s.runUntil(s.S.endMsc(), [&](Terminal&) { return s.countEvents("NEW_DAY", r) > 0; }, MIN);
      t.staleM1BeforeSec = 0;
      t.copyTicksTimeout = false;
      std::string eq, ref;
      int64_t evTs = 0;
      if (!removed || !newDayAfter(r, eq, ref, &evTs)) continue;
      if (sameMin && evTs / 60 != loss.msc / 1000 / 60) {
        s.info(std::string("case ") + tag + " attempt " + std::to_string(attempt) + ": first tick " + fmtTime(evTs) +
               " not in the minute of the loss - skipped");
        continue;
      }
      const double expect = atof(eq.c_str()) - pl;  // no EA position open: floating 0
      s.check(std::fabs(atof(ref.c_str()) - expect) < 0.02,
              std::string("case ") + tag + ": reference = equity - realized P/L of the day (credit counted, offline loss counted)",
              "equity=" + eq + " reference=" + ref + " expected=" + std::to_string(expect));
      s.check(atof(ref.c_str()) > atof(eq.c_str()) + 1.0,
              std::string("case ") + tag + ": reference above the equity although credit > loss",
              "equity=" + eq + " reference=" + ref);
      return true;
    }
    return false;
  };
  bool caseB = lossRestart("B", false, false, false);
  s.check(caseB, "case B observed (losing EA trade, state lost the same day, credit account)");
  bool caseC = lossRestart("C", true, false, false);
  s.check(caseC, "case C observed (as B with stale local M1 history at the restart)");
  bool caseC2 = lossRestart("C2", true, true, false);
  s.check(caseC2, "case C2 observed (as C, first tick in the same minute as the loss)");
  bool caseC3 = lossRestart("C3", true, true, true);
  s.check(caseC3, "case C3 observed (as C2, tick history not available: the session table decides)");
  // ---- E: broker bookkeeping deals on this symbol in the daily break (swap by reopening: OUT with the
  //         swap/P&L and IN, DEAL_REASON_ROLLOVER at 00:00), EA back at 00:30: no evidence of a missed
  //         day start (reference = equity at the first tick, no lock on the first tick)
  bool caseE = false;
  for (int attempt = 1; attempt <= 40 && !caseE; attempt++) {
    bool ok = s.runUntil(s.S.endMsc() - 2 * DAY, [&](Terminal& tt) {
      int x = tod(tt.nowMsc);
      return x >= 23 * 3600 + 50 * 60 && x < 23 * 3600 + 55 * 60 && !isFriday(tt.nowMsc);
    }, MIN);
    if (!ok) break;
    const int64_t day0 = t.nowMsc / 1000 / 86400;
    s.runUntil(day0 * 86400 * 1000 + (23 * 3600 + 57 * 60) * 1000LL, [&](Terminal&) { return false; });
    const int64_t r = s.eaNow();
    const double estE = t.balance + t.credit;  // balance + credit at the day start, before the bookings
    const int64_t midnight = (day0 + 1) * 86400 * 1000;
    if (!s.S.restart(midnight + 30 * MIN - t.nowMsc, false, [&] {
          for (int k = 0; k < 2; k++) {
            Deal fd;
            fd.ticket = t.nextDealTicket++;
            fd.msc = midnight;
            fd.type = k == 0 ? DEAL_TYPE_SELL : DEAL_TYPE_BUY;
            fd.entry = k == 0 ? DEAL_ENTRY_OUT : DEAL_ENTRY_IN;
            fd.reason = DEAL_REASON_ROLLOVER;
            fd.magic = 0;
            fd.positionId = 777777;
            fd.volume = 0.10;
            fd.price = 1800.0;
            fd.profit = k == 0 ? -150.0 : 0.0;
            fd.swap = k == 0 ? -5.0 : 0.0;
            fd.symbol = t.cfg.sym.name;
            fd.comment = "rollover";
            t.balance += fd.profit + fd.swap;
            fd.balanceAfter = t.balance;
            t.dealIndex[fd.ticket] = t.deals.size();
            t.deals.push_back(fd);
          }
        }))
      break;
    s.runUntil(s.S.endMsc(), [&](Terminal&) { return s.countEvents("NEW_DAY", r) > 0; }, MIN);
    std::string eq, ref;
    int64_t evTs = 0;
    if (!newDayAfter(r, eq, ref, &evTs)) continue;
    if (!(estE > atof(eq.c_str()) + 0.02)) {
      s.info("case E attempt " + std::to_string(attempt) + ": balance estimate " + std::to_string(estE) +
             " not above the equity " + eq + " at the first tick - skipped");
      continue;
    }
    caseE = true;
    s.info("case E: rollover deals at " + fmtTime(midnight / 1000) + ", first tick " + fmtTime(evTs));
    s.check(eq == ref, "case E: NEW_DAY reference = equity at the first tick (rollover deals in the break do not count)",
            "equity=" + eq + " reference=" + ref);
    s.check([&] {
              for (const Ev& e : s.events())
                if (e.code == "LOCK_DAY" && e.ts >= evTs - evTs % 86400 && e.ts <= evTs) return false;
              return true;
            }(),
            "case E: no day lock on the first tick");
  }
  s.check(caseE, "case E observed (rollover bookkeeping deals in the daily break)");
  s.commonChecks();
  return s.finish();
}

struct Entry {
  const char* name;
  int (*fn)(const RunOptions&, const std::string&);
};
const Entry kScenarios[] = {
    {"restart_open_trade", scnRestartOpenTrade},
    {"restart_state_lost", scnRestartStateLost},
    {"corrupt_model", scnCorruptModel},
    {"sl_reject_fast_move", scnSlRejectFastMove},
    {"netting_foreign_position", scnNettingForeign},
    {"min_lot_too_large", scnMinLotTooLarge},
    {"eur_account", scnEurAccount},
    {"loss_lock_persist", scnLossLockPersist},
    {"tester_isolation", scnTesterIsolation},
    {"fixed_target_tp_repair", scnFixedTargetTpRepair},
    {"trades_cap_state_lost", scnTradesCapStateLost},
    {"period_reference_restart", scnPeriodReferenceRestart},
};

}  // namespace

std::vector<std::string> ScenarioNames() {
  std::vector<std::string> v;
  for (const Entry& e : kScenarios) v.push_back(e.name);
  return v;
}

int RunScenario(const std::string& name, const RunOptions& base, const std::string& outDir) {
  for (const Entry& e : kScenarios)
    if (name == e.name) {
      MakeDirs(outDir);
      double w0 = WallSeconds();
      int rc = e.fn(base, outDir);
      printf("INFO %s: wall time %.1f s, output %s\n", name.c_str(), WallSeconds() - w0, outDir.c_str());
      return rc;
    }
  fprintf(stderr, "mt5sim: unknown scenario '%s' (see list-scenarios)\n", name.c_str());
  return 2;
}

}  // namespace mt5sim
