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
};

QTEST_MAIN(KcmReplicationTest)

#include "kcmreplicationtest.moc"
