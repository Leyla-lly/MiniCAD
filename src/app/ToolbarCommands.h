// MiniCAD's UI command adapter. No FabriCAD modelling-core dependency.
#pragma once

#include <QString>
#include <algorithm>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace minicad {

enum class Workspace { Design };
struct ToolContext {};

struct ToolInfo {
  std::string id, name, tooltip, icon, shortcut;
  Workspace workspace = Workspace::Design;
  std::string tab, group;
  int order = 100;
  bool promoted = false;
  bool hidden = false;
  std::function<bool()> checked;
  std::function<std::string(const ToolContext&)> dynamicName;
};

inline QString qs(const std::string& text) { return QString::fromStdString(text); }

class ITool {
 public:
  virtual ~ITool() = default;
  virtual const ToolInfo& info() const = 0;
  virtual bool isEnabled(const ToolContext&) const { return true; }
  virtual void activate(ToolContext&) = 0;
};

class LambdaTool final : public ITool {
 public:
  LambdaTool(ToolInfo info, std::function<void(ToolContext&)> callback)
      : info_(std::move(info)), callback_(std::move(callback)) {}
  const ToolInfo& info() const override { return info_; }
  void activate(ToolContext& ctx) override { if (callback_) callback_(ctx); }
 private:
  ToolInfo info_;
  std::function<void(ToolContext&)> callback_;
};

class ToolRegistry {
 public:
  void registerTool(std::unique_ptr<ITool> tool) {
    if (!tool || tool->info().id.empty()) throw std::invalid_argument("Missing command id");
    if (this->tool(tool->info().id)) throw std::invalid_argument("Duplicate command id");
    tools_.push_back(std::move(tool));
  }
  ITool* tool(const std::string& id) const {
    for (const auto& t : tools_) if (t->info().id == id) return t.get();
    return nullptr;
  }
  std::vector<ITool*> toolsFor(Workspace ws, const std::string& tab = {},
                              const std::string& group = {}) const {
    std::vector<ITool*> out;
    for (const auto& t : tools_) {
      const auto& i = t->info();
      if (!i.hidden && i.workspace == ws && (tab.empty() || i.tab == tab) &&
          (group.empty() || i.group == group)) out.push_back(t.get());
    }
    std::stable_sort(out.begin(), out.end(), [](const ITool* a, const ITool* b) {
      return a->info().order < b->info().order;
    });
    return out;
  }
  std::vector<std::string> tabs(Workspace ws) const { return names(ws, {}, true); }
  std::vector<std::string> groups(Workspace ws, const std::string& tab) const {
    return names(ws, tab, false);
  }
 private:
  std::vector<std::string> names(Workspace ws, const std::string& tab, bool wantTabs) const {
    std::vector<std::string> out;
    for (const auto& t : tools_) {
      const auto& i = t->info();
      if (i.hidden || i.workspace != ws || (!wantTabs && i.tab != tab)) continue;
      const auto& name = wantTabs ? i.tab : i.group;
      if (std::find(out.begin(), out.end(), name) == out.end()) out.push_back(name);
    }
    return out;
  }
  std::vector<std::unique_ptr<ITool>> tools_;
};

// One-shot UI commands only. Later, modelling commands can be dispatched here.
class ToolManager {
 public:
  explicit ToolManager(ToolRegistry& registry) : registry_(registry) {}
  ToolRegistry& registry() const { return registry_; }
  ToolContext makeContext() const { return {}; }
  const std::string& activeToolId() const { return inactiveId_; }
  bool run(const std::string& id) {
    auto* tool = registry_.tool(id);
    auto ctx = makeContext();
    if (!tool || !tool->isEnabled(ctx)) return false;
    tool->activate(ctx);
    return true;
  }
 private:
  ToolRegistry& registry_;
  const std::string inactiveId_;
};

}  // namespace minicad
