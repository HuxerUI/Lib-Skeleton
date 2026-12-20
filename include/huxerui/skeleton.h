#pragma once

/// @file
/// @brief Loading placeholders for HuxerUI.
///
/// Include <huxerui/skeleton.h> and link HuxerUI::Skeleton, or import Skeleton in an mcpp project.
/// Compose placeholders with ordinary layouts. Use SkeletonGroup() for a continuous highlight across
/// several shapes. Skeleton() switches between the placeholder and the loaded content.

#include <chrono>
#include <cstddef>
#include <functional>
#include <optional>

#include <huxerui/view.h>

/// @brief Placeholder views, appearance and loading transitions.
namespace huxerui::skeleton {

/// @brief Controls how a placeholder uses the base and highlight colors.
enum class SkeletonAnimation {
  /// Show the base color without scheduling animation frames.
  Static,
  /// Blend from the base color to the highlight color and back.
  Pulse,
  /// Move a band of highlight color across the placeholder or group.
  Shimmer,
};

/// @brief Appearance inherited by placeholders through the active theme.
///
/// Install a style with ThemeDefinition::Set() or pass it to SkeletonGroup() for a local override.
/// Unspecified colors follow the theme's surface and foreground. Reduced motion selects the static fill.
/// @code
/// auto theme = MaterialThemeDefinition();
/// theme.Set(SkeletonStyle{.animation = SkeletonAnimation::Pulse});
/// return Theme(theme, SkeletonText());
/// @endcode
struct SkeletonStyle {
  /// Animation to use when motion is enabled.
  SkeletonAnimation animation = SkeletonAnimation::Shimmer;
  /// Fill outside the shimmer band and at the start of a pulse.
  std::optional<Color> base_color;
  /// Color at the center of the shimmer band or the peak of a pulse.
  std::optional<Color> highlight_color;
  /// Finite, nonnegative corner radius of boxes and text bars in DIPs.
  float corner_radius = 4.0F;
  /// Positive duration of one complete sweep or pulse, in milliseconds.
  std::chrono::milliseconds animation_duration{1400};
  /// Band width as a finite, positive fraction of the group's extent along the sweep direction.
  float shimmer_width = 0.35F;
  /// Finite angle in degrees, measured clockwise from the positive horizontal axis.
  float shimmer_angle = 15.0F;

  /// @brief Supplies the fallback style when the theme has no SkeletonStyle.
  /// @return A shimmer with theme-derived colors and a 1400 ms cycle.
  static SkeletonStyle Default();

  bool operator==(const SkeletonStyle&) const = default;
};

/// @brief Controls the number, size and spacing of bars drawn by SkeletonText().
struct SkeletonTextOptions {
  /// Theme typography role used when line_height is absent.
  TextRole role = TextRole::Body;
  /// Number of bars to draw. Must be at least one.
  std::size_t lines = 1;
  /// Finite, positive bar height in DIPs. Defaults to the font size of the selected role.
  std::optional<float> line_height;
  /// Finite, nonnegative gap between bars in DIPs. Defaults to the theme's small spacing.
  std::optional<float> line_spacing;
  /// Fraction of the width used by the final bar, including a single bar. Must be in (0, 1].
  float last_line_width_fraction = 1.0F;

  bool operator==(const SkeletonTextOptions&) const = default;
};

/// @brief Creates a rectangular placeholder that fills the available width.
///
/// The preferred height is 16 DIPs. An unbounded width falls back to 120 DIPs.
/// @return A box whose size and corners can be customized with Frame and CornerRadius.
/// @code
/// return SkeletonBox().With(Frame{.height = 148.0F}, CornerRadius(12.0F));
/// @endcode
View SkeletonBox();

/// @brief Creates a rectangular placeholder with a preferred size.
/// @param width Finite, positive width in DIPs.
/// @param height Finite, positive height in DIPs.
/// @return A box sized within the parent's layout constraints.
/// @throws std::invalid_argument If either dimension is nonpositive or nonfinite.
View SkeletonBox(float width, float height);

/// @brief Creates a circular placeholder for an avatar or icon.
/// @param diameter Finite, positive preferred diameter in DIPs.
/// @return A circle centered in the available bounds and limited by the shorter side.
/// @throws std::invalid_argument If diameter is nonpositive or nonfinite.
View SkeletonCircle(float diameter);

/// @brief Creates a text placeholder with one bar per line.
///
/// The bars use the available width or 120 DIPs when width is unbounded. Shortening the last bar
/// leaves the measured width unchanged.
/// @param options Line count, typography, spacing and final bar width.
/// @return A single view whose preferred height includes the gaps between bars.
/// @throws std::invalid_argument If the line count is zero, a dimension is invalid or the final
///         width fraction is outside (0, 1].
/// @code
/// return SkeletonText({.lines = 3, .last_line_width_fraction = 0.6F});
/// @endcode
View SkeletonText(SkeletonTextOptions options = {});

/// @brief Creates a single full-width bar using the active theme's typography.
/// @param role Text role whose font size determines the bar height.
/// @return A one-line placeholder equivalent to SkeletonText(SkeletonTextOptions{.role = role}).
View SkeletonText(TextRole role);

/// @brief Shares one shimmer across all placeholders in a layout.
///
/// The group disables interaction throughout the supplied subtree and exposes one busy progress
/// indicator to accessibility services. Keep actions such as a cancel button outside the group.
/// @param placeholders Layout containing the placeholder views.
/// @return A group that inherits the active SkeletonStyle.
/// @code
/// return SkeletonGroup(
///     Row {
///       SkeletonCircle(48.0F),
///       SkeletonText({.lines = 2, .last_line_width_fraction = 0.65F}).With(Grow()),
///     }.With(Spacing(12.0F))
/// );
/// @endcode
View SkeletonGroup(View placeholders);

/// @brief Applies a local appearance to a group of placeholders.
/// @param placeholders Layout containing the placeholder views.
/// @param style Complete replacement for the inherited SkeletonStyle within this group.
/// @return A group with the same interaction and accessibility behavior as SkeletonGroup(View).
/// @throws std::invalid_argument If the radius is negative, the duration or band width is nonpositive,
///         or a radius, band width or angle is nonfinite.
View SkeletonGroup(View placeholders, SkeletonStyle style);

/// @brief Timing for Skeleton(). All intervals must be nonnegative.
///
/// Set any interval to zero to skip that delay or transition.
struct SkeletonOptions {
  /// Time to wait before showing the placeholder.
  std::chrono::milliseconds delay{150};
  /// Minimum time on screen, measured from the first visible placeholder frame.
  std::chrono::milliseconds minimum_visible_duration{300};
  /// Duration of the content fade after a visible placeholder is removed.
  std::chrono::milliseconds fade_duration{200};

  bool operator==(const SkeletonOptions&) const = default;
};

/// @brief Switches from a loading placeholder to content as data becomes available.
///
/// If loading ends during the initial delay, the content appears immediately. Once shown, the
/// placeholder remains visible for at least the configured minimum. Unmounting cancels pending timers.
/// Only the active factory runs, and it may run again on recomposition. Capture its inputs by value.
/// @param loading Whether the caller is waiting for data.
/// @param placeholder Factory for the layout shown while loading.
/// @param content Factory for the view shown when data is ready.
/// @param options Delay, minimum placeholder visibility and content fade duration.
/// @return A view that stays empty during the initial delay, then displays the active branch.
/// @throws std::invalid_argument During composition if either factory is empty or any interval is negative.
/// @code
/// return Skeleton(
///     loading,
///     [] { return SkeletonText(TextRole::Title); },
///     [name] { return Text(name, TextRole::Title); }
/// );
/// @endcode
View Skeleton(bool loading, std::function<View()> placeholder, std::function<View()> content,
              SkeletonOptions options = {});

} // namespace huxerui::skeleton
