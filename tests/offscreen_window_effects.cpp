/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

// KWindowSystem's plugin for the offscreen platform the style tests run on,
// standing in for a compositor. It offers blur behind unless
// BIG_QT_THEME_TEST_NO_BLUR is set; without it KWindowSystem's own fallback
// offers no effect at all.

#include <private/kwindoweffects_p.h>
#include <private/kwindowsystemplugininterface_p.h>

class OffscreenWindowEffects : public KWindowEffectsPrivate
{
public:
    bool isEffectAvailable(KWindowEffects::Effect effect) override
    {
        return effect == KWindowEffects::BlurBehind && qEnvironmentVariableIsEmpty("BIG_QT_THEME_TEST_NO_BLUR");
    }

    void slideWindow(QWindow *, KWindowEffects::SlideFromLocation, int) override
    {
    }

    void enableBlurBehind(QWindow *, bool, const QRegion &) override
    {
    }

    void enableBackgroundContrast(QWindow *, bool, qreal, qreal, qreal, const QRegion &) override
    {
    }
};

class OffscreenWindowSystemPlugin : public KWindowSystemPluginInterface
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.kde.kwindowsystem.KWindowSystemPluginInterface" FILE "offscreen_window_effects.json")
    Q_INTERFACES(KWindowSystemPluginInterface)

public:
    KWindowEffectsPrivate *createEffects() override
    {
        return new OffscreenWindowEffects();
    }
};

#include "offscreen_window_effects.moc"
