// files.cpp - sandboxed MQL5 file functions.
//  local  : <root>/terminal/MQL5/Files (live) or <root>/agent/MQL5/Files (tester)
//  common : <root>/common/Files (FILE_COMMON)
// Windows sharing semantics are emulated: a file cannot be moved/deleted while it is open, and
// FileOpen honours FILE_SHARE_READ / FILE_SHARE_WRITE between handles.
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>

#include "mt5sim_core.h"

namespace mt5sim {

using namespace api;

static const int kMaxOpenFiles = 64;

void FileSystem::setRoots(const std::string& local, const std::string& common) {
  localRoot = local;
  commonRoot = common;
}

bool FileSystem::resolve(const std::string& nameIn, bool common, std::string& abs, int& err) const {
  std::string name = nameIn;
  for (char& c : name)
    if (c == '\\') c = '/';
  if (name.empty()) {
    err = ERR_WRONG_FILENAME;
    return false;
  }
  if (name.size() > 255) {
    err = ERR_TOO_LONG_FILENAME;
    return false;
  }
  if (name[0] == '/' || name.find(':') != std::string::npos) {
    err = ERR_WRONG_FILENAME;
    return false;
  }
  for (char c : name)
    if (c == '<' || c == '>' || c == '"' || c == '|' || c == '?' || c == '*' || (unsigned char)c < 32) {
      err = ERR_WRONG_FILENAME;
      return false;
    }
  // normalise components, reject ".."
  std::string out;
  size_t pos = 0;
  while (pos <= name.size()) {
    size_t e = name.find('/', pos);
    if (e == std::string::npos) e = name.size();
    std::string comp = name.substr(pos, e - pos);
    if (comp == "..") {
      err = ERR_WRONG_FILENAME;
      return false;
    }
    if (!comp.empty() && comp != ".") {
      if (!out.empty()) out += "/";
      out += comp;
    }
    pos = e + 1;
  }
  if (out.empty()) {
    err = ERR_WRONG_FILENAME;
    return false;
  }
  abs = (common ? commonRoot : localRoot) + "/" + out;
  return true;
}

static void mkparents(const std::string& abs) {
  std::string cur;
  for (size_t i = 0; i < abs.size(); i++) {
    if (abs[i] == '/' && i > 0) mkdir(cur.c_str(), 0755);
    cur.push_back(abs[i]);
  }
}

bool FileSystem::isOpen(const std::string& abs) const {
  for (const auto& kv : handles)
    if (kv.second.path == abs) return true;
  return false;
}

int FileSystem::open(const std::string& name, int flags, int& err) {
  bool common = (flags & FILE_COMMON) != 0;
  std::string abs;
  if (!resolve(name, common, abs, err)) return INVALID_HANDLE;
  if ((int)handles.size() >= kMaxOpenFiles) {
    err = ERR_TOO_MANY_FILES;
    return INVALID_HANDLE;
  }
  OpenFile f;
  f.path = abs;
  f.logical = name;
  f.flags = flags;
  f.common = common;
  f.read = (flags & FILE_READ) != 0;
  f.write = (flags & FILE_WRITE) != 0;
  if (!f.read && !f.write) f.read = true;
  f.bin = (flags & FILE_BIN) != 0;
  f.txt = !f.bin && (flags & FILE_TXT) != 0;
  f.csv = !f.bin && !f.txt;  // FILE_CSV is the default mode
  f.unicode = !f.bin && !(flags & FILE_ANSI);
  f.share = flags & (FILE_SHARE_READ | FILE_SHARE_WRITE);
  // Windows sharing rules between handles of the same file
  for (const auto& kv : handles) {
    const OpenFile& o = kv.second;
    if (o.path != abs) continue;
    bool ok = true;
    if (o.read && !(f.share & FILE_SHARE_READ)) ok = false;
    if (o.write && !(f.share & FILE_SHARE_WRITE)) ok = false;
    if (f.read && !(o.share & FILE_SHARE_READ)) ok = false;
    if (f.write && !(o.share & FILE_SHARE_WRITE)) ok = false;
    if (!ok) {
      err = ERR_CANNOT_OPEN_FILE;
      return INVALID_HANDLE;
    }
  }
  struct stat st;
  bool exists = stat(abs.c_str(), &st) == 0;
  if (exists && S_ISDIR(st.st_mode)) {
    err = ERR_FILE_IS_DIRECTORY;
    return INVALID_HANDLE;
  }
  int oflags;
  if (f.write) {
    mkparents(abs);
    oflags = O_CREAT | (f.read ? O_RDWR : (O_RDWR | O_TRUNC));
  } else {
    if (!exists) {
      err = ERR_CANNOT_OPEN_FILE;
      return INVALID_HANDLE;
    }
    oflags = O_RDONLY;
  }
  f.fd = ::open(abs.c_str(), oflags | O_CLOEXEC, 0644);
  if (f.fd < 0) {
    err = ERR_CANNOT_OPEN_FILE;
    return INVALID_HANDLE;
  }
  f.pos = 0;
  int h = nextHandle++;
  if (nextHandle > 1000000) nextHandle = 1;
  handles[h] = f;
  return h;
}

void FileSystem::close(int h) {
  auto it = handles.find(h);
  if (it == handles.end()) return;
  ::close(it->second.fd);
  handles.erase(it);
}
void FileSystem::closeAll() {
  for (auto& kv : handles) ::close(kv.second.fd);
  handles.clear();
}
OpenFile* FileSystem::get(int h) {
  auto it = handles.find(h);
  return it == handles.end() ? nullptr : &it->second;
}

// ------------------------------------------------------------------------------------
namespace api {

static FileSystem& FS() { return g_T->fs; }

static OpenFile* handleOrErr(int h) {
  OpenFile* f = FS().get(h);
  if (!f) SetLastErr(ERR_INVALID_FILEHANDLE);
  return f;
}

static int64_t fileSizeFd(int fd) {
  struct stat st;
  if (fstat(fd, &st) != 0) return 0;
  return (int64_t)st.st_size;
}

static bool writeAll(OpenFile* f, const void* p, size_t n) {
  const char* c = (const char*)p;
  size_t done = 0;
  while (done < n) {
    ssize_t w = pwrite(f->fd, c + done, n - done, (off_t)(f->pos + (int64_t)done));
    if (w <= 0) {
      if (w < 0 && errno == EINTR) continue;
      return false;
    }
    done += (size_t)w;
  }
  f->pos += (int64_t)n;
  return true;
}

int FileOpen(const string& file_name, int open_flags, short delimiter, uint codepage) {
  MT5SIM_API_GUARD;
  (void)delimiter;
  (void)codepage;
  int err = 0;
  int h = FS().open(file_name.s, open_flags, err);
  if (h == INVALID_HANDLE) SetLastErr(err);
  return h;
}

void FileClose(int file_handle) {
  MT5SIM_API_GUARD;
  if (!FS().get(file_handle)) {
    SetLastErr(ERR_INVALID_FILEHANDLE);
    return;
  }
  FS().close(file_handle);
}

bool FileIsExist(const string& file_name, int common_flag) {
  MT5SIM_API_GUARD;
  std::string abs;
  int err = 0;
  if (!FS().resolve(file_name.s, (common_flag & FILE_COMMON) != 0, abs, err)) {
    SetLastErr(err);
    return false;
  }
  struct stat st;
  if (stat(abs.c_str(), &st) != 0) {
    SetLastErr(ERR_FILE_NOT_EXIST);
    return false;
  }
  if (S_ISDIR(st.st_mode)) {
    SetLastErr(ERR_FILE_IS_DIRECTORY);
    return false;
  }
  return true;
}

bool FileDelete(const string& file_name, int common_flag) {
  MT5SIM_API_GUARD;
  std::string abs;
  int err = 0;
  if (!FS().resolve(file_name.s, (common_flag & FILE_COMMON) != 0, abs, err)) {
    SetLastErr(err);
    return false;
  }
  struct stat st;
  if (stat(abs.c_str(), &st) != 0) {
    SetLastErr(ERR_FILE_NOT_EXIST);
    return false;
  }
  if (S_ISDIR(st.st_mode)) {
    SetLastErr(ERR_FILE_IS_DIRECTORY);
    return false;
  }
  if (FS().isOpen(abs) || unlink(abs.c_str()) != 0) {
    SetLastErr(ERR_CANNOT_DELETE_FILE);
    return false;
  }
  return true;
}

static bool moveOrCopy(const string& src, int common_flag, const string& dst, int mode_flags, bool move) {
  std::string as, ad;
  int err = 0;
  if (!FS().resolve(src.s, (common_flag & FILE_COMMON) != 0, as, err) ||
      !FS().resolve(dst.s, (mode_flags & FILE_COMMON) != 0, ad, err)) {
    SetLastErr(err);
    return false;
  }
  struct stat st;
  if (stat(as.c_str(), &st) != 0 || !S_ISREG(st.st_mode)) {
    SetLastErr(ERR_FILE_NOT_EXIST);
    return false;
  }
  if (as == ad) {
    if (move) return true;
    SetLastErr(ERR_FILE_CANNOT_REWRITE);
    return false;
  }
  struct stat sd;
  bool dstExists = stat(ad.c_str(), &sd) == 0;
  if (dstExists && S_ISDIR(sd.st_mode)) {
    SetLastErr(ERR_FILE_IS_DIRECTORY);
    return false;
  }
  if (dstExists && !(mode_flags & FILE_REWRITE)) {
    SetLastErr(ERR_FILE_CANNOT_REWRITE);
    return false;
  }
  // Windows: open files cannot be replaced, moving an open file fails
  if (FS().isOpen(ad) || (move && FS().isOpen(as))) {
    SetLastErr(ERR_CANNOT_OPEN_FILE);
    return false;
  }
  if (!move) {
    for (const auto& kv : FS().handles)
      if (kv.second.path == as && kv.second.write && !(kv.second.share & FILE_SHARE_READ)) {
        SetLastErr(ERR_CANNOT_OPEN_FILE);
        return false;
      }
  }
  mkparents(ad);
  if (move) {
    if (rename(as.c_str(), ad.c_str()) != 0) {
      SetLastErr(ERR_CANNOT_OPEN_FILE);
      return false;
    }
    return true;
  }
  std::string tmp = ad + ".mt5sim_copy_tmp";
  int in = ::open(as.c_str(), O_RDONLY | O_CLOEXEC);
  int out = in >= 0 ? ::open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644) : -1;
  bool ok = in >= 0 && out >= 0;
  char buf[65536];
  while (ok) {
    ssize_t r = read(in, buf, sizeof buf);
    if (r < 0 && errno == EINTR) continue;
    if (r < 0) ok = false;
    if (r <= 0) break;
    if (write(out, buf, (size_t)r) != r) ok = false;
  }
  if (in >= 0) ::close(in);
  if (out >= 0) ::close(out);
  if (!ok || rename(tmp.c_str(), ad.c_str()) != 0) {
    unlink(tmp.c_str());
    SetLastErr(ERR_CANNOT_OPEN_FILE);
    return false;
  }
  return true;
}

bool FileMove(const string& src, int common_flag, const string& dst, int mode_flags) {
  MT5SIM_API_GUARD;
  return moveOrCopy(src, common_flag, dst, mode_flags, true);
}
bool FileCopy(const string& src, int common_flag, const string& dst, int mode_flags) {
  MT5SIM_API_GUARD;
  return moveOrCopy(src, common_flag, dst, mode_flags, false);
}

bool FolderCreate(const string& folder_name, int common_flag) {
  MT5SIM_API_GUARD;
  std::string abs;
  int err = 0;
  if (!FS().resolve(folder_name.s, (common_flag & FILE_COMMON) != 0, abs, err)) {
    SetLastErr(ERR_WRONG_DIRECTORYNAME);
    return false;
  }
  mkparents(abs + "/");
  struct stat st;
  if (stat(abs.c_str(), &st) != 0 || !S_ISDIR(st.st_mode)) {
    SetLastErr(ERR_WRONG_DIRECTORYNAME);
    return false;
  }
  return true;
}

bool FolderDelete(const string& folder_name, int common_flag) {
  MT5SIM_API_GUARD;
  std::string abs;
  int err = 0;
  if (!FS().resolve(folder_name.s, (common_flag & FILE_COMMON) != 0, abs, err)) {
    SetLastErr(ERR_WRONG_DIRECTORYNAME);
    return false;
  }
  if (rmdir(abs.c_str()) != 0) {
    SetLastErr(errno == ENOENT ? ERR_DIRECTORY_NOT_EXIST : ERR_CANNOT_DELETE_DIRECTORY);
    return false;
  }
  return true;
}

bool FileSeek(int h, long offset, int origin) {
  MT5SIM_API_GUARD;
  OpenFile* f = handleOrErr(h);
  if (!f) return false;
  int64_t base = 0;
  if (origin == SEEK_SET)
    base = 0;
  else if (origin == SEEK_CUR)
    base = f->pos;
  else if (origin == SEEK_END)
    base = fileSizeFd(f->fd);
  else {
    SetLastErr(ERR_INVALID_PARAMETER);
    return false;
  }
  int64_t np = base + offset;
  if (np < 0) {
    SetLastErr(ERR_INVALID_PARAMETER);
    return false;
  }
  f->pos = np;
  return true;
}

ulong FileSize(int h) {
  MT5SIM_API_GUARD;
  OpenFile* f = handleOrErr(h);
  if (!f) return 0;
  return (ulong)fileSizeFd(f->fd);
}
ulong FileTell(int h) {
  MT5SIM_API_GUARD;
  OpenFile* f = handleOrErr(h);
  if (!f) return 0;
  return (ulong)f->pos;
}
void FileFlush(int h) {
  MT5SIM_API_GUARD;
  OpenFile* f = handleOrErr(h);
  if (!f) return;
  // writes go straight to the OS (pwrite, no user-space buffer), so after FileWrite* the data
  // is already visible to every reader and survives a crash of the (simulated) terminal.
  // Forcing it to the disk is only needed to survive a power loss and is slow -> optional.
  if (g_T && g_T->cfg.fsyncOnFlush) fdatasync(f->fd);
}
bool FileIsEnding(int h) {
  MT5SIM_API_GUARD;
  OpenFile* f = handleOrErr(h);
  if (!f) return true;
  return f->pos >= fileSizeFd(f->fd);
}
bool FileIsLineEnding(int h) {
  MT5SIM_API_GUARD;
  OpenFile* f = handleOrErr(h);
  if (!f) return true;
  if (f->pos >= fileSizeFd(f->fd)) return true;
  char c = 0;
  if (pread(f->fd, &c, 1, (off_t)f->pos) != 1) return true;
  return c == '\r' || c == '\n';
}

uint FileWriteString(int h, const string& text, int length) {
  MT5SIM_API_GUARD;
  OpenFile* f = handleOrErr(h);
  if (!f) return 0;
  if (!f->write) {
    SetLastErr(ERR_FILE_NOTTOWRITE);
    return 0;
  }
  std::string s = text.s;
  if (length >= 0 && (size_t)length < s.size()) s.resize((size_t)length);
  if (!f->bin) {
    // text mode: "\n" is written as "\r\n" (Windows text files)
    std::string t;
    t.reserve(s.size() + 8);
    for (size_t i = 0; i < s.size(); i++) {
      if (s[i] == '\n' && (i == 0 || s[i - 1] != '\r')) t.push_back('\r');
      t.push_back(s[i]);
    }
    s.swap(t);
  }
  std::string bytes;
  if (f->unicode) {
    if (f->pos == 0 && fileSizeFd(f->fd) == 0) bytes += "\xFF\xFE";  // BOM for new Unicode text files
    for (unsigned char c : s) {
      bytes.push_back((char)c);
      bytes.push_back('\0');
    }
  } else {
    bytes = s;
  }
  if (!writeAll(f, bytes.data(), bytes.size())) {
    SetLastErr(ERR_FILE_WRITEERROR);
    return 0;
  }
  return (uint)bytes.size();
}

string FileReadString(int h, int length) {
  MT5SIM_API_GUARD;
  OpenFile* f = handleOrErr(h);
  if (!f) return string();
  if (!f->read) {
    SetLastErr(ERR_FILE_NOTTOREAD);
    return string();
  }
  int64_t size = fileSizeFd(f->fd);
  if (f->pos >= size) {
    SetLastErr(ERR_FILE_ENDOFFILE);
    return string();
  }
  const int cw = f->unicode ? 2 : 1;
  if (f->unicode && f->pos == 0 && size >= 2) {
    unsigned char bom[2];
    if (pread(f->fd, bom, 2, 0) == 2 && bom[0] == 0xFF && bom[1] == 0xFE) f->pos = 2;
  }
  std::string out;
  if (f->bin && length >= 0) {
    std::string buf((size_t)length * cw, '\0');
    ssize_t r = pread(f->fd, &buf[0], buf.size(), (off_t)f->pos);
    if (r < 0) r = 0;
    f->pos += r;
    for (ssize_t i = 0; i + cw <= r; i += cw) out.push_back(buf[(size_t)i]);
    return string(out);
  }
  // text: read up to end of line
  char buf[4096];
  bool done = false;
  while (!done && f->pos < size) {
    ssize_t r = pread(f->fd, buf, sizeof buf - (sizeof buf % 2), (off_t)f->pos);
    if (r <= 0) break;
    ssize_t i = 0;
    for (; i + cw <= r; i += cw) {
      char c = buf[i];
      if (cw == 2 && buf[i + 1] != 0) c = '?';
      if (c == '\n') {
        i += cw;
        done = true;
        break;
      }
      out.push_back(c);
      if (length > 0 && (int)out.size() >= length) {
        i += cw;
        done = true;
        break;
      }
    }
    f->pos += i;
    if (i == 0) break;
  }
  if (!out.empty() && out.back() == '\r') out.pop_back();
  return string(out);
}

uint FileWriteArray_impl(int h, const void* p, size_t elemSize, int count) {
  MT5SIM_API_GUARD;
  OpenFile* f = handleOrErr(h);
  if (!f) return 0;
  if (!f->write) {
    SetLastErr(ERR_FILE_NOTTOWRITE);
    return 0;
  }
  if (!f->bin) {
    SetLastErr(ERR_FILE_NOTBIN);
    return 0;
  }
  if (count <= 0) return 0;
  if (!writeAll(f, p, elemSize * (size_t)count)) {
    SetLastErr(ERR_FILE_WRITEERROR);
    return 0;
  }
  return (uint)count;
}

long FileBytesRemaining_impl(int h) {
  MT5SIM_API_GUARD;
  OpenFile* f = handleOrErr(h);
  if (!f) return -1;
  if (!f->read) {
    SetLastErr(ERR_FILE_NOTTOREAD);
    return -1;
  }
  if (!f->bin) {
    SetLastErr(ERR_FILE_NOTBIN);
    return -1;
  }
  int64_t size = fileSizeFd(f->fd);
  return f->pos >= size ? 0 : (long)(size - f->pos);
}

uint FileReadArray_impl(int h, void* dst, size_t elemSize, int count) {
  MT5SIM_API_GUARD;
  OpenFile* f = handleOrErr(h);
  if (!f || count <= 0) return 0;
  size_t want = elemSize * (size_t)count;
  size_t got = 0;
  while (got < want) {
    ssize_t r = pread(f->fd, (char*)dst + got, want - got, (off_t)(f->pos + (int64_t)got));
    if (r < 0 && errno == EINTR) continue;
    if (r <= 0) break;
    got += (size_t)r;
  }
  size_t elems = got / elemSize;
  f->pos += (int64_t)(elems * elemSize);
  if (elems < (size_t)count) SetLastErr(ERR_FILE_ENDOFFILE);
  return (uint)elems;
}

}  // namespace api
}  // namespace mt5sim
