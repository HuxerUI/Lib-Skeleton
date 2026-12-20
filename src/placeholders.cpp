#include <huxerui/skeleton.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <numbers>
#include <stdexcept>
#include <utility>

#include <huxerui/semantics.h>
#include <huxerui/theme.h>

namespace huxerui::skeleton {
namespace {

void CheckPositive(float value, const char* message) {
  if (!std::isfinite(value) || value <= 0.0F) {
    throw std::invalid_argument(message);
  }
}

void Validate(const SkeletonStyle& style) {
  if (!std::isfinite(style.corner_radius) || style.corner_radius < 0.0F ||
      style.animation_duration.count() <= 0 || !std::isfinite(style.shimmer_angle)) {
    throw std::invalid_argument("Invalid skeleton radius, animation duration or shimmer angle");
  }
  CheckPositive(style.shimmer_width, "Skeleton shimmer width must be finite and positive");
}

Color Blend(Color a, Color b, float t) {
  return {
      std::lerp(a.red, b.red, t),
      std::lerp(a.green, b.green, t),
      std::lerp(a.blue, b.blue, t),
      std::lerp(a.alpha, b.alpha, t),
  };
}

View BusyIndicator(View content, ThemeSpec theme) {
  // Keep the configured fill colors when input is disabled.
  theme.interactions.disabled_opacity = 1.0F;
  const Semantics indicator{
      .role = SemanticRole::ProgressIndicator,
      .busy = true,
      .descendants = SemanticDescendantPolicy::Exclude,
  };
  return ProvideEnvironment(theme, std::move(content).With(Enabled(false), indicator));
}

// Share window coordinates so siblings can sample the same gradient without retaining a ViewNode.
struct SkeletonGroupGeometry {
  std::shared_ptr<Rect> bounds;

  static SkeletonGroupGeometry Default() {
    return {};
  }

  bool operator==(const SkeletonGroupGeometry&) const = default;

  class Extension;
};

class SkeletonGroupGeometry::Extension final : public NodeExtension {
public:
  Extension(ViewNode&, const SkeletonGroupGeometry& geometry) : bounds_(geometry.bounds) {}

  void Update(ViewNode&, const SkeletonGroupGeometry& geometry) {
    bounds_ = geometry.bounds;
  }

  PaintInvalidation PrepareGeometry(ViewNode& node, TextMeasurer&) override {
    *bounds_ = node.LocalToWindowBounds(node.ContentBounds());
    return PaintInvalidation::None;
  }

private:
  std::shared_ptr<Rect> bounds_;
};

[[huxerui::composable]]
View StandalonePlaceholder(View content) {
  if (UseEnvironment<SkeletonGroupGeometry>().bounds) {
    return content;
  }
  return BusyIndicator(content, UseTheme());
}

class Placeholder final : public Layout<Placeholder> {
public:
  using Layout::Layout;

  static LayoutResult Measure(LayoutContext& context, ViewNode& node, Constraints constraints) {
    const Size size = constraints.Constrain({
        constraints.HasBoundedWidth() ? constraints.max_width : 120.0F,
        16.0F,
    });
    LayoutResult result;
    for (ViewNode& child : node.Children()) {
      context.Measure(child, constraints.TightWidth(size.width).TightHeight(size.height));
      result.Place(child, {});
    }
    return result.SetSize(size);
  }
};

enum class Shape { Box, Circle, Text };

struct SkeletonFill {
  Shape shape;
  SkeletonAnimation animation;
  Color base;
  Color highlight;
  float radius;
  double period;
  float band_width;
  Point direction;
  SkeletonGroupGeometry group;
  std::size_t lines;
  float height;
  float spacing;
  float last_line_width_fraction;

  bool operator==(const SkeletonFill&) const = default;

  class Extension;
};

struct Sweep {
  Point start;
  Point end;
};

Sweep MakeSweep(const ViewNode& node, const SkeletonFill& fill, float phase) {
  const Rect area = fill.group.bounds ? *fill.group.bounds : node.LocalToWindowBounds(node.ContentBounds());
  const Point direction = fill.direction;
  const Point center{area.x + area.width * 0.5F, area.y + area.height * 0.5F};
  const float distance = std::abs(direction.x) * area.width + std::abs(direction.y) * area.height;
  const float width = fill.band_width * distance;
  const Point start = center + direction * ((phase - 0.5F) * (distance + width) - width * 0.5F);
  return {
      node.WindowToLocal(start).value_or(Point{}),
      node.WindowToLocal(start + direction * width).value_or(Point{}),
  };
}

class SkeletonFill::Extension final : public NodeExtension {
public:
  Extension(ViewNode&, const SkeletonFill& fill) : fill_(fill) {}

  void Update(ViewNode&, const SkeletonFill& fill) {
    fill_ = fill;
    InvalidatePaint();
  }

  FrameResult OnFrame(ViewNode&, const FrameInfo& frame) override {
    const bool moving = !frame.reduced_motion && fill_.animation != SkeletonAnimation::Static;
    if (moving || moving_ != moving) {
      moving_ = moving;
      // Newly mounted bars must join the current sweep at the same phase as their siblings.
      phase_ = static_cast<float>(std::fmod(frame.timestamp, fill_.period) / fill_.period);
      InvalidatePaint();
    }
    return {.needs_frame = moving};
  }

  void PaintAboveContent(const ViewNode& node, PaintContext& paint) const override {
    Rect rect = node.ContentBounds();
    if (rect.IsEmpty()) {
      return;
    }
    Color color = fill_.base;
    std::optional<Sweep> sweep;
    if (moving_ && fill_.animation == SkeletonAnimation::Pulse) {
      const float t = 0.5F - 0.5F * std::cos(2.0F * std::numbers::pi_v<float> * phase_);
      color = Blend(color, fill_.highlight, t);
    } else if (moving_ && fill_.animation == SkeletonAnimation::Shimmer) {
      sweep = MakeSweep(node, fill_, phase_);
    }

    float radius = fill_.radius;
    if (fill_.shape == Shape::Circle) {
      const float diameter = std::min(rect.width, rect.height);
      rect.x += (rect.width - diameter) * 0.5F;
      rect.y += (rect.height - diameter) * 0.5F;
      rect.width = rect.height = diameter;
      radius = diameter * 0.5F;
    }

    const float bottom = rect.y + rect.height;
    for (std::size_t line = 0; line < fill_.lines && rect.y < bottom; ++line) {
      if (fill_.shape == Shape::Text) {
        rect.height = std::min(fill_.height, bottom - rect.y);
        if (line + 1 == fill_.lines) {
          rect.width *= fill_.last_line_width_fraction;
        }
      }
      if (sweep && sweep->start != sweep->end && rect.width > 0.0F) {
        const auto normalize = [rect](Point p) -> Point {
          return {(p.x - rect.x) / rect.width, (p.y - rect.y) / rect.height};
        };
        paint.DrawRect(
            rect,
            LinearGradient{
                .start = normalize(sweep->start),
                .end = normalize(sweep->end),
                .stops = {{0.0F, color}, {0.5F, fill_.highlight}, {1.0F, color}},
            },
            radius
        );
      } else {
        paint.DrawRect(rect, color, radius);
      }
      rect.y += rect.height + fill_.spacing;
    }
  }

private:
  SkeletonFill fill_;
  float phase_ = 0.0F;
  bool moving_ = false;
};

float RoleSize(TextRole role, const TypographyScheme& typography) {
  switch (role) {
    case TextRole::Title:
      return typography.title_large;
    case TextRole::Label:
      return typography.label_large;
    case TextRole::Body:
      return typography.body_medium;
  }
  throw std::invalid_argument("Unknown skeleton text role");
}

struct BoxClip {
  void Configure(ModifierContext& context) const {
    const auto& style = context.GetEnvironment<SkeletonStyle>();
    context.Apply(CornerRadius(style.corner_radius), ClipChildren());
  }

  bool operator==(const BoxClip&) const = default;
};

struct PlaceholderFill {
  Shape shape;
  SkeletonTextOptions text{};

  void Configure(ModifierContext& context) const {
    const auto& style = context.GetEnvironment<SkeletonStyle>();
    const auto& theme = context.GetEnvironment<ThemeSpec>();
    Validate(style);
    const auto& colors = theme.colors;
    const float angle = std::remainder(style.shimmer_angle, 360.0F) * std::numbers::pi_v<float> / 180.0F;
    const float height = text.line_height.value_or(RoleSize(text.role, theme.typography));
    const float spacing = text.line_spacing.value_or(theme.spacing.small);
    if (shape == Shape::Text) {
      const float total = height * static_cast<float>(text.lines) + spacing * static_cast<float>(text.lines - 1);
      CheckPositive(total, "Skeleton text height must be finite and positive");
      context.Apply(Frame{.height = total});
    }
    context.Apply(SkeletonFill{
        .shape = shape,
        .animation = style.animation,
        .base = style.base_color.value_or(Blend(colors.surface, colors.on_surface, 0.13F)),
        .highlight = style.highlight_color.value_or(Blend(colors.surface, colors.on_surface, 0.045F)),
        .radius = shape == Shape::Box ? 0.0F : style.corner_radius,
        .period = std::chrono::duration<double>(style.animation_duration).count(),
        .band_width = style.shimmer_width,
        .direction = {std::cos(angle), std::sin(angle)},
        .group = context.GetEnvironment<SkeletonGroupGeometry>(),
        .lines = text.lines,
        .height = height,
        .spacing = spacing,
        .last_line_width_fraction = text.last_line_width_fraction,
    });
  }

  bool operator==(const PlaceholderFill&) const = default;
};

} // namespace

SkeletonStyle SkeletonStyle::Default() {
  return {};
}

View SkeletonBox() {
  // Clip the child fill so the caller's CornerRadius overrides the theme radius.
  return Placeholder {
    StandalonePlaceholder(Column {}.With(PlaceholderFill{Shape::Box})),
  }.With(BoxClip{}, Focusable(false));
}

View SkeletonBox(float width, float height) {
  CheckPositive(width, "Skeleton box width must be finite and positive");
  CheckPositive(height, "Skeleton box height must be finite and positive");
  return SkeletonBox().With(Frame{.width = width, .height = height});
}

View SkeletonCircle(float diameter) {
  CheckPositive(diameter, "Skeleton circle diameter must be finite and positive");
  return StandalonePlaceholder(
      Placeholder {}.With(
          Frame{.width = diameter, .height = diameter},
          PlaceholderFill{Shape::Circle}
      )
  );
}

View SkeletonText(SkeletonTextOptions options) {
  if (options.lines == 0 ||
      !(options.last_line_width_fraction > 0.0F && options.last_line_width_fraction <= 1.0F)) {
    throw std::invalid_argument("Skeleton text needs at least one line and a last line width fraction in (0, 1]");
  }
  if (options.line_height) {
    CheckPositive(*options.line_height, "Skeleton line height must be finite and positive");
  }
  if (options.line_spacing && (!std::isfinite(*options.line_spacing) || *options.line_spacing < 0.0F)) {
    throw std::invalid_argument("Skeleton line spacing must be finite and nonnegative");
  }
  return StandalonePlaceholder(Placeholder {}.With(PlaceholderFill{Shape::Text, options}));
}

View SkeletonText(TextRole role) {
  return SkeletonText(SkeletonTextOptions{.role = role});
}

[[huxerui::composable]]
View SkeletonGroup(View placeholders) {
  const SkeletonGroupGeometry geometry = UseState(SkeletonGroupGeometry{std::make_shared<Rect>()});
  return BusyIndicator(
      Stack {
        ProvideEnvironment(geometry, placeholders),
      }.With(geometry),
      UseTheme()
  );
}

View SkeletonGroup(View placeholders, SkeletonStyle style) {
  Validate(style);
  return SkeletonGroup(ProvideEnvironment(style, placeholders));
}

} // namespace huxerui::skeleton
