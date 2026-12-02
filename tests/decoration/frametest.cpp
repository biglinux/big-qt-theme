/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "breezeframe.h"

#include <QTemporaryDir>
#include <QTest>

using namespace Big;

class FrameTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        // Neither the account's nor the system's big-qt-themerc may reach the defaults.
        QVERIFY(m_config.isValid());
        qputenv("XDG_CONFIG_HOME", m_config.path().toLocal8Bit());
        qputenv("XDG_CONFIG_DIRS", m_config.path().toLocal8Bit());
    }

    void defaultsKeepAdwaitaShadow()
    {
        InternalSettings settings;
        settings.load();

        // The shadow the decoration drew before [ShadowStyle] reached it: two
        // black layers, half as strong on an inactive window.
        for (const bool active : {true, false}) {
            const qreal strength = active ? 1.0 : 0.5;
            const QList<FrameShadowLayer> layers = frameShadowLayers(settings, active);
            QCOMPARE(layers.size(), 2);
            QCOMPARE(layers[0].offset, QPoint(0, 4));
            QCOMPARE(layers[0].radius, 20);
            QCOMPARE(layers[1].offset, QPoint(0, 1));
            QCOMPARE(layers[1].radius, 4);
            const qreal opacities[] = {0.24, 0.20};
            for (int i = 0; i < 2; ++i) {
                QColor expected(Qt::black);
                expected.setAlphaF(opacities[i] * strength);
                QCOMPARE(layers[i].color.rgb(), expected.rgb());
                QCOMPARE(layers[i].color.alpha(), expected.alpha());
            }
        }
    }

    void inactiveKeysShapeInactiveShadow()
    {
        InternalSettings settings;
        settings.load();
        settings.setShadowSize(InternalSettings::EnumShadowSizeActive::Inactive, InternalSettings::EnumShadowSize::ShadowSmall);
        settings.setShadowStrength(InternalSettings::EnumShadowStrengthActive::Inactive, 51);
        settings.setShadowColor(InternalSettings::EnumShadowColorActive::Inactive, QColor(200, 0, 0));

        const QList<FrameShadowLayer> inactive = frameShadowLayers(settings, false);
        QCOMPARE(inactive.size(), 2);
        QCOMPARE(inactive[0].radius, 12);
        QCOMPARE(inactive[0].offset, QPoint(0, 2));
        QCOMPARE(inactive[0].color.rgb(), QColor(200, 0, 0).rgb());
        // 51 of 255 is a fifth of the stock layer's 24 percent.
        QCOMPARE(inactive[0].color.alpha(), qRound(255 * 0.24 / 5));

        const QList<FrameShadowLayer> active = frameShadowLayers(settings, true);
        QCOMPARE(active[0].radius, 20);
        QCOMPARE(active[0].color.rgb(), QColor(Qt::black).rgb());
    }

    void sizesWidenAmbientLayer()
    {
        InternalSettings settings;
        settings.load();
        int previous = 0;
        for (const int size : {InternalSettings::EnumShadowSize::ShadowSmall,
                               InternalSettings::EnumShadowSize::ShadowMedium,
                               InternalSettings::EnumShadowSize::ShadowLarge,
                               InternalSettings::EnumShadowSize::ShadowVeryLarge}) {
            settings.setShadowSize(InternalSettings::EnumShadowSizeActive::Active, size);
            const int radius = frameShadowLayers(settings, true).first().radius;
            QVERIFY2(radius > previous, qPrintable(QStringLiteral("size %1 has radius %2").arg(size).arg(radius)));
            previous = radius;
        }
    }

    void noneCastsNoShadow()
    {
        InternalSettings settings;
        settings.load();
        settings.setShadowSize(InternalSettings::EnumShadowSizeActive::Active, InternalSettings::EnumShadowSize::ShadowNone);
        QVERIFY(frameShadowLayers(settings, true).isEmpty());
        QCOMPARE(frameShadowLayers(settings, false).size(), 2);
    }

    void titleBarRoundsTopCornersOnly()
    {
        const QRectF bar(0, 0, 100, 28);
        const QPainterPath rounded = titleBarShape(bar, 8);
        QVERIFY(!rounded.contains(QPointF(0.5, 0.5)));
        QVERIFY(!rounded.contains(QPointF(99.5, 0.5)));
        QVERIFY(rounded.contains(QPointF(50, 0.5)));
        QVERIFY(rounded.contains(QPointF(0.5, 27.5)));
        QVERIFY(rounded.contains(QPointF(99.5, 27.5)));
        QVERIFY(!rounded.contains(QPointF(50, 30)));

        QVERIFY(titleBarShape(bar, 0).contains(QPointF(0.5, 0.5)));
    }

private:
    QTemporaryDir m_config;
};

QTEST_GUILESS_MAIN(FrameTest)

#include "frametest.moc"
