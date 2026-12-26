module;

#include <typeinfo>
#include <huxerui/skeleton.h>

export module huxerui.skeleton;

export import huxerui;

export namespace huxerui::skeleton {
    using huxerui::skeleton::Skeleton;
    using huxerui::skeleton::SkeletonAnimation;
    using huxerui::skeleton::SkeletonBox;
    using huxerui::skeleton::SkeletonCircle;
    using huxerui::skeleton::SkeletonGroup;
    using huxerui::skeleton::SkeletonOptions;
    using huxerui::skeleton::SkeletonStyle;
    using huxerui::skeleton::SkeletonText;
    using huxerui::skeleton::SkeletonTextOptions;
}
