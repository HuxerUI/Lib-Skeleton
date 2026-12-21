# Lib-Skeleton

Lib-Skeleton provides loading placeholders for [HuxerUI](https://github.com/HuxerUI/HuxerUI). Compose boxes, circles and text bars in ordinary layouts, then use `SkeletonGroup` to sweep a single highlight across them. The `Skeleton` component skips placeholders for fast loads and fades in the content after a visible placeholder.

The library depends only on HuxerUI Core. All public APIs are in `huxerui::skeleton`.

## Showcase

![A highlight sweeps across an article placeholder before the author, cover, and text fade in](docs/showcase/article-loading.webp)

The [article preview](examples/preview) uses one `SkeletonGroup` for the avatar, cover, and text. Select **Show content** to see the transition, then switch to **Pulse** to compare loading styles.

## Integration

Use the HuxerUI 0.8.0 SDK with CMake 3.20 or later and C++20, or use mcpp with C++23. Both build systems can fetch Lib-Skeleton directly from Git.

### CMake

After declaring your application target, add one of the following calls. Replace `my_app` with your target name.

**Release tag** — Replace `<release-tag>` with the Git tag for the release you want to use.

```cmake
huxerui_use_library(my_app
    TARGET HuxerUI::Skeleton
    URL "https://github.com/HuxerUI/Lib-Skeleton.git"
    TAG "<release-tag>"
)
```

**Exact commit** — Replace `<full-commit-sha>` with the full 40-character commit SHA.

```cmake
huxerui_use_library(my_app
    TARGET HuxerUI::Skeleton
    URL "https://github.com/HuxerUI/Lib-Skeleton.git"
    COMMIT "<full-commit-sha>"
)
```

Include `<huxerui/skeleton.h>` in your C++ source.

### mcpp

Add `Skeleton` to the `[dependencies]` section of your application's `mcpp.toml`. Replace `<release-tag>` with the desired Git tag. To pin a commit, replace `tag = "<release-tag>"` with `rev = "<full-commit-sha>"`.

```toml
[dependencies]
Skeleton = { git = "https://github.com/HuxerUI/Lib-Skeleton.git", tag = "<release-tag>" }
```

The `Skeleton` module re-exports HuxerUI. In module code, use these imports in place of the includes in the examples below.

```cpp
import std;
import Skeleton;
```

## Quick start

The application owns the loading state. Pass `Skeleton` two factories, one for the placeholder and one for the loaded view. The following example reserves space for a profile name and a short biography.

```cpp
#include <string>

#include <huxerui/huxerui.h>
#include <huxerui/skeleton.h>

using namespace huxerui;
using namespace huxerui::skeleton;

View ProfilePlaceholder() {
  return SkeletonGroup(
      Column {
        SkeletonText(TextRole::Title).With(Frame{.width = 132.0F}),
        SkeletonText({.lines = 2, .last_line_width_fraction = 0.65F}),
      }.With(Spacing(8.0F))
  );
}

View Profile(bool loading, std::string name, std::string bio) {
  return Skeleton(
      loading,
      ProfilePlaceholder,
      [name, bio] {
        return Column {
          Text(name, TextRole::Title),
          Text(bio),
        }.With(Spacing(8.0F));
      }
  );
}
```

Capture factory inputs by value because the factories can run after the caller returns. Only the active branch is composed, and it can recompose while mounted. For a background refresh, keep existing content mounted if you want to preserve its local state.

## Placeholders

| Component | Layout |
| --- | --- |
| `SkeletonBox()` | Takes the available width and prefers a height of 16 DIPs. Use `Frame` and `CornerRadius` for a cover image. |
| `SkeletonBox(width, height)` | Prefers the given positive dimensions in DIPs. |
| `SkeletonCircle(diameter)` | Draws a circle centered in the available bounds. |
| `SkeletonText(role)` | Uses the theme's title, body or label size. |
| `SkeletonText(options)` | Set the line count, height and spacing with `SkeletonTextOptions`. Set `last_line_width_fraction` to a value in (0, 1] to size the final bar. |

Text bars and unsized boxes fall back to 120 DIPs when the width is unbounded. Use `Grow()` on the text column in a row so its siblings have room. Only placeholder shapes are animated. `SkeletonGroup` disables interaction for the entire supplied layout and exposes one busy progress indicator to accessibility services. Keep actionable controls outside the group.

## Theme and motion

```cpp
auto theme = MaterialThemeDefinition();
theme.Set(SkeletonStyle{
    .animation = SkeletonAnimation::Pulse,
    .corner_radius = 6.0F,
    .animation_duration = std::chrono::milliseconds{1000},
});
return Theme(theme, ProfilePlaceholder());
```

Pass a complete style as the second argument of `SkeletonGroup` for a local override. The default shimmer takes 1400 ms per sweep. Its band spans 35% of the projected group extent and travels at 15 degrees clockwise from the positive horizontal axis. Unspecified colors follow the active surface and foreground. `Static` and reduced motion stop continuous animation.

## Loading and content timing

`Skeleton(loading, placeholder, content)` uses the default timings below. Pass `SkeletonOptions` as the fourth argument to adjust them.

| Option | Default | Behavior |
| --- | --- | --- |
| `delay` | 150 ms | Wait before showing the placeholder. Fast loads go directly to content. |
| `minimum_visible_duration` | 300 ms | Count from the first visible placeholder, including time spent loading. |
| `fade_duration` | 200 ms | Fade in content after a visible placeholder is removed. |

A zero duration disables that interval. Give the surrounding layout a minimum height to reserve space during the initial delay.

## Preview and tests

From this directory, run the interactive example on Windows with `huxerui run windows -e preview`. The example includes animation selection, a theme switch and a loading toggle.

With the HuxerUI SDK and its testing component installed, run the windowless tests from a configured C++ development shell.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DHUXERUI_SKELETON_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```
