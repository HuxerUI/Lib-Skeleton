#include <huxerui/huxerui.h>
#include <huxerui/skeleton.h>

using namespace huxerui;
using namespace huxerui::skeleton;

namespace {

View ArticleSkeleton(SkeletonAnimation animation) {
  return SkeletonGroup(
      Column {
        Row {
          SkeletonCircle(44.0F),
          Column {
            SkeletonText(TextRole::Body).With(Frame{.width = 120.0F}),
            SkeletonText(TextRole::Label).With(Frame{.width = 80.0F}),
          }.With(Spacing(6.0F)),
        }.With(Spacing(12.0F), CrossAlign(CrossAxisAlignment::Center)),
        SkeletonBox().With(Frame{.height = 148.0F}, CornerRadius(12.0F)),
        SkeletonText({.role = TextRole::Title, .last_line_width_fraction = 0.72F}),
        SkeletonText({.lines = 3, .last_line_width_fraction = 0.54F}),
      }.With(Spacing(16.0F), CrossAlign(CrossAxisAlignment::Stretch)),
      {.animation = animation}
  );
}

[[huxerui::composable]]
View Article() {
  const auto& colors = UseTheme().colors;
  return Column {
    Row {
      Stack {
        Text("AL", TextRole::Label).With(Foreground(colors.on_primary)),
      }.With(
          Frame{.width = 44.0F, .height = 44.0F},
          Background{colors.primary},
          CornerRadius(22.0F),
          Align(HorizontalAlignment::Center, VerticalAlignment::Center)
      ),
      Column {
        Text("Avery Lin"),
        Text("3 min read", TextRole::Label).With(Foreground(colors.on_surface_variant)),
      }.With(Spacing(4.0F)),
    }.With(Spacing(12.0F), CrossAlign(CrossAxisAlignment::Center)),
    Stack {
      Text("Aa", TextRole::Title).With(FontSize(64.0F), Foreground(colors.on_primary_container)),
    }.With(
        Frame{.height = 148.0F},
        Background{colors.primary_container},
        CornerRadius(12.0F),
        Align(HorizontalAlignment::Center, VerticalAlignment::Center)
    ),
    Text("The rhythm of a page", TextRole::Title),
    Text("Line length and spacing shape the way a paragraph reads. "
         "A shorter last line gives the eye a natural place to pause.")
        .With(Foreground(colors.on_surface_variant)),
  }.With(Spacing(16.0F), CrossAlign(CrossAxisAlignment::Stretch));
}

[[huxerui::composable]]
View Preview(State<bool> dark) {
  const auto& theme = UseTheme();
  const auto loading = UseState(true);
  const auto selection = UseState(std::size_t{0});
  const std::size_t index = selection;
  const SkeletonAnimation animation = index == 0 ? SkeletonAnimation::Shimmer
                                     : index == 1 ? SkeletonAnimation::Pulse
                                                  : SkeletonAnimation::Static;
  return ScrollView(
      Stack {
        Column {
          Row {
            Text("Skeleton", TextRole::Title).With(Grow()),
            Text("Dark", TextRole::Label),
            Switch(dark).OnChanged([dark](bool value) { dark = value; }),
          }.With(Spacing(8.0F), CrossAlign(CrossAxisAlignment::Center)),
          SegmentedButton({"Shimmer", "Pulse", "Static"}, index)
              .OnChanged([selection, loading](std::size_t next) {
                selection = next;
                loading = true;
              }),
          Column {
            Skeleton(loading, [animation] { return ArticleSkeleton(animation); }, Article),
          }.With(
              Frame{.min_height = 376.0F},
              CrossAlign(CrossAxisAlignment::Stretch),
              Padding(20.0F),
              Background{theme.colors.surface},
              CornerRadius(theme.shapes.large)
          ),
          Button(loading ? "Show content" : "Show skeleton")
              .OnClick([loading] { loading = !loading; }),
        }.With(
            Frame{.max_width = 560.0F},
            Padding(20.0F),
            Spacing(16.0F),
            CrossAlign(CrossAxisAlignment::Stretch)
        ),
      }.With(Align(HorizontalAlignment::Center, VerticalAlignment::Start))
  ).With(SafeAreaPadding{}, Background{theme.colors.background});
}

View App() {
  const auto dark = UseState(UseSystemThemeBrightness() == ThemeBrightness::Dark);
  return MaterialTheme(dark ? MaterialDarkThemeSpec() : MaterialLightThemeSpec(), Preview(dark));
}

} // namespace

const Application application{
    App,
    {
        .window = {
            .title = "Skeleton Preview",
            .initial_size = {520.0F, 640.0F},
            .minimum_size = Size{320.0F, 420.0F},
        },
        .show_debug_overlay = false,
    }
};
