// ticks.cpp - tick store / writer, synthetic generator, MT5 tick CSV import.
#include "ticks.h"

#include <dirent.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <deque>
#include <map>
#include <sstream>

namespace mt5sim {

// ------------------------------------------------------------------------------------
// civil date helpers (proleptic Gregorian, H. Hinnant's algorithms)
int64_t DaysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const int64_t era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (int64_t)doe - 719468;
}
void CivilFromDays(int64_t z, int& y, unsigned& m, unsigned& d) {
  z += 719468;
  const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  const unsigned doe = (unsigned)(z - era * 146097);
  const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  y = (int)(yoe + era * 400);
  const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const unsigned mp = (5 * doy + 2) / 153;
  d = doy - (153 * mp + 2) / 5 + 1;
  m = mp + (mp < 10 ? 3 : -9);
  y += (m <= 2);
}

static int64_t floorDiv(int64_t a, int64_t b) {
  int64_t q = a / b;
  if ((a % b != 0) && ((a < 0) != (b < 0))) q--;
  return q;
}

std::string FormatServerTime(int64_t t, bool seconds) {
  int64_t days = floorDiv(t, 86400);
  int64_t sod = t - days * 86400;
  int y;
  unsigned m, d;
  CivilFromDays(days, y, m, d);
  char buf[64];
  if (seconds)
    snprintf(buf, sizeof buf, "%04d.%02u.%02u %02d:%02d:%02d", y, m, d, (int)(sod / 3600), (int)(sod / 60 % 60),
             (int)(sod % 60));
  else
    snprintf(buf, sizeof buf, "%04d.%02u.%02u %02d:%02d", y, m, d, (int)(sod / 3600), (int)(sod / 60 % 60));
  return buf;
}

bool ParseServerTime(const std::string& in, int64_t& out) {
  std::string s = in;
  while (!s.empty() && isspace((unsigned char)s.back())) s.pop_back();
  size_t b = 0;
  while (b < s.size() && isspace((unsigned char)s[b])) b++;
  s = s.substr(b);
  if (s.empty()) return false;
  bool allDigits = true;
  for (size_t i = 0; i < s.size(); i++)
    if (!(isdigit((unsigned char)s[i]) || (i == 0 && s[i] == '-'))) allDigits = false;
  if (allDigits) {
    out = strtoll(s.c_str(), nullptr, 10);
    return true;
  }
  int y = 0, mo = 0, d = 0, h = 0, mi = 0, se = 0;
  char sep1 = 0, sep2 = 0;
  int n = sscanf(s.c_str(), "%d%c%d%c%d", &y, &sep1, &mo, &sep2, &d);
  if (n != 5 || (sep1 != '.' && sep1 != '-') || (sep2 != '.' && sep2 != '-')) return false;
  size_t sp = s.find_first_of(" T");
  if (sp != std::string::npos) {
    int k = sscanf(s.c_str() + sp + 1, "%d:%d:%d", &h, &mi, &se);
    if (k < 2) return false;
  }
  if (mo < 1 || mo > 12 || d < 1 || d > 31 || h < 0 || h > 24 || mi < 0 || mi > 59 || se < 0 || se > 59) return false;
  out = DaysFromCivil(y, (unsigned)mo, (unsigned)d) * 86400 + h * 3600 + mi * 60 + se;
  return true;
}

static uint64_t fnv1a(const std::string& s) {
  uint64_t h = 1469598103934665603ULL;
  for (unsigned char c : s) {
    h ^= c;
    h *= 1099511628211ULL;
  }
  return h;
}

// ------------------------------------------------------------------------------------
// TickStore
TickStore::TickStore() : map_(nullptr), mapLen_(0), recs_(nullptr), n_(0), point_(0.01), digits_(2) {}
TickStore::~TickStore() { close(); }
void TickStore::close() {
  if (map_) munmap(map_, mapLen_);
  map_ = nullptr;
  mapLen_ = 0;
  recs_ = nullptr;
  n_ = 0;
}
bool TickStore::open(const std::string& path, std::string& err) {
  close();
  int fd = ::open(path.c_str(), O_RDONLY);
  if (fd < 0) {
    err = "cannot open tick file " + path + ": " + strerror(errno);
    return false;
  }
  struct stat st;
  if (fstat(fd, &st) != 0 || (size_t)st.st_size < sizeof(TickFileHeader)) {
    ::close(fd);
    err = "tick file too small: " + path;
    return false;
  }
  mapLen_ = (size_t)st.st_size;
  map_ = mmap(nullptr, mapLen_, PROT_READ, MAP_SHARED, fd, 0);
  ::close(fd);
  if (map_ == MAP_FAILED) {
    map_ = nullptr;
    err = "mmap failed for " + path;
    return false;
  }
  madvise(map_, mapLen_, MADV_SEQUENTIAL);
  const TickFileHeader* h = (const TickFileHeader*)map_;
  if (memcmp(h->magic, "MT5STK1", 7) != 0 || h->version != 1) {
    err = "not an mt5sim tick file (bad magic): " + path;
    close();
    return false;
  }
  if (sizeof(TickFileHeader) + h->count * sizeof(TickRec) != mapLen_) {
    err = "tick file size does not match header count (truncated?): " + path;
    close();
    return false;
  }
  n_ = (size_t)h->count;
  digits_ = (int)h->digits;
  point_ = h->point;
  recs_ = (const TickRec*)((const char*)map_ + sizeof(TickFileHeader));
  path_ = path;
  desc_ = std::string(h->description, strnlen(h->description, sizeof h->description));
  return true;
}
size_t TickStore::lowerBound(int64_t msc) const {
  size_t lo = 0, hi = n_;
  while (lo < hi) {
    size_t mid = (lo + hi) / 2;
    if (recs_[mid].msc < msc)
      lo = mid + 1;
    else
      hi = mid;
  }
  return lo;
}
size_t TickStore::upperBound(int64_t msc) const {
  size_t lo = 0, hi = n_;
  while (lo < hi) {
    size_t mid = (lo + hi) / 2;
    if (recs_[mid].msc <= msc)
      lo = mid + 1;
    else
      hi = mid;
  }
  return lo;
}
std::string TickStore::description() const { return desc_; }

// ------------------------------------------------------------------------------------
// TickWriter
TickWriter::TickWriter() : f_(nullptr), digits_(2), count_(0), first_(0), last_(0) {}
TickWriter::~TickWriter() {
  if (f_) {
    fclose(f_);
    unlink(tmp_.c_str());
  }
}
bool TickWriter::open(const std::string& path, int digits, const std::string& description, std::string& err) {
  path_ = path;
  tmp_ = path + ".tmp" + std::to_string((long)getpid());
  digits_ = digits;
  desc_ = description;
  f_ = fopen(tmp_.c_str(), "wb");
  if (!f_) {
    err = "cannot create " + tmp_ + ": " + strerror(errno);
    return false;
  }
  TickFileHeader h;
  memset(&h, 0, sizeof h);
  if (fwrite(&h, sizeof h, 1, f_) != 1) {
    err = "write error";
    return false;
  }
  buf_.reserve(1 << 16);
  return true;
}
bool TickWriter::flush() {
  if (buf_.empty()) return true;
  bool ok = fwrite(buf_.data(), sizeof(TickRec), buf_.size(), f_) == buf_.size();
  buf_.clear();
  return ok;
}
void TickWriter::add(int64_t msc, int32_t bid, int32_t ask) {
  if (count_ == 0) first_ = msc;
  last_ = msc;
  TickRec r;
  r.msc = msc;
  r.bid = bid;
  r.ask = ask;
  buf_.push_back(r);
  count_++;
  if (buf_.size() >= (1 << 16)) flush();
}
bool TickWriter::finish(std::string& err) {
  if (!f_) {
    err = "writer not open";
    return false;
  }
  if (!flush()) {
    err = "write error (disk full?)";
    return false;
  }
  TickFileHeader h;
  memset(&h, 0, sizeof h);
  memcpy(h.magic, "MT5STK1", 8);
  h.version = 1;
  h.digits = (uint32_t)digits_;
  h.point = std::pow(10.0, -digits_);
  h.count = count_;
  h.firstMsc = first_;
  h.lastMsc = last_;
  snprintf(h.description, sizeof h.description, "%s", desc_.c_str());
  if (fseek(f_, 0, SEEK_SET) != 0 || fwrite(&h, sizeof h, 1, f_) != 1) {
    err = "header write error";
    return false;
  }
  if (fclose(f_) != 0) {
    f_ = nullptr;
    err = "close error";
    return false;
  }
  f_ = nullptr;
  if (rename(tmp_.c_str(), path_.c_str()) != 0) {
    err = "rename " + tmp_ + " -> " + path_ + " failed: " + strerror(errno);
    unlink(tmp_.c_str());
    return false;
  }
  return true;
}

// ------------------------------------------------------------------------------------
// Synthetic generator
namespace {

struct Rng {  // xoshiro256**
  uint64_t s[4];
  static uint64_t splitmix(uint64_t& x) {
    uint64_t z = (x += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
  }
  explicit Rng(uint64_t seed) {
    uint64_t x = seed;
    for (int i = 0; i < 4; i++) s[i] = splitmix(x);
  }
  static uint64_t rotl(uint64_t x, int k) { return (x << k) | (x >> (64 - k)); }
  uint64_t next() {
    const uint64_t r = rotl(s[1] * 5, 7) * 9;
    const uint64_t t = s[1] << 17;
    s[2] ^= s[0];
    s[3] ^= s[1];
    s[1] ^= s[2];
    s[0] ^= s[3];
    s[2] ^= t;
    s[3] = rotl(s[3], 45);
    return r;
  }
  double uniform() { return (double)(next() >> 11) * (1.0 / 9007199254740992.0); }  // [0,1)
  double uniformPos() {
    double u;
    do u = uniform();
    while (u <= 0.0);
    return u;
  }
  bool haveSpare = false;
  double spare = 0;
  double normal() {
    if (haveSpare) {
      haveSpare = false;
      return spare;
    }
    double u, v, s2;
    do {
      u = uniform() * 2.0 - 1.0;
      v = uniform() * 2.0 - 1.0;
      s2 = u * u + v * v;
    } while (s2 >= 1.0 || s2 == 0.0);
    double m = std::sqrt(-2.0 * std::log(s2) / s2);
    spare = v * m;
    haveSpare = true;
    return u * m;
  }
  double expo(double mean) { return -std::log(uniformPos()) * mean; }
};

// piecewise linear profile over hour-of-day
struct Profile {
  std::vector<std::pair<double, double> > k;
  double at(double h) const {
    if (h <= k.front().first) return k.front().second;
    for (size_t i = 1; i < k.size(); i++)
      if (h <= k[i].first) {
        double a = (h - k[i - 1].first) / (k[i].first - k[i - 1].first);
        return k[i - 1].second + a * (k[i].second - k[i - 1].second);
      }
    return k.back().second;
  }
};

struct Bar {
  int64_t open;
  double o, h, l, c;
};

}  // namespace

std::string GenParams::describe() const {
  char buf[512];
  snprintf(buf, sizeof buf,
           "synth gen=2 world=%s seed=%llu digits=%d start=%.2f vol=%.4f band=%.0f-%.0f spread=%.3f jumps=%.3f wgap=%.2f "
           "rate=%.3f edge=%.3f cont=%.3f rev=%.3f tight=%.2f vtight=%.2f liquid=%d-%d dur=%d-%d sess=%d-%d",
           world.c_str(), (unsigned long long)seed, digits, startPrice, annualVol, lowBound, highBound, baseSpread,
           jumpsPerDay, weekendGapSd, tickRateScale, edgeStrength, edgeContAtr, edgeRevAtr, edgeTightAtr,
           edgeVeryTightAtr, edgeLiquidFrom, edgeLiquidTo, edgeMinMinutes, edgeMaxMinutes, sessionStartMin,
           sessionEndMin);
  std::string s = buf;
  if (edgeMode != 0) {
    char b2[256];
    snprintf(b2, sizeof b2, " mode=%d base=%.3f todamp=%.3f todpeak=%.2f rslope=%.3f rref=%.3f", edgeMode, edgeBase,
             edgeTodAmp, edgeTodPeak, edgeRangeSlope, edgeRangeRef);
    s += b2;
  }
  return s;
}
std::string GenParams::cacheKey() const {
  char buf[64];
  snprintf(buf, sizeof buf, "%016llx", (unsigned long long)fnv1a(describe()));
  return buf;
}

bool GenerateSyntheticTicks(const GenParams& p, const std::string& outPath, GenStats& st, std::string& err) {
  if (p.world != "null" && p.world != "edge") {
    err = "unknown world '" + p.world + "' (expected null|edge)";
    return false;
  }
  if (p.toSec <= p.fromSec) {
    err = "generator: empty time range";
    return false;
  }
  const bool edge = p.world == "edge";
  const double point = std::pow(10.0, -p.digits);
  TickWriter w;
  if (!w.open(outPath, p.digits, p.describe(), err)) return false;
  Rng rng(p.seed * 0x9E3779B97F4A7C15ULL + 12345);

  // Intraday profiles (server time ~ GMT+2/3: London 10-18, NY data 15:30, NY open 16:30)
  Profile volP{{{1.0, 0.75}, {1.5, 0.55}, {3.0, 0.50}, {8.0, 0.55}, {9.0, 0.80}, {10.0, 1.05}, {12.0, 1.00},
                {14.0, 1.05}, {15.0, 1.35}, {15.5, 1.85}, {16.5, 1.70}, {18.0, 1.25}, {19.0, 1.00}, {21.0, 0.75},
                {22.5, 0.60}, {23.95, 0.55}}};
  Profile rateP{{{1.0, 0.22}, {3.0, 0.17}, {8.0, 0.19}, {9.0, 0.32}, {10.0, 0.45}, {14.0, 0.50}, {15.5, 0.80},
                 {17.0, 0.70}, {19.0, 0.45}, {21.0, 0.30}, {23.95, 0.18}}};
  // normalise the volatility profile to mean 1 over the session (time weighted)
  double sessH0 = p.sessionStartMin / 60.0, sessH1 = p.sessionEndMin / 60.0;
  double acc = 0;
  int nacc = 0;
  for (double h = sessH0; h < sessH1; h += 1.0 / 60) {
    acc += volP.at(h) * volP.at(h);
    nacc++;
  }
  const double volNorm = 1.0 / std::sqrt(acc / nacc);  // variance-normalised
  const double sessSeconds = (p.sessionEndMin - p.sessionStartMin) * 60.0;
  const double sigmaRelPerSqrtSec = p.annualVol / std::sqrt(252.0 * sessSeconds);

  const double regimeVol[3] = {0.70, 1.00, 1.60};
  const double regimeRate[3] = {0.85, 1.00, 1.20};
  const double regimeDurDays[3] = {6.0, 10.0, 3.0};
  int regime = 1;
  double logVolX = 0.0;  // OU
  const double ouTheta = 1.0 / 14400.0;
  const double ouSd = 0.20;
  const double ouDiff = ouSd * std::sqrt(2.0 * ouTheta);

  // band: the mid price is reflected 5 typical spreads inside the bounds, restoring drift
  // starts 3% of the band width inside them
  const double reflLo = p.lowBound + 5.0 * p.baseSpread, reflHi = std::max(reflLo + 1.0, p.highBound - 5.0 * p.baseSpread);
  const double bandLo = reflLo + 0.03 * (reflHi - reflLo), bandHi = reflHi - 0.03 * (reflHi - reflLo);
  double mid = std::min(reflHi, std::max(reflLo, p.startPrice));
  int32_t prevBid = 0, prevAsk = 0;
  bool havePrev = false;

  struct Episode {
    int64_t endMsc;
    double ratePerSec;
  };
  std::vector<Episode> episodes;
  std::deque<Bar> bars;  // completed M5 bars (bid)
  Bar cur{-1, 0, 0, 0, 0};

  auto dayOfWeek = [](int64_t sec) { return (int)((floorDiv(sec, 86400) + 4) % 7); };  // 1970-01-01 Thu => 0=Sun
  auto sessionStartOfDay = [&](int64_t daySec) { return daySec + p.sessionStartMin * 60; };
  auto sessionEndOfDay = [&](int64_t daySec) { return daySec + p.sessionEndMin * 60; };

  // find the first session start >= fromSec
  int64_t day = floorDiv(p.fromSec, 86400) * 86400;
  int64_t tMsc = 0;
  for (;;) {
    int dow = dayOfWeek(day);
    if (dow >= 1 && dow <= 5) {
      int64_t s0 = sessionStartOfDay(day), s1 = sessionEndOfDay(day);
      if (p.fromSec < s1) {
        tMsc = std::max(s0, p.fromSec) * 1000;
        break;
      }
    }
    day += 86400;
  }
  int64_t curDay = floorDiv(tMsc / 1000, 86400) * 86400;
  int64_t sessEndMsc = sessionEndOfDay(curDay) * 1000;
  const int64_t endMsc = p.toSec * 1000;

  auto onTick = [&](int64_t msc, int32_t bid, int32_t ask) {
    w.add(msc, bid, ask);
    st.ticks++;
    double b = bid * point;
    st.minPrice = std::min(st.minPrice, b);
    st.maxPrice = std::max(st.maxPrice, b);
    int64_t sec = msc / 1000;
    int64_t bo = sec - sec % 300;
    if (bo != cur.open) {
      if (cur.open >= 0) {
        bars.push_back(cur);
        if (bars.size() > 64) bars.pop_front();
        // edge detection on the just-completed bar (decision at bo)
        if (edge && cur.open == bo - 300 && bars.size() >= 28) {
          size_t n = bars.size();
          size_t s = n - 1;
          size_t r0 = s - 12, pIdx = s - 13;
          double hi = -1e300, lo = 1e300;
          for (size_t i = r0; i < s; i++) {
            hi = std::max(hi, bars[i].h);
            lo = std::min(lo, bars[i].l);
          }
          double atr = 0;
          for (size_t j = pIdx - 13; j <= pIdx; j++) {
            double pc = bars[j - 1].c;
            atr += std::max(bars[j].h, pc) - std::min(bars[j].l, pc);
          }
          atr /= 14.0;
          const Bar& sb = bars[s];
          double rangeW = hi - lo;
          if (atr > 0 && rangeW <= p.edgeTightAtr * atr) {
            int dir = 0;
            double body = std::fabs(sb.c - sb.o);
            if (sb.c > hi + 0.05 * atr && sb.c > sb.o && body >= 0.3 * atr) dir = 1;
            if (sb.c < lo - 0.05 * atr && sb.c < sb.o && body >= 0.3 * atr) dir = -1;
            if (dir != 0) {
              int64_t sod = bo - floorDiv(bo, 86400) * 86400;
              int hour = (int)(sod / 3600);
              bool liquid = hour >= p.edgeLiquidFrom && hour < p.edgeLiquidTo;
              bool veryTight = rangeW <= p.edgeVeryTightAtr * atr;
              double total;
              if (p.edgeMode == 1) {
                double hf = (double)sod / 3600.0;
                double d = p.edgeBase + p.edgeTodAmp * std::cos(2.0 * M_PI * (hf - p.edgeTodPeak) / 24.0) +
                           p.edgeRangeSlope * (p.edgeRangeRef - rangeW / atr);
                total = dir * d * atr * p.edgeStrength;
                if (d > 0)
                  st.contEvents++;
                else
                  st.revEvents++;
              } else if (liquid && veryTight) {
                total = dir * p.edgeContAtr * atr * p.edgeStrength;
                st.contEvents++;
              } else {
                total = -dir * p.edgeRevAtr * atr * p.edgeStrength;
                st.revEvents++;
              }
              st.edgeEvents++;
              int minutes = p.edgeMinMinutes + (int)(rng.uniform() * (p.edgeMaxMinutes - p.edgeMinMinutes + 1));
              if (minutes < 1) minutes = 1;
              Episode e;
              e.endMsc = bo * 1000 + (int64_t)minutes * 60000;
              e.ratePerSec = total / (minutes * 60.0);
              episodes.push_back(e);
            }
          }
        }
      }
      cur.open = bo;
      cur.o = cur.h = cur.l = cur.c = b;
    } else {
      cur.h = std::max(cur.h, b);
      cur.l = std::min(cur.l, b);
      cur.c = b;
    }
  };

  while (tMsc < endMsc) {
    double sod = (double)((tMsc / 1000) - curDay);
    double hour = sod / 3600.0;
    double lambda = rateP.at(hour) * regimeRate[regime] * p.tickRateScale;
    double dt = rng.expo(1.0 / lambda);
    if (dt < 0.02) dt = 0.02;
    int64_t nextMsc = tMsc + std::max<int64_t>(1, (int64_t)std::llround(dt * 1000.0));
    if (nextMsc >= sessEndMsc) {
      // session end -> jump to next session start (daily break or weekend)
      int64_t d2 = curDay + 86400;
      while (dayOfWeek(d2) == 0 || dayOfWeek(d2) == 6) d2 += 86400;
      bool weekend = (d2 - curDay) > 86400;
      curDay = d2;
      tMsc = sessionStartOfDay(curDay) * 1000;
      sessEndMsc = sessionEndOfDay(curDay) * 1000;
      double gap;
      if (weekend) {
        gap = rng.normal() * p.weekendGapSd * regimeVol[regime];
        if (rng.uniform() < 0.05) gap += (rng.uniform() < 0.5 ? -1 : 1) * (10.0 + 15.0 * rng.uniform());
      } else {
        gap = rng.normal() * 0.6 * regimeVol[regime];
      }
      mid += gap;
      // the first tick of the session is emitted at the session start
      dt = 0.0;
      nextMsc = tMsc;
    }
    // ---- price evolution over dt
    double hourN = (double)((nextMsc / 1000) - curDay) / 3600.0;
    double season = volP.at(hourN) * volNorm;
    double volMult = regimeVol[regime] * std::exp(logVolX);
    double sigma = mid * sigmaRelPerSqrtSec * season * volMult;
    double dmid = sigma * std::sqrt(dt) * rng.normal();
    double drift = 0;
    if (!episodes.empty()) {
      for (size_t i = 0; i < episodes.size();) {
        if (episodes[i].endMsc <= tMsc) {
          episodes[i] = episodes.back();
          episodes.pop_back();
        } else {
          drift += episodes[i].ratePerSec;
          i++;
        }
      }
    }
    // price band [lowBound, highBound]: restoring drift near the edges (timescale 2 trading days),
    // reflection at the bounds below (the mid price never leaves the band)
    double band = 0;
    if (mid > bandHi) band = -(mid - bandHi) / (2.0 * sessSeconds);
    if (mid < bandLo) band = (bandLo - mid) / (2.0 * sessSeconds);
    dmid += (drift + band) * dt;
    // jumps (more likely around data releases)
    double jumpRate = p.jumpsPerDay / sessSeconds * (hourN >= 15.4 && hourN <= 16.7 ? 3.0 : 0.7);
    if (dt > 0 && rng.uniform() < jumpRate * dt) {
      double sz = (2.0 + rng.expo(3.0)) * regimeVol[regime];
      dmid += rng.uniform() < 0.5 ? -sz : sz;
    }
    mid += dmid;
    if (mid > reflHi) mid = std::max(reflLo, 2.0 * reflHi - mid);
    if (mid < reflLo) mid = std::min(reflHi, 2.0 * reflLo - mid);
    // regime switching
    if (dt > 0 && rng.uniform() < dt / (regimeDurDays[regime] * sessSeconds)) {
      double u = rng.uniform();
      if (regime == 0)
        regime = u < 0.8 ? 1 : 2;
      else if (regime == 1)
        regime = u < 0.5 ? 0 : 2;
      else
        regime = u < 0.8 ? 1 : 0;
    }
    if (dt > 0) logVolX += -ouTheta * logVolX * dt + ouDiff * std::sqrt(dt) * rng.normal();
    // ---- spread
    double minsFromStart = (double)(nextMsc / 1000 - sessionStartOfDay(curDay)) / 60.0;
    double minsToEnd = (double)(sessionEndOfDay(curDay) - nextMsc / 1000) / 60.0;
    double sm = 1.0;
    if (hourN < 8.5)
      sm = 1.25;
    else if (hourN >= 20.0)
      sm = 1.15;
    if (minsToEnd < 55.0) {
      double a = 1.0 - minsToEnd / 55.0;
      sm *= 1.0 + 2.0 * a * a;
    }
    if (minsFromStart < 30.0) sm *= 1.0 + 2.5 * (1.0 - minsFromStart / 30.0);
    if (rng.uniform() < 0.002) sm *= 2.0 + 2.0 * rng.uniform();
    double spread = p.baseSpread * sm * (0.85 + 0.30 * rng.uniform()) * std::sqrt(volMult);
    int32_t spPts = (int32_t)std::llround(spread / point);
    if (spPts < 2) spPts = 2;
    int32_t bid = (int32_t)std::llround((mid - spPts * point * 0.5) / point);
    int32_t ask = bid + spPts;
    tMsc = nextMsc;
    if (tMsc >= endMsc) break;
    if (havePrev && bid == prevBid && ask == prevAsk) continue;  // no quote change -> no tick
    prevBid = bid;
    prevAsk = ask;
    havePrev = true;
    onTick(tMsc, bid, ask);
  }
  return w.finish(err);
}

// ------------------------------------------------------------------------------------
// MT5 tick CSV import
static bool parseDecimal(const char* b, const char* e, double& out, int& decimals) {
  if (b >= e) return false;
  char tmp[64];
  size_t n = (size_t)(e - b);
  if (n >= sizeof tmp) return false;
  memcpy(tmp, b, n);
  tmp[n] = 0;
  char* end = nullptr;
  out = strtod(tmp, &end);
  if (end == tmp) return false;
  const char* dot = (const char*)memchr(tmp, '.', n);
  decimals = dot ? (int)(n - (size_t)(dot - tmp) - 1) : 0;
  return true;
}

bool ConvertMt5TickCsv(const std::string& csvPath, const std::string& outPath, int digitsHint, std::string& err,
                       uint64_t* rowsOut) {
  FILE* f = fopen(csvPath.c_str(), "rb");
  if (!f) {
    err = "cannot open CSV " + csvPath;
    return false;
  }
  // detect UTF-16 (MT5 sometimes exports Unicode)
  unsigned char bom[2] = {0, 0};
  size_t nb = fread(bom, 1, 2, f);
  bool utf16 = nb == 2 && bom[0] == 0xFF && bom[1] == 0xFE;
  if (!utf16) fseek(f, 0, SEEK_SET);
  auto readLine = [&](std::string& line) -> bool {
    line.clear();
    if (!utf16) {
      int c;
      while ((c = fgetc(f)) != EOF) {
        if (c == '\n') return true;
        if (c != '\r') line.push_back((char)c);
      }
      return !line.empty();
    }
    for (;;) {
      int a = fgetc(f), b = fgetc(f);
      if (a == EOF || b == EOF) return !line.empty();
      unsigned cp = (unsigned)a | ((unsigned)b << 8);
      if (cp == '\n') return true;
      if (cp != '\r') line.push_back(cp < 128 ? (char)cp : '?');
    }
  };
  // pass 1: detect digits
  std::string line;
  int maxDec = 0;
  long scanned = 0;
  long pos0 = ftell(f);
  while (scanned < 20000 && readLine(line)) {
    if (line.empty() || line[0] == '<') continue;
    const char* s = line.c_str();
    const char* fields[8];
    const char* ends[8];
    int nf = 0;
    const char* p = s;
    while (nf < 8) {
      fields[nf] = p;
      const char* t = strchr(p, '\t');
      ends[nf] = t ? t : p + strlen(p);
      nf++;
      if (!t) break;
      p = t + 1;
    }
    for (int k = 2; k < 4 && k < nf; k++) {
      double v;
      int dec;
      if (parseDecimal(fields[k], ends[k], v, dec)) maxDec = std::max(maxDec, dec);
    }
    scanned++;
  }
  int digits = digitsHint > 0 ? std::max(digitsHint, maxDec) : (maxDec > 0 ? maxDec : 2);
  if (digits > 8) digits = 8;
  fseek(f, pos0, SEEK_SET);
  double point = std::pow(10.0, -digits);
  TickWriter w;
  if (!w.open(outPath, digits, "MT5 CSV import of " + csvPath, err)) {
    fclose(f);
    return false;
  }
  bool haveBid = false, haveAsk = false;
  int32_t bid = 0, ask = 0, lastBid = -1, lastAsk = -1;
  int64_t lastMsc = INT64_MIN;
  uint64_t rows = 0, lineNo = 0;
  while (readLine(line)) {
    lineNo++;
    if (line.empty() || line[0] == '<') continue;
    const char* fields[8];
    const char* ends[8];
    int nf = 0;
    const char* p = line.c_str();
    while (nf < 8) {
      fields[nf] = p;
      const char* t = strchr(p, '\t');
      ends[nf] = t ? t : p + strlen(p);
      nf++;
      if (!t) break;
      p = t + 1;
    }
    if (nf < 4) {
      err = "CSV line " + std::to_string(lineNo) + ": expected at least 4 tab separated fields";
      fclose(f);
      return false;
    }
    int y, mo, d, hh, mi, ss, ms = 0;
    if (sscanf(fields[0], "%d.%d.%d", &y, &mo, &d) != 3 || sscanf(fields[1], "%d:%d:%d.%d", &hh, &mi, &ss, &ms) < 3) {
      err = "CSV line " + std::to_string(lineNo) + ": bad date/time";
      fclose(f);
      return false;
    }
    int64_t msc = (DaysFromCivil(y, (unsigned)mo, (unsigned)d) * 86400 + hh * 3600 + mi * 60 + ss) * 1000 + ms;
    if (msc < lastMsc) {
      err = "CSV line " + std::to_string(lineNo) + ": time goes backwards";
      fclose(f);
      return false;
    }
    double v;
    int dec;
    if (parseDecimal(fields[2], ends[2], v, dec)) {
      bid = (int32_t)std::llround(v / point);
      haveBid = true;
    }
    if (parseDecimal(fields[3], ends[3], v, dec)) {
      ask = (int32_t)std::llround(v / point);
      haveAsk = true;
    }
    rows++;
    if (!haveBid || !haveAsk) continue;
    if (bid == lastBid && ask == lastAsk) continue;  // trade-only tick (LAST/VOLUME) -> not stored
    lastBid = bid;
    lastAsk = ask;
    lastMsc = msc;
    w.add(msc, bid, ask);
  }
  fclose(f);
  if (rowsOut) *rowsOut = rows;
  if (w.count() == 0) {
    err = "CSV contains no usable bid/ask ticks";
    return false;
  }
  return w.finish(err);
}

// ------------------------------------------------------------------------------------
static bool fileExists(const std::string& p) {
  struct stat st;
  return stat(p.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}
static void mkdirs(const std::string& dir) {
  std::string cur;
  for (size_t i = 0; i < dir.size(); i++) {
    cur.push_back(dir[i]);
    if (dir[i] == '/' && cur.size() > 1) mkdir(cur.c_str(), 0755);
  }
  mkdir(dir.c_str(), 0755);
}

// key=value list of a synth spec (without the "synth:" prefix) -> generator parameters
bool ParseSynthSpec(const std::string& rest, GenParams& gp, int64_t* epochOut, std::string& err) {
  std::stringstream ss(rest);
  std::string kv;
  while (std::getline(ss, kv, ',')) {
    if (kv.empty()) continue;
    size_t e = kv.find('=');
    if (e == std::string::npos) {
      err = "synth spec: expected key=value, got '" + kv + "'";
      return false;
    }
    std::string k = kv.substr(0, e), v = kv.substr(e + 1);
    if (k == "world")
      gp.world = v;
    else if (k == "seed")
      gp.seed = strtoull(v.c_str(), nullptr, 10);
    else if (k == "start_price")
      gp.startPrice = atof(v.c_str());
    else if (k == "low")
      gp.lowBound = atof(v.c_str());
    else if (k == "high")
      gp.highBound = atof(v.c_str());
    else if (k == "vol")
      gp.annualVol = atof(v.c_str());
    else if (k == "spread")
      gp.baseSpread = atof(v.c_str());
    else if (k == "jumps")
      gp.jumpsPerDay = atof(v.c_str());
    else if (k == "weekend_gap")
      gp.weekendGapSd = atof(v.c_str());
    else if (k == "rate")
      gp.tickRateScale = atof(v.c_str());
    else if (k == "edge_strength")
      gp.edgeStrength = atof(v.c_str());
    else if (k == "edge_cont_atr")
      gp.edgeContAtr = atof(v.c_str());
    else if (k == "edge_rev_atr")
      gp.edgeRevAtr = atof(v.c_str());
    else if (k == "edge_tight_atr")
      gp.edgeTightAtr = atof(v.c_str());
    else if (k == "edge_very_tight_atr")
      gp.edgeVeryTightAtr = atof(v.c_str());
    else if (k == "edge_liquid_from")
      gp.edgeLiquidFrom = atoi(v.c_str());
    else if (k == "edge_liquid_to")
      gp.edgeLiquidTo = atoi(v.c_str());
    else if (k == "edge_mode") {
      if (v == "step" || v == "0")
        gp.edgeMode = 0;
      else if (v == "smooth" || v == "1")
        gp.edgeMode = 1;
      else {
        err = "synth spec: edge_mode must be step or smooth";
        return false;
      }
    } else if (k == "edge_base")
      gp.edgeBase = atof(v.c_str());
    else if (k == "edge_tod_amp")
      gp.edgeTodAmp = atof(v.c_str());
    else if (k == "edge_tod_peak")
      gp.edgeTodPeak = atof(v.c_str());
    else if (k == "edge_range_slope")
      gp.edgeRangeSlope = atof(v.c_str());
    else if (k == "edge_range_ref")
      gp.edgeRangeRef = atof(v.c_str());
    else if (k == "edge_min_minutes")
      gp.edgeMinMinutes = atoi(v.c_str());
    else if (k == "edge_max_minutes")
      gp.edgeMaxMinutes = atoi(v.c_str());
    else if (k == "epoch" && epochOut) {
      if (!ParseServerTime(v, *epochOut)) {
        err = "synth spec: bad epoch '" + v + "'";
        return false;
      }
    } else {
      err = "synth spec: unknown key '" + k + "'";
      return false;
    }
  }
  if (gp.highBound <= gp.lowBound + 2.0 * gp.baseSpread + 1.0) {
    err = "synth spec: high must be above low";
    return false;
  }
  if (gp.edgeMinMinutes < 1 || gp.edgeMaxMinutes < gp.edgeMinMinutes) {
    err = "synth spec: need 1 <= edge_min_minutes <= edge_max_minutes";
    return false;
  }
  return true;
}

bool ResolveTickSource(const std::string& spec, const std::string& cacheDir, int64_t fromSec, int64_t toSec,
                       int digits, std::string& pathOut, std::string& err, bool verbose) {
  std::string kind = spec, rest;
  size_t c = spec.find(':');
  if (c != std::string::npos) {
    kind = spec.substr(0, c);
    rest = spec.substr(c + 1);
  }
  if (kind == "file") {
    pathOut = rest;
    if (!fileExists(pathOut)) {
      err = "tick file not found: " + pathOut;
      return false;
    }
    return true;
  }
  if (kind == "csv") {
    struct stat st;
    if (stat(rest.c_str(), &st) != 0) {
      err = "CSV not found: " + rest;
      return false;
    }
    mkdirs(cacheDir);
    char key[64];
    snprintf(key, sizeof key, "%016llx",
             (unsigned long long)fnv1a(rest + "|" + std::to_string((long long)st.st_size) + "|" +
                                       std::to_string((long long)st.st_mtime) + "|" + std::to_string(digits)));
    pathOut = cacheDir + "/csv_" + key + ".ticks";
    if (fileExists(pathOut)) return true;
    if (verbose) fprintf(stderr, "mt5sim: converting MT5 tick CSV %s -> %s\n", rest.c_str(), pathOut.c_str());
    uint64_t rows = 0;
    if (!ConvertMt5TickCsv(rest, pathOut, digits, err, &rows)) return false;
    return true;
  }
  if (kind == "synth") {
    GenParams gp;
    gp.digits = digits;
    // anchor: generation always starts at a fixed epoch (Monday) so that the same seed gives the
    // same price path regardless of the requested test start.
    int64_t epoch = DaysFromCivil(2020, 1, 6) * 86400;
    if (!ParseSynthSpec(rest, gp, &epoch, err)) return false;
    if (fromSec < epoch) epoch = fromSec - ((floorDiv(fromSec, 86400) + 3) % 7) * 86400;  // back to a Monday
    epoch = floorDiv(epoch, 86400) * 86400;
    gp.fromSec = epoch;
    // round the end up to the next month start (+7d) so that nearby requests share the cache file
    int64_t endWanted = toSec + 7 * 86400;
    int y;
    unsigned m, d;
    CivilFromDays(floorDiv(endWanted, 86400), y, m, d);
    m++;
    if (m > 12) {
      m = 1;
      y++;
    }
    int64_t endSec = DaysFromCivil(y, m, 1) * 86400;
    mkdirs(cacheDir);
    std::string prefix = "synth_" + gp.world + "_s" + std::to_string((unsigned long long)gp.seed) + "_" +
                         gp.cacheKey() + "_" + std::to_string((long long)epoch) + "_";
    // reuse any cached file whose end covers the request
    DIR* dir = opendir(cacheDir.c_str());
    if (dir) {
      struct dirent* de;
      int64_t bestEnd = INT64_MAX;
      std::string best;
      while ((de = readdir(dir)) != nullptr) {
        std::string n = de->d_name;
        if (n.compare(0, prefix.size(), prefix) != 0) continue;
        if (n.size() < 6 || n.substr(n.size() - 6) != ".ticks") continue;
        int64_t e = strtoll(n.c_str() + prefix.size(), nullptr, 10);
        if (e >= toSec + 86400 && e < bestEnd) {
          bestEnd = e;
          best = n;
        }
      }
      closedir(dir);
      if (!best.empty()) {
        pathOut = cacheDir + "/" + best;
        return true;
      }
    }
    gp.toSec = endSec;
    pathOut = cacheDir + "/" + prefix + std::to_string((long long)endSec) + ".ticks";
    if (verbose)
      fprintf(stderr, "mt5sim: generating synthetic ticks (%s) %s .. %s -> %s\n", gp.world.c_str(),
              FormatServerTime(gp.fromSec).c_str(), FormatServerTime(gp.toSec).c_str(), pathOut.c_str());
    GenStats st;
    if (!GenerateSyntheticTicks(gp, pathOut, st, err)) return false;
    if (verbose)
      fprintf(stderr, "mt5sim: generated %llu ticks, price range %.2f..%.2f, edge events %llu (cont %llu, rev %llu)\n",
              (unsigned long long)st.ticks, st.minPrice, st.maxPrice, (unsigned long long)st.edgeEvents,
              (unsigned long long)st.contEvents, (unsigned long long)st.revEvents);
    return true;
  }
  err = "unknown tick source '" + spec + "' (expected synth:..., file:PATH or csv:PATH)";
  return false;
}

}  // namespace mt5sim
