/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "../kcm/config_handler.h"
#include "../kcm/output_model.h"

#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

#include <kscreen/backendmanager_p.h>
#include <kscreen/config.h>
#include <kscreen/getconfigoperation.h>
#include <kscreen/mode.h>
#include <kscreen/output.h>

using namespace KScreen;

// The settings page's "Replica of" choice on a backend without per-output scaling (X11).
class KcmReplicationTest : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        qputenv("KSCREEN_LOGGING", "false");
        setenv("KSCREEN_BACKEND", "Fake", 1);
    }

    void testReplicaEnablesApply_data()
    {
        QTest::addColumn<int>("row");
        QTest::newRow("first output") << 0;
        QTest::newRow("second output") << 1;
    }

    void testReplicaEnablesApply()
    {
        QFETCH(int, row);
        const Config::Features x11Features = Config::Feature::PrimaryDisplay | Config::Feature::Writable | Config::Feature::OutputReplication;
        BackendManager::instance()->shutdownBackend();
        BackendManager::instance()->setBackendArgs({{QStringLiteral("TEST_DATA"), QStringLiteral(TEST_DATA "configs/twoEnabledOutputs.json")},
                                                    {QStringLiteral("SUPPORTED_FEATURES"), int(x11Features)}});
        auto *op = new GetConfigOperation;
        QVERIFY(op->exec());
        const ConfigPtr config = op->config();
        QVERIFY(config);
        QCOMPARE(config->supportedFeatures(), x11Features);

        ConfigHandler handler;
        handler.setConfig(config);
        OutputModel *model = handler.outputModel();
        QCOMPARE(model->rowCount(), 2);

        QSignalSpy needsSave(&handler, &ConfigHandler::needsSaveChecked);
        const QModelIndex replica = model->index(row, 0);
        QCOMPARE(model->data(replica, OutputModel::ReplicationSourceModelRole).toStringList().size(), 2);

        // Entry 1 is the other output (entry 0 is "None").
        QVERIFY(model->setData(replica, 1, OutputModel::ReplicationSourceIndexRole));
        QCOMPARE(model->data(replica, OutputModel::ReplicationSourceIndexRole).toInt(), 1);
        QVERIFY(!needsSave.isEmpty());
        QCOMPARE(needsSave.last().at(0).toBool(), true);
    }

    // Virtual displays may not report timings, which gives a refresh rate of 0.
    void testResolutionWithoutRefreshRate()
    {
        BackendManager::instance()->shutdownBackend();
        BackendManager::instance()->setBackendArgs({{QStringLiteral("TEST_DATA"), QStringLiteral(TEST_DATA "configs/twoEnabledOutputs.json")}});
        auto *op = new GetConfigOperation;
        QVERIFY(op->exec());
        const ConfigPtr config = op->config();
        QVERIFY(config);

        ModeList modes;
        const auto addMode = [&modes](const QString &id, const QSize &size, float rate) {
            const ModePtr mode(new Mode);
            mode->setId(id);
            mode->setSize(size);
            mode->setRefreshRate(rate);
            modes.insert(id, mode);
        };
        addMode(QStringLiteral("known"), QSize(1920, 1080), 60);
        addMode(QStringLiteral("unknown"), QSize(1280, 1024), 0);
        const OutputPtr output = config->outputs().first();
        output->setModes(modes);
        output->setCurrentModeId(QStringLiteral("known"));

        ConfigHandler handler;
        handler.setConfig(config);
        OutputModel *model = handler.outputModel();
        const QModelIndex index = model->index(0, 0);
        QCOMPARE(model->data(index, OutputModel::RefreshRatesRole).toList().size(), 1);

        const int current = model->data(index, OutputModel::ResolutionIndexRole).toInt();
        QCOMPARE(model->data(index, OutputModel::ResolutionsRole).toList().size(), 2);
        QVERIFY(model->setData(index, 1 - current, OutputModel::ResolutionIndexRole));
        QCOMPARE(output->currentModeId(), QStringLiteral("unknown"));
        QVERIFY(model->data(index, OutputModel::RefreshRatesRole).toList().isEmpty());
    }

    void testGlobalScaleKeepsOutputsTogether_data()
    {
        QTest::addColumn<QList<int>>("order");
        QTest::addColumn<bool>("vertical");
        QTest::newRow("row") << QList<int>{0, 1, 2} << false;
        QTest::newRow("reversed row") << QList<int>{2, 1, 0} << false;
        QTest::newRow("mixed row") << QList<int>{1, 0, 2} << false;
        QTest::newRow("column") << QList<int>{0, 1, 2} << true;
        QTest::newRow("reversed column") << QList<int>{2, 1, 0} << true;
    }

    void testGlobalScaleKeepsOutputsTogether()
    {
        QFETCH(QList<int>, order);
        QFETCH(bool, vertical);
        const Config::Features features =
            Config::Feature::PrimaryDisplay | Config::Feature::Writable | Config::Feature::OutputReplication | Config::Feature::GlobalDownscaling;
        BackendManager::instance()->shutdownBackend();
        BackendManager::instance()->setBackendArgs(
            {{QStringLiteral("TEST_DATA"), QStringLiteral(TEST_DATA "configs/twoEnabledOutputs.json")}, {QStringLiteral("SUPPORTED_FEATURES"), int(features)}});
        auto *op = new GetConfigOperation;
        QVERIFY(op->exec());
        const ConfigPtr config = op->config();
        QVERIFY(config);
        QList<OutputPtr> outputs = config->outputs().values();
        const OutputPtr third = outputs.first()->clone();
        third->setId(config->outputs().lastKey() + 1);
        config->addOutput(third);
        outputs.append(third);
        config->setGlobalScale(1.0);

        // Lines the outputs up edge to edge, as they should still be after scaling.
        const auto expectedPositions = [&] {
            QMap<int, QPoint> positions;
            QPoint next;
            for (int index : std::as_const(order)) {
                const OutputPtr &output = outputs.at(index);
                positions.insert(output->id(), next);
                const QSize size = output->explicitLogicalSizeInt();
                next += vertical ? QPoint(0, size.height()) : QPoint(size.width(), 0);
            }
            return positions;
        };
        const auto positions = [&] {
            QMap<int, QPoint> positions;
            for (const OutputPtr &output : std::as_const(outputs)) {
                positions.insert(output->id(), output->pos());
            }
            return positions;
        };
        const auto start = expectedPositions();
        for (const OutputPtr &output : std::as_const(outputs)) {
            output->setPos(start.value(output->id()));
        }

        ConfigHandler handler;
        handler.setConfig(config);
        QCOMPARE(handler.outputModel()->rowCount(), outputs.size());
        for (qreal scale : {0.75, 0.875, 1.0}) {
            handler.outputModel()->setGlobalScale(scale);
            QVERIFY(!outputs.first()->enforcedModeSize().isEmpty());
            QCOMPARE(outputs.first()->explicitLogicalSize(), QSizeF(outputs.first()->enforcedModeSize()) / scale);
            QCOMPARE(positions(), expectedPositions());
        }
    }
};

QTEST_MAIN(KcmReplicationTest)

#include "kcmreplicationtest.moc"
