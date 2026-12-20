#include <huxerui/skeleton.h>

#include <stdexcept>

#include <huxerui/animation.h>
#include <huxerui/lifecycle.h>
#include <huxerui/task.h>

namespace huxerui::skeleton {
namespace {

enum class Phase { Ready, Waiting, Holding, Visible };

} // namespace

[[huxerui::composable]]
View Skeleton(bool loading, std::function<View()> placeholder, std::function<View()> content,
              SkeletonOptions options) {
  if (!placeholder || !content) {
    throw std::invalid_argument("Skeleton requires both placeholder and content factories");
  }
  if (options.delay.count() < 0 || options.minimum_visible_duration.count() < 0 ||
      options.fade_duration.count() < 0) {
    throw std::invalid_argument("Skeleton durations must be nonnegative");
  }

  const auto tasks = UseTaskScope();
  const auto phase = UseState(Phase::Ready);
  const Phase revealed = options.minimum_visible_duration.count() > 0 ? Phase::Holding : Phase::Visible;
  Phase current = phase;
  if (loading && current == Phase::Ready) {
    current = options.delay.count() > 0 ? Phase::Waiting : revealed;
  } else if (!loading && current != Phase::Holding) {
    current = Phase::Ready;
  }

  // A loading change during the minimum display interval must not restart its timer.
  const auto interval = current == Phase::Waiting ? options.delay : options.minimum_visible_duration;
  Lifecycle(
      [=] {
        phase = current;
        TaskHandle timer;
        if (current == Phase::Waiting || current == Phase::Holding) {
          timer = tasks.Launch([=]() -> Task<void> {
            co_await Delay(interval);
            phase = current == Phase::Waiting ? revealed : Phase::Visible;
          });
        }
        return [timer] { timer.Cancel(); };
      },
      current, interval, revealed
  );

  const bool ready = current == Phase::Ready;
  const bool visible = current == Phase::Holding || current == Phase::Visible;
  const double fade = ready ? std::chrono::duration<double>(options.fade_duration).count() : 0.0;
  return Stack {
    visible ? placeholder() : View{},
    Stack {
      ready ? content() : View{},
    }.Key("content").With(
        Opacity(AnimateTo(visible ? 0.0F : 1.0F, TweenSpec{fade}))
    ),
  };
}

} // namespace huxerui::skeleton
