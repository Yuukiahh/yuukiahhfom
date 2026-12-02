// ticks.h - tick sources for mt5sim: binary tick store (mmap), synthetic generator
// (worlds "null" and "edge"), MT5 tick CSV import.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace mt5sim {

#pragma pack(push, 1)
struct TickRec {
  int64_t msc;  // server time in milliseconds
  int32_t bid;  // price in file points
  int32_t ask;
};
struct TickFileHeader {
  char magic[8];       // "MT5STK1\0"
  uint32_t version;    // 1
  uint32_t digits;     // price digits of the stored points
  double point;        // 10^-digits
  uint64_t count;      // number of TickRec records
  int64_t firstMsc;
  int64_t lastMsc;
  char description[208];
};
#pragma pack(pop)
static_assert(sizeof(TickRec) == 16, "TickRec size");
static_assert(sizeof(TickFileHeader) == 256, "TickFileHeader size");

// Read-only, memory mapped tick store (sorted by msc, non-decreasing).
class TickStore {
 public:
  TickStore();
  ~TickStore();
  TickStore(const TickStore&) = delete;
  TickStore& operator=(const TickStore&) = delete;
  bool open(const std::string& path, std::string& err);
  void close();
  size_t size() const { return n_; }
  const TickRec& at(size_t i) const { return recs_[i]; }
  double point() const { return point_; }
  int digits() const { return digits_; }
  // first index with msc >= t (size() if none)
  size_t lowerBound(int64_t msc) const;
  // first index with msc > t
  size_t upperBound(int64_t msc) const;
  const std::string& path() const { return path_; }
  std::string description() const;

 private:
  void* map_;
  size_t mapLen_;
  const TickRec* recs_;
  size_t n_;
  double point_;
  int digits_;
  std::string path_;
  std::string desc_;
};

// Streaming writer of tick files.
class TickWriter {
 public:
  TickWriter();
  ~TickWriter();
  bool open(const std::string& path, int digits, const std::string& description, std::string& err);
  void add(int64_t msc, int32_t bid, int32_t ask);
  bool finish(std::string& err);  // writes header and atomically renames tmp -> path
  uint64_t count() const { return count_; }

 private:
  FILE* f_;
  std::string path_, tmp_;
  int digits_;
  std::string desc_;
  uint64_t count_;
  int64_t first_, last_;
  std::vector<TickRec> buf_;
  bool flush();
};

// --------------------------------------------------------------------------------------
// Synthetic generator
struct GenParams {
  std::string world = "null";  // "null" | "edge"
  uint64_t seed = 1;
  int64_t fromSec = 0;  // inclusive server time (seconds)
  int64_t toSec = 0;    // exclusive
  int digits = 2;
  double startPrice = 1850.0;
  double annualVol = 0.16;        // annualised volatility of the mid price
  double lowBound = 1800.0;       // price band: mid reflected 5 spreads inside, restoring drift near the edges
  double highBound = 2700.0;
  double baseSpread = 0.18;       // typical spread in liquid hours (price units)
  double jumpsPerDay = 0.35;      // Poisson rate of price jumps
  double weekendGapSd = 3.5;      // sd of the weekend gap (price units)
  double tickRateScale = 1.0;     // multiplies the tick arrival rate
  // planted effect (world "edge")
  double edgeStrength = 1.0;      // multiplies both drifts below
  double edgeContAtr = 1.6;       // continuation drift over the episode (in ATR(14) M5) if liquid & very tight
  double edgeRevAtr = 0.9;        // mean-reversion drift otherwise
  double edgeTightAtr = 2.2;      // range considered tight (rangeW <= x*ATR)
  double edgeVeryTightAtr = 2.0;  // very tight
  int edgeLiquidFrom = 8;         // liquid hours [from,to) server time
  int edgeLiquidTo = 17;
  // edge_mode: 0 = step (continuation only if liquid && very tight, else reversion; default)
  //            1 = smooth: signed drift (ATR) = strength * (base + todAmp*cos(2pi*(hour-todPeak)/24)
  //                + rangeSlope*(rangeRef - rangeW/ATR)), i.e. linear in features a linear learner sees
  int edgeMode = 0;
  double edgeBase = -0.2;
  double edgeTodAmp = 1.0;
  double edgeTodPeak = 12.5;
  double edgeRangeSlope = 0.8;
  double edgeRangeRef = 1.6;
  int edgeMinMinutes = 60;        // episode duration uniform in [min,max] minutes
  int edgeMaxMinutes = 180;
  int sessionStartMin = 60;       // daily session 01:00 ..
  int sessionEndMin = 23 * 60 + 55;  // .. 23:55 (Mon..Fri)
  std::string describe() const;
  std::string cacheKey() const;
};
struct GenStats {
  uint64_t ticks = 0;
  uint64_t edgeEvents = 0;
  uint64_t contEvents = 0;
  uint64_t revEvents = 0;
  double minPrice = 1e300, maxPrice = -1e300;
};
bool GenerateSyntheticTicks(const GenParams& p, const std::string& outPath, GenStats& st, std::string& err);
// key=value list of a synth spec (without "synth:"): world, seed, start_price, low, high, vol, spread,
// jumps, weekend_gap, rate, edge_strength, edge_cont_atr, edge_rev_atr, edge_tight_atr,
// edge_very_tight_atr, edge_liquid_from, edge_liquid_to, edge_min_minutes, edge_max_minutes, epoch
bool ParseSynthSpec(const std::string& keyValues, GenParams& gp, int64_t* epochOut, std::string& err);

// MT5 tick CSV export (<DATE>\t<TIME>\t<BID>\t<ASK>\t<LAST>\t<VOLUME>\t<FLAGS>) -> tick file.
bool ConvertMt5TickCsv(const std::string& csvPath, const std::string& outPath, int digits, std::string& err,
                       uint64_t* rowsOut = nullptr);

// Resolves a tick source spec into a tick file path (generating / converting into cacheDir
// when needed).  Specs:  synth:world=edge,seed=7[,key=value...]  |  file:/path.ticks  |
// csv:/path.csv  (from/to: generation range for synth)
bool ResolveTickSource(const std::string& spec, const std::string& cacheDir, int64_t fromSec, int64_t toSec,
                       int digits, std::string& pathOut, std::string& err, bool verbose);

// helpers shared with the runner
bool ParseServerTime(const std::string& s, int64_t& out);  // yyyy.mm.dd[ hh:mi[:ss]] or epoch
std::string FormatServerTime(int64_t t, bool seconds = true);
int64_t DaysFromCivil(int y, unsigned m, unsigned d);
void CivilFromDays(int64_t z, int& y, unsigned& m, unsigned& d);

}  // namespace mt5sim
