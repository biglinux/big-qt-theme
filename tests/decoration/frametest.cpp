/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "breezeboxshadowrenderer.h"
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

    void defaultsAreLibadwaitaShadow()
    {
        InternalSettings settings;
        settings.load();

        // libadwaita's _window.scss: 0 0 14px 5px 15 %, 0 0 5px 2px 10 % and a
        // 0 0 0 1px 5 % ring; out of focus 0 0 10px 5px 8 % and the ring.
        struct Expected {
            int radius;
            int spread;
            qreal opacity;
        };
        const QList<Expected> active{{14, 5, 0.15}, {5, 2, 0.10}, {0, 1, 0.05}};
        const QList<Expected> inactive{{10, 5, 0.08}, {0, 1, 0.05}};
        for (const bool focused : {true, false}) {
            const QList<Expected> &expected = focused ? active : inactive;
            const QList<FrameShadowLayer> layers = frameShadowLayers(settings, focused);
            QCOMPARE(layers.size(), expected.size());
            for (int i = 0; i < layers.size(); ++i) {
                QCOMPARE(layers[i].offset, QPoint());
                QCOMPARE(layers[i].radius, expected[i].radius);
                QCOMPARE(layers[i].spread, expected[i].spread);
                QColor color(Qt::black);
                color.setAlphaF(expected[i].opacity);
                QCOMPARE(layers[i].color.rgb(), color.rgb());
                QCOMPARE(layers[i].color.alpha(), color.alpha());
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
        QVERIFY(inactive[0].radius < 10);
        QCOMPARE(inactive[0].color.rgb(), QColor(200, 0, 0).rgb());
        // 51 of 255 is a fifth of the stock layer's 8 percent.
        QCOMPARE(inactive[0].color.alpha(), qRound(255 * 0.08 / 5));

        const QList<FrameShadowLayer> active = frameShadowLayers(settings, true);
        QCOMPARE(active[0].radius, 14);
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
        QVERIFY(!frameShadowLayers(settings, false).isEmpty());
    }

    void unblurredLayerIsBoxGrownBySpread()
    {
        // A CSS ring, 0 0 0 1px: the box grown by its spread, sharp.
        BoxShadowRenderer renderer;
        renderer.setBoxSize(QSize(5, 5));
        renderer.addShadow(QPoint(), 0, Qt::black, 3);
        const QImage texture = renderer.render();
        QRect box(QPoint(), QSize(5, 5));
        box.moveCenter(texture.rect().center());
        const int row = box.center().y();
        for (int x = 0; x < texture.width(); ++x) {
            const bool inside = x >= box.left() - 3 && x <= box.right() + 3;
            QCOMPARE(qAlpha(texture.pixel(x, row)), inside ? 255 : 0);
        }
    }

    void boxCornerIsRoundedByBorderRadius()
    {
        // Sharp, so the corner pixel is covered or not, never blurred.
        BoxShadowRenderer renderer;
        renderer.setBoxSize(QSize(41, 41));
        renderer.setBorderRadius(12);
        renderer.addShadow(QPoint(), 0, Qt::black, 0);
        const QImage texture = renderer.render();
        QRect box(QPoint(), QSize(41, 41));
        box.moveCenter(texture.rect().center());
        QCOMPARE(qAlpha(texture.pixel(box.topLeft())), 0);
        QCOMPARE(qAlpha(texture.pixel(box.left() + 12, box.top() + 12)), 255);
        QCOMPARE(qAlpha(texture.pixel(box.center().x(), box.top())), 255);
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
