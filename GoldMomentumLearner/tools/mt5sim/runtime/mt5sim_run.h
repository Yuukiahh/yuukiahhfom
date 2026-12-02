// mt5sim_run.h - run harness shared by the runner CLI and the scenario framework.
#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "mt5sim_core.h"

namespace mt5sim {

struct RunOptions {
  SimConfig cfg;
  std::string ticksSpec = "synth:world=null,seed=1";
  std::string cacheDir;
  int64_t fromSec = 0;  // EA start (server time)
  int64_t toSec = 0;    // end (exclusive)
  int warmupDays = -1;  // history before fromSec available to CopyRates (-1: 30 backtest / 200 live)
  bool live = false;
  // live restarts
  int restartEveryDays = 0;
  std::vector<int64_t> restartAt;  // server times (seconds)
  int downtimeMin = 0;
  bool killOnRestart = false;  // restart without OnDeinit (terminal crash)
  bool staleRestart = false;   // after a restart OnInit and the first timer event see the cached last quote
                               // from before the downtime (terminal not yet reconnected), as in real MT5
  bool cleanRoot = false;      // delete the simulated installation before the run
  bool verbose = true;
  bool progress = false;
  // set by the CLI when the user chose them (scenarios otherwise use their own defaults)
  bool ticksExplicit = false;
  bool rangeExplicit = false;
};

// One simulated terminal session (tick store + terminal + EA)
class Session {
 public:
  RunOptions opt;
  TickStore store;
  std::unique_ptr<Terminal> term;
  double wallStart = 0;
  double setupWall = 0;  // tick source resolution + warm-up (wall seconds)
  double eaWall = 0;
  std::string tickPath;

  bool open(const RunOptions& o, std::string& err);   // resolve ticks, warm-up history
  bool startEA(std::string& err);                     // first start (checks input overrides)
  // process ticks while tick time < untilMsc and !stop(); returns false when ticks are exhausted
  bool runUntil(int64_t untilMsc, const std::function<bool(Terminal&)>& stop = nullptr);
  // stop the EA, run the broker alone for downtime, start the EA again
  bool restart(int64_t downtimeMs, bool kill, const std::function<void()>& whileDown = nullptr);
  bool runToEnd();  // to opt.toSec with the scheduled restarts (live)
  void finish();    // tester: close positions, OnTester, OnDeinit; live: OnDeinit(REASON_CLOSE)
  bool writeReports(const std::string& dir, std::string& err);
  int64_t endMsc() const { return opt.toSec * 1000; }
  double elapsed() const;
};

double WallSeconds();
bool RemoveTree(const std::string& path);
bool MakeDirs(const std::string& path);
std::string JsonEscape(const std::string& s);

// scenarios (scenarios.cpp)
int RunScenario(const std::string& name, const RunOptions& base, const std::string& outDir);
std::vector<std::string> ScenarioNames();

}  // namespace mt5sim
