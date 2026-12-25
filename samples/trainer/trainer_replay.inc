    struct MrPoint { std::string name; std::filesystem::path ver; float pct = 0; unsigned long long when = 0; };
    std::vector<MrPoint> mrPoints_;
    std::uint64_t mrArm_ = 0;
    int mrArmed_ = 0;
    std::string mrArmName_;
    std::filesystem::path mrSlot_;
    unsigned long long mrVer_ = 0, mrUntil_ = 0;
    std::string mrTitle_;
    static bool MrHead(const std::filesystem::path& ver, std::string* title, float* pct, unsigned long long* when) {
        std::error_code ec;
        if (!std::filesystem::exists(ver / "manifest", ec) || !std::filesystem::exists(ver / "1", ec)) return false;
        std::ifstream in(ver / "0", std::ios::binary);
        unsigned char h[0x170] = {};
        in.read(reinterpret_cast<char*>(h), sizeof(h));
        if (in.gcount() != static_cast<std::streamsize>(sizeof(h)) || std::memcmp(h, "ASAV", 4) != 0) return false;
        std::uint32_t size = 0;
        std::memcpy(&size, h + 0x168, 4);
        const auto real = std::filesystem::file_size(ver / "0", ec);
        if (ec || real != size) return false;
        const std::string slot = ver.parent_path().filename().string();
        if (slot.size() < 9 || std::memcmp(h + 0x128, slot.c_str(), 8) != 0) return false;
        std::string t;
        for (int k = 0x28; k + 1 < 0x128; k += 2) {
            const unsigned c = h[k] | (h[k + 1] << 8);
            if (!c) break;
            t += c < 0x80 ? static_cast<char>(c) : '?';
        }
        if (t.rfind("(Autosave) ", 0) == 0) t = t.substr(11);
        *title = t;
        std::memcpy(pct, h + 0x158, 4);
        std::memcpy(when, h + 0x20, 8);
        return true;
    }
    static unsigned long long MrNewest(const std::filesystem::path& slot) {
        std::error_code ec;
        unsigned long long best = 0;
        for (std::filesystem::directory_iterator it(slot, ec), end; !ec && it != end; it.increment(ec)) {
            const std::string n = it->path().filename().string();
            if (n.size() < 2 || n.size() > 12 || n[0] != 'v' || n.find_first_not_of("0123456789", 1) != std::string::npos) continue;
            best = std::max(best, std::strtoull(n.c_str() + 1, nullptr, 10));
        }
        return best;
    }
    static std::filesystem::path MrVersionIn(const std::filesystem::path& holder) {
        std::error_code ec;
        for (std::filesystem::directory_iterator it(holder, ec), end; !ec && it != end; it.increment(ec)) {
            if (it->path().filename().string().rfind("SARC", 0) != 0) continue;
            if (const unsigned long long n = MrNewest(it->path())) return it->path() / ("v" + std::to_string(n));
        }
        return {};
    }
    std::filesystem::path MrBox() {
        if (saveNewest_.empty()) { std::string a; long long b = 0; if (!ReadNewestSave(&a, &b)) return {}; }
        const std::filesystem::path box = saveNewest_.parent_path().parent_path().parent_path();
        if (const char* d = std::getenv("LARP_DATA_DIR"); d && *d) {
            auto low = [](std::string s) { for (char& c : s) c = c == '/' ? '\\' : static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; };
            if (low(box.string()).rfind(low(d), 0) != 0) return {};
        }
        return box;
    }
    static std::string MrLabel(const MrPoint& p) {
        char b[24];
        std::snprintf(b, sizeof(b), "  (%.0f%%)", p.pct);
        return p.name + b;
    }
    void RebuildReplayMissions() {
        namespace fs = std::filesystem;
        Feature* mi = Find("mr.mission");
        const std::string root = SrRoot();
        if (!mi || root.empty()) return;
        const std::string had = mi->i >= 0 && mi->i < static_cast<int>(mrPoints_.size()) ? mrPoints_[static_cast<std::size_t>(mi->i)].name : "";
        mrPoints_.clear();
        std::error_code ec;
        std::vector<MrPoint> back;
        auto add = [](std::vector<MrPoint>& to, const fs::path& holder, const std::string& pre) {
            MrPoint p;
            p.ver = MrVersionIn(holder);
            if (!p.ver.empty() && MrHead(p.ver, &p.name, &p.pct, &p.when)) p.name = pre + p.name, to.push_back(p);
        };
        for (fs::directory_iterator it(fs::path(root) / "story-saves", ec), end; !ec && it != end; it.increment(ec))
            if (it->path().filename().string()[0] != '_') add(mrPoints_, it->path() / "first", "");
        std::sort(mrPoints_.begin(), mrPoints_.end(), [](const MrPoint& a, const MrPoint& b) { return a.pct < b.pct; });
        ec.clear();
        std::vector<fs::path> days;
        for (fs::directory_iterator it(fs::path(root) / "story-saves" / "_before-load", ec), end; !ec && it != end; it.increment(ec))
            if (it->is_directory(ec)) days.push_back(it->path());
        std::sort(days.rbegin(), days.rend());
        for (std::size_t k = 0; k < days.size() && k < 10; ++k) add(back, days[k], "My backup " + days[k].filename().string().substr(0, 11) + " - ");
        std::vector<std::string> opts;
        mrPoints_.insert(mrPoints_.end(), back.begin(), back.end());
        for (const MrPoint& p : mrPoints_) opts.push_back(MrLabel(p));
        if (opts.empty()) opts.emplace_back("(no kept saves yet)");
        mi->options = std::move(opts);
        mi->i = 0;
        for (std::size_t k = 0; k < mrPoints_.size(); ++k) if (mrPoints_[k].name == had) mi->i = static_cast<int>(k);
        ++listVersion;
    }
    const MrPoint* MrNext() {
        std::string t; float pct = 0; unsigned long long when = 0;
        if (saveNewest_.empty() || !MrHead(saveNewest_.parent_path(), &t, &pct, &when)) return nullptr;
        for (const MrPoint& p : mrPoints_) if (p.name.rfind("My backup ", 0) != 0 && p.pct > pct + 0.05f && p.name != t) return &p;
        return nullptr;
    }
    void MrSay(const std::string& s, int ms) { flash_ = s, flashUntil_ = GetTickCount64() + static_cast<unsigned long long>(ms); Log("trainer: mission replay: " + s); }
    static bool MrCopy(const std::filesystem::path& from, const std::filesystem::path& to, bool fresh) {
        namespace fs = std::filesystem;
        std::error_code ec;
        fs::create_directories(to, ec);
        if (ec) return false;
        auto all = [](const fs::path& p) { std::ifstream in(p, std::ios::binary); return std::string(std::istreambuf_iterator<char>(in), {}); };
        int n = 0;
        fs::directory_iterator it(from, ec);
        for (fs::directory_iterator end; !ec && it != end; it.increment(ec)) {
            std::error_code e2;
            const fs::path f = to / it->path().filename();
            fs::copy_file(it->path(), f, fs::copy_options::overwrite_existing, e2);
            if (e2 || all(it->path()) != all(f)) return false;
            if (fresh) fs::last_write_time(f, fs::file_time_type::clock::now(), e2);
            ++n;
        }
        return !ec && n >= 3;
    }
    bool MrPut(const std::filesystem::path& src, bool remember) {
        namespace fs = std::filesystem;
        std::string title, was; float pct = 0; unsigned long long when = 0;
        const fs::path box = MrBox();
        if (box.empty()) { MrSay("NOTHING CHANGED: THE GAME'S SAVE FOLDER WAS NOT FOUND", 5000); return false; }
        if (!MrHead(src, &title, &pct, &when)) { MrSay("NOTHING CHANGED: THAT KEPT SAVE IS NOT COMPLETE", 5000); return false; }
        const fs::path slotName = src.parent_path().filename(), slot = box / slotName;
        const fs::path keep = fs::path(SrRoot()) / "story-saves" / "_before-load";
        std::error_code ec;
        if (const unsigned long long n = MrNewest(slot)) {
            const std::time_t now = std::time(nullptr);
            char stamp[32] = {};
            std::strftime(stamp, sizeof(stamp), "%m-%d %H.%M.%S", std::localtime(&now));
            const std::string v = "v" + std::to_string(n);
            if (!MrCopy(slot / v, keep / stamp / slotName / v, false)) { MrSay("NOTHING CHANGED: YOUR SAVE COULD NOT BE BACKED UP", 5000); return false; }
            Log("trainer: mission replay: backed up " + slotName.string() + " " + v + " to _before-load\\" + stamp);
            if (remember) {
                std::string have;
                { std::ifstream in(keep / "return.txt"); have.assign(std::istreambuf_iterator<char>(in), {}); }
                if (have.find(slotName.string()) == std::string::npos) { std::ofstream out(keep / "return.txt", std::ios::app); out << stamp << "|" << slotName.string() << "|" << v << "\n"; }
            }
        }
        fs::create_directories(slot, ec);
        const fs::path stage = slot / "menu-stage";
        fs::remove_all(stage, ec);
        if (!MrCopy(src, stage, true)) { fs::remove_all(stage, ec); MrSay("NOTHING CHANGED: THE SAVE COULD NOT BE COPIED (DISK FULL?)", 5000); return false; }
        for (int k = 0; k < 5; ++k) {
            const unsigned long long n = MrNewest(slot) + 1;
            const fs::path to = slot / ("v" + std::to_string(n));
            if (fs::exists(to, ec)) continue;
            ec.clear();
            fs::rename(stage, to, ec);
            if (ec) continue;
            mrSlot_ = slot, mrVer_ = n, mrTitle_ = title, mrUntil_ = GetTickCount64() + 180000;
            savePollAt_ = 0;
            return true;
        }
        fs::remove_all(stage, ec);
        MrSay("NOTHING CHANGED: THE GAME WAS SAVING, TRY AGAIN", 5000);
        return false;
    }
    std::string MrWhere() const {
        const std::string s = mrSlot_.filename().string();
        return s.rfind("SARC0015", 0) == 0 ? "THE AUTOSAVE" : "\"" + mrTitle_ + "\"";
    }
    bool MrTwice(int row, const std::string& name, const std::string& ask) {
        const std::uint64_t now = GetTickCount64();
        if (mrArmed_ == row && mrArmName_ == name && now - mrArm_ < 6000) { mrArmed_ = 0; return true; }
        mrArmed_ = row, mrArmName_ = name, mrArm_ = now;
        MrSay(ask, 6000);
        return false;
    }
    void MrLoad(const MrPoint p, int row) {
        if (!MrTwice(row, p.name, "PRESS AGAIN: THE WHOLE GAME GOES TO THE START OF " + p.name + ". YOUR SAVE IS BACKED UP FIRST")) return;
        if (MrPut(p.ver, true)) MrSay("READY: NOW LOAD " + MrWhere() + " FROM THE GAME'S OWN LOAD PAGE (OR RESTART THE GAME)", 15000);
        RebuildReplayMissions();
    }
    void MrRestore() {
        namespace fs = std::filesystem;
        const fs::path keep = fs::path(SrRoot()) / "story-saves" / "_before-load";
        std::vector<fs::path> src;
        {
            std::ifstream in(keep / "return.txt");
            for (std::string l; std::getline(in, l);) {
                const auto a = l.find('|'), b = l.rfind('|');
                if (a != std::string::npos && b > a) src.push_back(keep / l.substr(0, a) / l.substr(a + 1, b - a - 1) / l.substr(b + 1));
            }
        }
        if (src.empty()) { MrSay("NOTHING TO PUT BACK: NO MISSION WAS LOADED FROM HERE", 4000); return; }
        if (!MrTwice(3, "", "PRESS AGAIN: PUTS BACK YOUR SAVE FROM BEFORE YOU LOADED A MISSION")) return;
        for (const fs::path& s : src) if (!MrPut(s, false)) return;
        std::error_code ec;
        fs::remove(keep / "return.txt", ec);
        MrSay("YOUR OWN SAVE IS BACK: LOAD IT FROM THE GAME'S LOAD PAGE (OR RESTART THE GAME)", 15000);
        RebuildReplayMissions();
    }
    void MrTick(unsigned long long t) {
        if (Feature* f = Find("mr.skip")) {
            const MrPoint* n = MrNext();
            f->label = n ? "Skip ahead to " + MrLabel(*n) + " (press twice)" : "Skip ahead: no kept save further on";
        }
        if (!mrUntil_) return;
        if (t > mrUntil_) { mrUntil_ = 0; return; }
        const unsigned long long n = MrNewest(mrSlot_);
        if (n <= mrVer_) return;
        std::string title; float pct = 0; unsigned long long when = 0;
        if (!MrHead(mrSlot_ / ("v" + std::to_string(n)), &title, &pct, &when)) return;
        mrUntil_ = 0;
        if (title != mrTitle_) MrSay("THE GAME AUTOSAVED BEFORE YOU LOADED IT: PRESS LOAD IN MISSION REPLAY AGAIN", 10000);
        else Log("trainer: mission replay: the game saved on from " + title + ", it was loaded");
    }
