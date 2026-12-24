/*****************************************************************************
 * Copyright (C) 2024 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * ( at your option ) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston MA 02110-1301, USA.
 *****************************************************************************/

#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#include "../medialibrary/mlbasemodel.hpp"
#include "vlc_stub_modules.hpp"

#include <memory>
#include <numeric>
#include <vector>

#include <QCoreApplication>
#include <QJSEngine>
#include <QSignalSpy>
#include <QTest>

struct vlc_medialibrary_t;

class MLTestModel : public MLBaseModel
{
    Q_OBJECT

public:
    virtual QVariant itemRoleData(const MLItem *item, int role) const override
    {
        VLC_UNUSED(role);
        if (!item)
            return {};

        return QVariant::fromValue(item->getId());
    }

    QHash<int, QByteArray> roleNames() const override
    {
        return { { Qt::UserRole, QByteArrayLiteral("id") } };
    }

    void appendRange(int64_t min, int64_t max)
    {
        for (int64_t i = min; i <= max; ++i)
            m_items.emplace_back(i, VLC_ML_PARENT_UNKNOWN);
        emit resetRequested();
    }

    void appendToDatabase(int64_t id)
    {
        m_items.emplace_back(id, VLC_ML_PARENT_UNKNOWN);
    }

    void prependToDatabase(std::initializer_list<int64_t> ids)
    {
        size_t position = 0;
        for (const int64_t id : ids)
            m_items.emplace(m_items.begin() + position++, id, VLC_ML_PARENT_UNKNOWN);
    }

    // the database only: its event comes later
    void removeFromDatabase(size_t position)
    {
        m_items.erase(m_items.begin() + position);
    }

    QList<int64_t> updateItems(const QList<int64_t>& ids)
    {
        QSet<MLItemId> itemIds;
        for (const int64_t id : ids)
            itemIds.insert(MLItemId(id, VLC_ML_PARENT_UNKNOWN));
        QList<int64_t> updated;
        updateLoadedItems(itemIds, Qt::UserRole, [&updated](MLItem* item) { updated.append(item->getId().id); });
        return updated;
    }

    void updateItem(size_t position, int64_t id)
    {
        MLItemId itemId{id, VLC_ML_PARENT_UNKNOWN};
        m_items[position] = itemId;
        updateItemInCache(itemId);
    }


protected:
    std::unique_ptr<MLListCacheLoader> createMLLoader() const override
    {
        return std::make_unique<MLListCacheLoader>(m_mediaLib, std::make_shared<MLTestModel::Loader>(*this, *this));
    }

    struct Loader : public MLListCacheLoader::MLOp
    {
        Loader(const MLBaseModel& model, const MLTestModel& parent)
            : MLOp(model)
            , m_mlTestModel(parent)
        {}

        size_t count(vlc_medialibrary_t* ml, const vlc_ml_query_params_t* queryParams) const override
        {
            VLC_UNUSED(ml);
            VLC_UNUSED(queryParams);
            return m_mlTestModel.m_items.size();
        }

        std::vector<std::unique_ptr<MLItem>> load(vlc_medialibrary_t* ml, const vlc_ml_query_params_t* queryParams) const override
        {
            VLC_UNUSED(ml);

            if (m_mlTestModel.m_items.empty())
                return {};

            uint32_t offset = queryParams->i_offset;
            uint32_t count = queryParams->i_nbResults;
            size_t maxIndex = std::min(
                static_cast<size_t>(offset + count),
                m_mlTestModel.m_items.size()) - 1;
            std::vector<std::unique_ptr<MLItem>> ret;
            for (size_t i = offset; i <= maxIndex; ++i) {
                ret.emplace_back(std::make_unique<MLItem>(m_mlTestModel.m_items[i]));
            }
            return ret;
        }

        std::unique_ptr<MLItem> loadItemById(vlc_medialibrary_t* ml, MLItemId itemId) const override
        {
            VLC_UNUSED(ml);
            return std::make_unique<MLItem>(itemId);
        }

        const MLTestModel& m_mlTestModel;
    };


    std::vector<MLItemId> m_items;
};

class TestVLCMLModel : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() {
        m_env = std::make_unique<VLCTestingEnv>();
        QVERIFY(m_env->init());
    }

    void cleanupTestCase() {
        m_env.reset();
    }


    void init() {
        m_medialib = MediaLib::createInstance(m_env->intf, nullptr);
        m_model = std::make_unique<MLTestModel>();
        m_model->classBegin();
        m_model->setMl(m_medialib);
    }

    void cleanup() {
        m_model.reset();
        MediaLib::killInstance();
        m_medialib = nullptr;
    }

    /**
     * @brief testModelUpdatedFromCallback
     * test for !6537 scenario
     *
     * - Count&Load task issued (task n°1)
     * - model need reset (thumbnail is updated for instance) => `needReload = true`
     * - Count&Load task (n°1) is resolved
     *    * diff util insert/remove rows
     *    - Callback from model change ask to refer an item beyond the cache
     *    - refer issue a new 'fetch more' request (n°2) as m_countTask is 0
     *    - as `needReload await true`, cache is moved to oldCache, new count&load request
     *       is issued (n° 3)
     * - task n°2 resolve, cache is null, assertion fails
     *
     */
    void testModelRecuseUpdateFromSlot()
    {
        connect(m_model.get(), &BaseModel::countChanged, this, [this](){
            m_model->updateItem(13, 37);
            //model will initially only load 100 elements fetching beyond the loaded range
            // will trigger "fetch more" request
            m_model->data(m_model->index(500), Qt::DisplayRole);
        }, Qt::SingleShotConnection);

        m_model->appendRange(1, 1000);
        m_model->componentComplete();
        QTRY_COMPARE_WITH_TIMEOUT(m_model->getCount(), 1000u, 100);
    }


    void testGetIndexFromID()
    {
        const int low = 1;
        const int high = 300;
        m_model->appendRange(low, high);
        m_model->componentComplete();

        // let loading complete, getIndexFromID won't work for 'loading' model
        QVERIFY(QTest::qWaitFor([this] () { return !m_model->loading(); }));

        std::optional<int> row = -1;
        auto cb = [&row](std::optional<int> index)
        {
            row = index;
        };

        // bug of MR6926, here model tries to get index for data outside the initial chunk size
        m_model->getIndexFromId2(MLItemId{high, VLC_ML_PARENT_UNKNOWN}, cb);

        // NOTE: CI fails with QTRY_COMPARE_WITH_TIMEOUT
        QVERIFY(QTest::qWaitFor([&row]() { return row != -1; }));
        QCOMPARE(row, high - 1);

        // above we must have loaded all the data, following this we should not need to wait for results
        m_model->getIndexFromId2(MLItemId{low - 1, VLC_ML_PARENT_UNKNOWN}, cb);
        QCOMPARE(row, std::nullopt);

        m_model->getIndexFromId2(MLItemId{low, VLC_ML_PARENT_UNKNOWN}, cb);
        QCOMPARE(row, low - 1);

        m_model->getIndexFromId2(MLItemId{high + 1, VLC_ML_PARENT_UNKNOWN}, cb);
        QCOMPARE(row, std::nullopt);

        const int mid = (low + high) / 2;
        m_model->getIndexFromId2(MLItemId{mid, VLC_ML_PARENT_UNKNOWN}, cb);
        QCOMPARE(row, mid - 1);
    }

    // a change of the database not shown yet: the rows loaded give the items
    // shown, the others are said uncertain, in the order asked
    void testGetDataGivesShownItems()
    {
        QJSEngine engine;
        QJSEngine::setObjectOwnership(m_model.get(), QJSEngine::CppOwnership);
        const QJSValue model = engine.newQObject(m_model.get());

        m_model->appendRange(1, 300);
        m_model->componentComplete();
        QVERIFY(QTest::qWaitFor([this] () { return !m_model->loading(); }));
        QCOMPARE(m_model->getLoadedCount(), 100u);

        const auto ask = [&](const QVector<int>& rows) {
            const QJSValue answer = engine.evaluate(QStringLiteral(
                "(function() { const a = { text: '' };"
                " a.fill = data => { a.text = data.map(d => (d.id ? d.id.toString() : 'none')"
                                                          " + (d.uncertain ? '?' : '')).join() };"
                " return a })()"));
            m_model->getDataFlat(rows, answer.property(QStringLiteral("fill")));
            if (!QTest::qWaitFor([&]() { return !answer.property(QStringLiteral("text")).toString().isEmpty(); }))
                return QString();
            return answer.property(QStringLiteral("text")).toString().remove(QStringLiteral("UNKNOWN - "));
        };

        // never certain with some of the rows not loaded only
        QCOMPARE(ask({250, 1, 0}), QStringLiteral("251?,2,1"));

        m_model->removeFromDatabase(0);
        QCOMPARE(m_model->getCount(), 300u);
        QCOMPARE(ask({0}), QStringLiteral("1"));
        QCOMPARE(ask({250, 1, 0}), QStringLiteral("252?,2,1"));
        QCOMPARE(ask({299, 99}), QStringLiteral("none,100"));

        // as many rows, but not the ones shown
        m_model->appendToDatabase(301);
        QCOMPARE(ask({250, 1}), QStringLiteral("252?,2"));

        // all the rows not loaded are: what the database holds past the rows shown
        QVector<int> rows(200);
        std::iota(rows.begin(), rows.end(), 100);
        QStringList ids;
        for (int id = 102; id <= 301; ++id)
            ids << QString::number(id);
        QCOMPARE(ask(rows), ids.join(','));
        rows.prepend(5);
        QCOMPARE(ask(rows), QStringLiteral("6,") + ids.join(','));

        // an item shown at a row not asked for came to a row not loaded
        m_model->prependToDatabase({1000, 1001, 1002});
        ids.clear();
        ids << QStringLiteral("none") << QStringLiteral("none");
        for (int id = 101; id <= 298; ++id)
            ids << QString::number(id);
        rows.removeFirst();
        QCOMPARE(ask(rows), ids.join(','));
    }

    // each loaded row of the ids changed and notified once, the others left
    void testUpdateLoadedItems()
    {
        m_model->appendRange(1, 300);
        m_model->componentComplete();
        QVERIFY(QTest::qWaitFor([this] () { return !m_model->loading(); }));

        QSignalSpy changedSpy(m_model.get(), &QAbstractItemModel::dataChanged);
        QCOMPARE(m_model->updateItems({5, 100, 250, 999}), QList<int64_t>({5, 100}));
        QCOMPARE(changedSpy.count(), 2);
        QCOMPARE(changedSpy.at(0).at(0).toModelIndex().row(), 4);
        QCOMPARE(changedSpy.at(1).at(0).toModelIndex().row(), 99);
    }

private:
    std::unique_ptr<VLCTestingEnv> m_env;
    MediaLib* m_medialib = nullptr;
    std::unique_ptr<MLTestModel> m_model;
};


QTEST_GUILESS_MAIN(TestVLCMLModel)
#include "test_ml_model.moc"
