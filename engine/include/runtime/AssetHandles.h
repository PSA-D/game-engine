#pragma once

#include "utils/AssetHandle.h"

namespace engine::subsystems::assets
{
    class AnimationClip;
    class AudioClipProxy;
    class TextureProxy;
} // namespace engine::subsystems::assets

namespace engine
{
    using TextureHandle = AssetHandle<subsystems::assets::TextureProxy>;
    using AudioClipHandle = AssetHandle<subsystems::assets::AudioClipProxy>;
    using AnimationClipHandle = AssetHandle<subsystems::assets::AnimationClip>;
} // namespace engine
