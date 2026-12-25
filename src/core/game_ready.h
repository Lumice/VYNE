#pragma once

namespace shvi {

enum class Readiness { Unknown, NotReady, Ready };

class ReadyGate {
public:
    bool Update(Readiness game, bool guardAllowed) {
        bool open = guardAllowed && game == Readiness::Ready;
        changed_ = open != open_;
        open_ = open;
        return open_;
    }
    bool Open() const { return open_; }
    bool Changed() const { return changed_; }

private:
    bool open_ = false;
    bool changed_ = false;
};

}
