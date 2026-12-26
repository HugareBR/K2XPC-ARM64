// The Linux half of runtime/src/iso.cpp: the image is shown as a read-only folder through FUSE, which the AppImage itself needs as well. This process answers the kernel's questions (linux/fuse.h) in threads
// of its own; the system's fusermount3 does the mounting, without root. A shell waits beside this process and takes the folder away when it ends, a crash included. Nothing is unpacked and nothing is written.
// Names are found whatever their case: the ISO 9660 listing has them in capitals, the game asks for data_ps3.psarc.
#include <csignal>
#include <cstring>
#include <fcntl.h>
#include <linux/fuse.h>
#include <poll.h>
#include <spawn.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/uio.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
extern char** environ;
namespace {
struct Node { std::string name; uint64_t parent = 0, size = 0; bool dir = false; std::vector<std::pair<uint64_t, uint64_t>> pieces; std::vector<uint32_t> in; }; // pieces: place and size; in: what a folder holds
struct Disc { std::vector<Node> n; int iso = -1, dev = -1, held = -1, stop[2] = { -1, -1 }; pid_t helper = 0; time_t when = 0; fs::path file, at; std::vector<std::thread> threads; }; // held: while this pipe is open, the folder stays; stop: closed to end the threads

bool tree(Image& i, Disc& d, uint32_t me, uint64_t at, uint64_t size, bool wide_names, int depth) {
    if (depth > 12 || size > (16u << 20) || d.n.size() > 100000) return false; std::vector<uint8_t> b((size_t)size); if (!i.read(at, b.data(), b.size())) return false; bool more = false;
    struct Sub { uint32_t node; uint64_t at, size; }; std::vector<Sub> subs;
    for (size_t o = 0; o + 34 <= b.size();) {
        const size_t len = b[o]; if (!len) { o = (o / 2048 + 1) * 2048; continue; } if (len < 34 || o + len > b.size() || 33u + b[o + 32] > len) return false;
        const uint8_t* r = &b[o]; o += len; const size_t k = r[32]; if (k == 1 && r[33] < 2) continue; std::string name;
        if (wide_names) for (size_t c = 0; c + 1 < k; c += 2) { const uint32_t u = r[33 + c] << 8 | r[34 + c]; if (u < 0x80) name += (char)u; else if (u < 0x800) { name += (char)(0xC0 | u >> 6); name += (char)(0x80 | (u & 63)); } else { name += (char)(0xE0 | u >> 12); name += (char)(0x80 | (u >> 6 & 63)); name += (char)(0x80 | (u & 63)); } }
        else name.assign((const char*)r + 33, k);
        name = name.substr(0, name.find(';')); if (!name.empty() && name.back() == '.') name.pop_back(); if (name.empty() || name == "." || name == ".." || name.find('/') != name.npos || name.find('\0') != name.npos) { more = false; continue; }
        const uint64_t from = le32(r + 2) * 2048ull, n = le32(r + 10); const bool dir = r[25] & 2;
        if (more && !d.n[me].in.empty() && !dir && d.n.back().name == name) { d.n.back().pieces.push_back({ from, n }); d.n.back().size += n; } // the next piece of a file over 4 GB
        else { Node x; x.name = name; x.parent = me; x.dir = dir; if (!dir) { x.size = n; x.pieces.push_back({ from, n }); } d.n[me].in.push_back((uint32_t)d.n.size()); if (dir) subs.push_back({ (uint32_t)d.n.size(), from, n }); d.n.push_back(std::move(x)); }
        more = r[25] & 0x80;
    }
    for (auto& s : subs) if (!tree(i, d, s.node, s.at, s.size, wide_names, depth + 1)) return false; return true;
}
int child(const Disc& d, uint64_t in, const char* name) { for (uint32_t c : d.n[in].in) if (!strcasecmp(d.n[c].name.c_str(), name)) return (int)c; return -1; }
bool read_tree(Image& i, Disc& d) { // the listing with the names as they were written (Joliet) when there is one, else the plain one
    for (const bool wide_names : { true, false }) for (uint64_t s = 16; s < 48; s++) {
        uint8_t v[2048]; if (!i.read(s * 2048, v, sizeof v) || memcmp(v + 1, "CD001", 5) || v[0] == 255) break;
        if (v[0] != (wide_names ? 2 : 1) || (wide_names && !(v[88] == '%' && v[89] == '/'))) continue;
        d.n.assign(1, Node{}); d.n[0].dir = true; if (tree(i, d, 0, le32(v + 158) * 2048ull, le32(v + 166), wide_names, 0) && child(d, 0, "PS3_GAME") >= 0) return true;
    }
    return false;
}

void attributes(const Disc& d, uint64_t id, fuse_attr& a) {
    const Node& n = d.n[id - 1]; memset(&a, 0, sizeof a); a.ino = id; a.size = n.size; a.blocks = (n.size + 511) / 512; a.atime = a.mtime = a.ctime = (uint64_t)d.when; a.mode = n.dir ? S_IFDIR | 0555 : S_IFREG | 0444; a.nlink = n.dir ? 2 : 1; a.uid = getuid(); a.gid = getgid(); a.blksize = 4096;
}
void serve(const Disc& d) {
    sigset_t all; sigfillset(&all); for (int s : { SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGTRAP }) sigdelset(&all, s); pthread_sigmask(SIG_BLOCK, &all, nullptr);
    std::vector<uint64_t> room((256 << 10) / 8); char* const b = (char*)room.data(); std::vector<char> data; const uint64_t count = d.n.size();
    for (;;) {
        pollfd w[2] = { { d.dev, POLLIN, 0 }, { d.stop[0], POLLIN, 0 } }; if (poll(w, 2, -1) < 0 && errno != EINTR) return; if (w[1].revents) return;
        const ssize_t got = read(d.dev, b, room.size() * 8); if (got < 0 && (errno == EINTR || errno == EAGAIN || errno == ENOENT)) continue; if (got < (ssize_t)sizeof(fuse_in_header)) return; // ENODEV: the folder was taken away
        auto& h = *(fuse_in_header*)b; const void* const arg = b + sizeof h; const uint64_t id = h.nodeid; const bool known = id >= 1 && id <= count;
        auto answer = [&](int error, const void* p = nullptr, size_t n = 0) { fuse_out_header o{ (uint32_t)(sizeof o + n), error, h.unique }; iovec v[2] = { { &o, sizeof o }, { (void*)p, n } }; if (writev(d.dev, v, n ? 2 : 1) < 0) {} };
        switch (h.opcode) {
        case FUSE_INIT: {
            auto& q = *(const fuse_init_in*)arg; fuse_init_out o{}; o.major = FUSE_KERNEL_VERSION; o.minor = std::min<uint32_t>(q.minor, FUSE_KERNEL_MINOR_VERSION); if (q.major < 7 || (q.major == 7 && q.minor < 23)) { answer(-EPROTO); return; }
            if (q.major > 7) { answer(0, &o, sizeof o); break; } // the kernel asks again, with our number
            o.max_readahead = q.max_readahead; o.flags = q.flags & (FUSE_ASYNC_READ | FUSE_MAX_PAGES | FUSE_PARALLEL_DIROPS); o.max_background = 32; o.congestion_threshold = 24; o.max_write = 128 << 10; o.time_gran = 1000000000; o.max_pages = 256; answer(0, &o, sizeof o); break; }
        case FUSE_LOOKUP: { const int c = known && d.n[id - 1].dir ? child(d, id - 1, (const char*)arg) : -1; if (c < 0) { answer(-ENOENT); break; } fuse_entry_out o{}; o.nodeid = c + 1ull; o.entry_valid = o.attr_valid = 86400; attributes(d, o.nodeid, o.attr); answer(0, &o, sizeof o); break; }
        case FUSE_GETATTR: { if (!known) { answer(-ENOENT); break; } fuse_attr_out o{}; o.attr_valid = 86400; attributes(d, id, o.attr); answer(0, &o, sizeof o); break; }
        case FUSE_OPEN: case FUSE_OPENDIR: { if (!known) { answer(-ENOENT); break; } if ((((const fuse_open_in*)arg)->flags & O_ACCMODE) != O_RDONLY) { answer(-EROFS); break; } fuse_open_out o{}; o.open_flags = FOPEN_KEEP_CACHE; answer(0, &o, sizeof o); break; }
        case FUSE_READ: {
            auto& q = *(const fuse_read_in*)arg; if (!known || d.n[id - 1].dir) { answer(-EISDIR); break; } const Node& n = d.n[id - 1]; uint64_t at = q.offset; size_t want = at >= n.size ? 0 : (size_t)std::min<uint64_t>(q.size, n.size - at), have = 0; if (data.size() < want) data.resize(want); bool bad = false;
            for (auto& [from, size] : n.pieces) { if (have == want) break; if (at >= size) { at -= size; continue; }
                for (size_t k = (size_t)std::min<uint64_t>(size - at, want - have); k;) { const ssize_t r = pread(d.iso, &data[have], k, (off_t)(from + at)); if (r < 0 && errno == EINTR) continue; if (r <= 0) { bad = true; break; } have += r; at += r; k -= r; } if (bad) break; at = 0; }
            if (bad) answer(-EIO); else answer(0, data.data(), have); break; }
        case FUSE_READDIR: {
            auto& q = *(const fuse_read_in*)arg; if (!known || !d.n[id - 1].dir) { answer(-ENOTDIR); break; } const Node& n = d.n[id - 1]; data.assign(q.size, 0); size_t have = 0;
            for (uint64_t k = q.offset; k < n.in.size() + 2; k++) { const uint64_t c = k == 0 ? id : k == 1 ? n.parent + 1 : n.in[k - 2] + 1ull; const std::string name = k == 0 ? "." : k == 1 ? ".." : d.n[c - 1].name; const size_t len = FUSE_DIRENT_ALIGN(FUSE_NAME_OFFSET + name.size()); if (have + len > q.size) break;
                auto& e = *(fuse_dirent*)&data[have]; e.ino = c; e.off = k + 1; e.namelen = (uint32_t)name.size(); e.type = (d.n[c - 1].dir ? S_IFDIR : S_IFREG) >> 12; memcpy(e.name, name.data(), name.size()); have += len; }
            answer(0, data.data(), have); break; }
        case FUSE_STATFS: { fuse_statfs_out o{}; o.st.bsize = o.st.frsize = 2048; o.st.namelen = 255; o.st.files = count; answer(0, &o, sizeof o); break; }
        case FUSE_ACCESS: answer(((const fuse_access_in*)arg)->mask & W_OK ? -EROFS : 0); break;
        case FUSE_RELEASE: case FUSE_RELEASEDIR: case FUSE_FLUSH: answer(0); break;
        case FUSE_FORGET: case FUSE_BATCH_FORGET: case FUSE_INTERRUPT: break; // these want no answer
        default: answer(-ENOSYS);
        }
    }
}

// Runs one of the system's programs without the libraries Steam and the AppImage put in the way; fd becomes its descriptor `as`
int start(pid_t& pid, const char* const* a, int fd, int as, bool own_session) {
    std::vector<char*> env; for (char** e = environ; *e; e++) if (strncmp(*e, "LD_LIBRARY_PATH=", 16) && strncmp(*e, "LD_PRELOAD=", 11) && strncmp(*e, "_FUSE_COMMFD=", 13)) env.push_back(*e); char comm[32]; snprintf(comm, sizeof comm, "_FUSE_COMMFD=%d", as); env.push_back(comm); env.push_back(nullptr);
    posix_spawn_file_actions_t fa; posix_spawn_file_actions_init(&fa); if (fd >= 0) posix_spawn_file_actions_adddup2(&fa, fd, as); posix_spawnattr_t sa; posix_spawnattr_init(&sa); sigset_t none; sigemptyset(&none); posix_spawnattr_setsigmask(&sa, &none); posix_spawnattr_setflags(&sa, (short)(POSIX_SPAWN_SETSIGMASK | (own_session ? POSIX_SPAWN_SETSID : 0)));
    const int e = posix_spawnp(&pid, a[0], &fa, &sa, (char**)a, env.data()); posix_spawn_file_actions_destroy(&fa); posix_spawnattr_destroy(&sa); return e;
}
void take_away(const std::string& at) { // a folder whose K2XPC was killed together with its shell
    for (const char* p : { "fusermount3", "fusermount" }) { const char* a[] = { p, "-u", "-z", "--", at.c_str(), nullptr }; pid_t pid; if (!start(pid, a, -1, 100, false)) { waitpid(pid, nullptr, 0); break; } } rmdir(at.c_str());
}
bool mount(Disc& d, std::string& why) {
    int s[2]; if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, s)) { why = "no socket"; return false; } const std::string to = d.at.string(); int e = ENOENT; pid_t pid = 0;
    for (const char* p : { "fusermount3", "fusermount" }) { const char* a[] = { p, "-o", "ro,nosuid,nodev,noexec,fsname=k2xpc-iso,subtype=k2xpc", "--", to.c_str(), nullptr }; if (!(e = start(pid, a, s[0], 100, false))) break; }
    close(s[0]); if (e) { close(s[1]); why = "FUSE is not installed (fusermount3)"; return false; }
    char c; iovec v{ &c, 1 }; alignas(cmsghdr) char room[CMSG_SPACE(sizeof(int))]; msghdr m{}; m.msg_iov = &v; m.msg_iovlen = 1; m.msg_control = room; m.msg_controllen = sizeof room; ssize_t r; while ((r = recvmsg(s[1], &m, MSG_CMSG_CLOEXEC)) < 0 && errno == EINTR) {}
    const cmsghdr* h = r > 0 ? CMSG_FIRSTHDR(&m) : nullptr; if (h && h->cmsg_type == SCM_RIGHTS) memcpy(&d.dev, CMSG_DATA(h), sizeof(int)); close(s[1]); waitpid(pid, nullptr, 0);
    if (d.dev < 0) { why = "FUSE refused it"; return false; } fcntl(d.dev, F_SETFL, fcntl(d.dev, F_GETFL) | O_NONBLOCK); // several threads wait for the same question
    int p[2]; const char* a[] = { "sh", "-c", "trap '' INT TERM HUP; read x; fusermount3 -u -z -- \"$0\" 2> /dev/null || fusermount -u -z -- \"$0\"; rmdir -- \"$0\"", to.c_str(), nullptr };
    if (pipe2(p, O_CLOEXEC)) { why = "no pipe"; return false; } e = start(d.helper, a, p[0], 0, true); close(p[0]); if (e || pipe2(d.stop, O_CLOEXEC)) { close(p[1]); d.helper = 0; why = "no shell"; return false; } d.held = p[1]; return true;
}
}
static std::mutex lock; static std::unique_ptr<Disc> disc;
static void close_disc() {
    if (!disc) return; Disc& d = *disc; if (d.held >= 0) close(d.held); if (d.helper) waitpid(d.helper, nullptr, 0); // the shell takes the folder away while the threads still answer
    if (d.stop[1] >= 0) close(d.stop[1]); for (auto& t : d.threads) t.join(); for (int f : { d.stop[0], d.dev, d.iso }) if (f >= 0) close(f); disc.reset();
}
void iso_close() { std::lock_guard g(lock); close_disc(); }
fs::path iso_open(const fs::path& iso, std::string& why) {
    std::lock_guard g(lock); std::error_code ec; if (disc && disc->file == iso && fs::exists(disc->at / "PS3_GAME", ec)) return disc->at; close_disc();
    auto d = std::make_unique<Disc>(); { Image i; i.size = fs::file_size(iso, ec); i.f = ec ? nullptr : fopen(iso.c_str(), "rb"); if (!i.f) { why = "it cannot be read"; return {}; } if (!read_tree(i, *d)) { why = "its list of files cannot be read"; return {}; } }
    d->iso = open(iso.c_str(), O_RDONLY | O_CLOEXEC); struct stat st; if (d->iso < 0 || fstat(d->iso, &st)) { why = "it cannot be read"; if (d->iso >= 0) close(d->iso); return {}; } d->when = st.st_mtime; d->file = iso;
    const char* run = getenv("XDG_RUNTIME_DIR"); const fs::path base = run && *run && !access(run, W_OK) ? run : "/tmp";
    for (fs::directory_iterator it(base, fs::directory_options::skip_permission_denied, ec); !ec && it != fs::directory_iterator(); it.increment(ec)) if (it->path().filename().string().starts_with("k2xpc-iso-")) { struct stat x; if (stat(it->path().c_str(), &x) && errno == ENOTCONN) take_away(it->path().string()); else rmdir(it->path().c_str()); } // what a kill left; one in use stays
    std::string at = (base / "k2xpc-iso-XXXXXX").string(); if (!mkdtemp(at.data())) { why = "no folder for it"; close(d->iso); return {}; } d->at = at;
    if (!mount(*d, why)) { if (d->dev >= 0) { close(d->dev); take_away(at); } close(d->iso); rmdir(at.c_str()); return {}; }
    disc = std::move(d); for (int t = 0; t < 4; t++) disc->threads.emplace_back([p = disc.get()] { serve(*p); });
    if (!fs::exists(disc->at / "PS3_GAME", ec)) { close_disc(); why = "its files cannot be seen"; return {}; }
    kz_log("iso: %s opened, %zu files and folders", iso.c_str(), disc->n.size() - 1); return disc->at;
}
