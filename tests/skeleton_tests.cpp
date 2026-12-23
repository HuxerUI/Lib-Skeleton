#include <huxerui/huxerui.h>
#include <huxerui/skeleton.h>
#include <huxerui/testing/ui_test.h>

#include <chrono>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>

using namespace std::chrono_literals;
using namespace huxerui;
using namespace huxerui::skeleton;
using namespace huxerui::testing;

namespace {

void Check(bool ok, const char* message) {
  if (!ok) {
    throw std::runtime_error(message);
  }
}

bool HasUniformCornerRadii(const std::string& snapshot, const std::string& radius) {
  std::size_t pos = 0;
  while ((pos = snapshot.find("corner_radii {\n", pos)) != std::string::npos) {
    const std::size_t end = snapshot.find('}', pos);
    if (end == std::string::npos) {
      return false;
    }
    const std::string_view block(snapshot.data() + pos, end - pos);
    if (block.find("top_left=" + radius) != std::string_view::npos &&
        block.find("top_right=" + radius) != std::string_view::npos &&
        block.find("bottom_right=" + radius) != std::string_view::npos &&
        block.find("bottom_left=" + radius) != std::string_view::npos) {
      return true;
    }
    pos = end + 1;
  }
  return false;
}

void TestLayout() {
  const Application app([]() -> View {
    ThemeDefinition theme = HuxerThemeDefinition();
    theme.Set(SkeletonStyle{.animation = SkeletonAnimation::Static});
    return Theme(
        theme,
        Column {
          SkeletonGroup(
              Row {
                SkeletonCircle(44.0F).Key("avatar"),
                SkeletonText({
                    .lines = 2,
                    .line_height = 16.0F,
                    .line_spacing = 6.0F,
                    .last_line_width_fraction = 0.5F,
                }).Key("summary").With(Grow()),
              }.With(Spacing(12.0F))
          ),
          SkeletonBox(180.0F, 60.0F).With(CornerRadius(10.0F)).Key("cover"),
          SkeletonText(TextRole::Title).With(Frame{.width = 120.0F}).Key("title"),
        }
    );
  }, {.show_debug_overlay = false});
  UiTest ui(app, {.viewport = {360.0F, 640.0F}});
  ui.PumpAndSettle();
  Check(ui.Find(UiSelector::Key("avatar")).One().size == Size{44.0F, 44.0F}, "Avatar size");
  Check(ui.Find(UiSelector::Key("summary")).One().size == Size{304.0F, 38.0F}, "Compact summary size");
  Check(ui.Find(UiSelector::Key("cover")).One().size == Size{180.0F, 60.0F}, "Box size");
  Check(ui.Find(UiSelector::Key("title")).One().size == Size{120.0F, HuxerLightThemeSpec().typography.title_large},
        "Title typography and explicit width");
  const auto snapshot = ui.CaptureSnapshot().ToString();
  Check(snapshot.find("width=152.000000") != std::string::npos, "Last line width fraction");
  Check(HasUniformCornerRadii(snapshot, "10.000000"), "Box corner override");
  Check(HasUniformCornerRadii(snapshot, "22.000000"), "Circle radius");
  Check(snapshot.find("opacity=0.") == std::string::npos, "Disabled appearance must not dim the fill");
  ui.SetWindowMetrics({.viewport = {960.0F, 600.0F}});
  ui.Pump();
  Check(ui.Find(UiSelector::Key("summary")).One().size == Size{904.0F, 38.0F}, "Wide summary size");
}

void TestMotionAndTheme() {
  static State<bool> dark;
  static State<bool> reduced;
  static State<SkeletonAnimation> animation;
  const Application app([]() -> View {
    dark = UseState(false);
    reduced = UseState(false);
    animation = UseState(SkeletonAnimation::Shimmer);
    auto theme = dark ? HuxerDarkThemeSpec() : HuxerLightThemeSpec();
    theme.motion.reduced_motion = reduced;
    auto definition = HuxerThemeDefinition(theme);
    definition.Set(SkeletonStyle{.animation = SkeletonAnimation::Static});
    return Theme(
        definition,
        Column {
          SkeletonGroup(
              Row {
                SkeletonBox(100.0F, 24.0F),
                SkeletonBox(100.0F, 24.0F),
              },
              {.animation = animation, .animation_duration = 1000ms, .shimmer_angle = 0.0F}
          ),
        }
    );
  }, {.show_debug_overlay = false});

  UiTest ui(app);
  ui.UpdateWindowLifecycleState(WindowLifecycleState::Active);
  ui.Pump();
  const auto start = ui.CaptureSnapshot();
  ui.Pump(500ms);
  const auto middle = ui.CaptureSnapshot();
  Check(start != middle, "Shimmer should move");
  const auto gradient = middle.ToString();
  Check(gradient.find("x=0.650000") != std::string::npos &&
        gradient.find("x=-0.350000") != std::string::npos, "Adjacent boxes must share a sweep");
  animation = SkeletonAnimation::Pulse;
  ui.Pump();
  const auto pulse = ui.CaptureSnapshot();
  ui.Pump(250ms);
  Check(pulse != ui.CaptureSnapshot(), "Pulse should change the fill");

  reduced = true;
  ui.PumpAndSettle();
  const auto light = ui.CaptureSnapshot();
  ui.Pump(250ms);
  Check(light == ui.CaptureSnapshot(), "Reduced motion should stop the pulse");
  dark = true;
  ui.PumpAndSettle();
  const auto night = ui.CaptureSnapshot();
  Check(night != light, "Default colors should follow the active theme");
  animation = SkeletonAnimation::Static;
  reduced = false;
  ui.PumpAndSettle();
  Check(night == ui.CaptureSnapshot(), "Reduced motion should use the static fill");
}

void TestGroupSemantics() {
  const Application app([]() -> View {
    return SkeletonGroup(
        Column {
          SkeletonText(),
          Button("Hidden action").Key("action"),
        }
    );
  }, {.show_debug_overlay = false});
  UiTest ui(app);
  ui.Pump();
  const auto busy = ui.FindSemantics(UiSemanticSelector::Role(SemanticRole::ProgressIndicator)).One();
  Check(busy.busy == true, "The group should announce one busy indicator");
  Check(!ui.FindSemantics(UiSemanticSelector::Label("Hidden action")).Exists(), "Exclude child semantics");
  Check(!ui.Find(UiSelector::Key("action")).One().enabled, "Disable child interaction");
}

void TestSkeletonTiming() {
  static State<bool> loading;
  static State<bool> mounted;
  static int placeholders = 0;
  static int contents = 0;
  const Application app([]() -> View {
    mounted = UseState(true);
    loading = UseState(true);
    if (!mounted) {
      return Text("Unmounted");
    }
    return Skeleton(
        loading,
        [] {
          ++placeholders;
          return Text("Waiting");
        },
        [] {
          ++contents;
          return Text("Loaded");
        }
    );
  }, {.show_debug_overlay = false});

  UiTest ui(app);
  ui.UpdateWindowLifecycleState(WindowLifecycleState::Active);
  auto waiting = ui.Find(UiSelector::Text("Waiting"));
  auto loaded = ui.Find(UiSelector::Text("Loaded"));
  ui.Pump();
  ui.Pump();
  ui.Pump(149ms);
  Check(placeholders == 0 && contents == 0, "Both builders must stay lazy during the delay");
  loading = false;
  ui.PumpAndSettle();
  ui.Pump(300ms);
  Check(loaded.Exists() && placeholders == 0, "Short loads should cancel the pending placeholder");

  loading = true;
  ui.Pump();
  ui.Pump();
  const int previous = contents;
  ui.PumpUntil([&] { return waiting.Exists(); }, {.timeout = 180ms, .step = 10ms});
  ui.Pump();
  loading = false;
  ui.Pump(200ms);
  loading = true;
  ui.Pump(50ms);
  loading = false;
  ui.Pump(49ms);
  Check(waiting.Exists() && contents == previous, "Minimum visible time should survive a loading toggle");
  ui.PumpUntil([&] { return loaded.Exists(); }, {.timeout = 30ms, .step = 5ms});
  Check(!waiting.Exists(), "Remove the skeleton before fading in the content");
  ui.Pump(100ms);
  Check(ui.CaptureSnapshot().ToString().find("opacity=0.") != std::string::npos, "Content fade");
  ui.PumpAndSettle();
  Check(ui.CaptureSnapshot().ToString().find("opacity=0.") == std::string::npos, "Content fully visible");

  loading = true;
  ui.Pump();
  ui.Pump();
  mounted = false;
  ui.PumpAndSettle();
  const int before = placeholders;
  ui.Pump(1s);
  Check(placeholders == before && !waiting.Exists(), "Unmount should cancel the reveal");
}

void TestImmediateSkeleton() {
  static State<bool> loading;
  const Application app([]() -> View {
    loading = UseState(true);
    return Skeleton(
        loading,
        [] { return SkeletonCircle(32.0F); },
        [] { return Text("Done"); },
        {.delay = 0ms, .minimum_visible_duration = 0ms, .fade_duration = 0ms}
    );
  }, {.show_debug_overlay = false});
  UiTest ui(app);
  ui.Pump();
  Check(ui.FindSemantics(UiSemanticSelector::Role(SemanticRole::ProgressIndicator)).Exists(), "Immediate reveal");
  loading = false;
  ui.PumpAndSettle({.timeout = 50ms});
  Check(ui.Find(UiSelector::Text("Done")).Exists(), "Immediate content");
}

template <class Factory>
void CheckRejected(Factory create) {
  try {
    create();
  } catch (const std::invalid_argument&) {
    return;
  }
  throw std::runtime_error("Invalid skeleton input was accepted");
}

void TestInvalidInput() {
  CheckRejected([] { return SkeletonCircle(-1.0F); });
  CheckRejected([] { return SkeletonBox(10.0F, std::numeric_limits<float>::infinity()); });
  CheckRejected([] { return SkeletonText({.lines = 0}); });
  CheckRejected([] { return SkeletonText({.last_line_width_fraction = 1.1F}); });
  CheckRejected([] { return SkeletonGroup(View{}, {.animation_duration = 0ms}); });
}

} // namespace

int main() {
  try {
    TestLayout();
    TestMotionAndTheme();
    TestGroupSemantics();
    TestSkeletonTiming();
    TestImmediateSkeleton();
    TestInvalidInput();
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
