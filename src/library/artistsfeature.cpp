#include "library/artistsfeature.h"

#include <QSqlQuery>

#include "library/library.h"
#include "library/librarytablemodel.h"
#include "library/queryutil.h"
#include "library/trackcollection.h"
#include "library/trackcollectionmanager.h"
#include "library/treeitem.h"
#include "moc_artistsfeature.cpp"

ArtistsFeature::ArtistsFeature(Library* pLibrary, UserSettingsPointer pConfig)
        : LibraryFeature(pLibrary, pConfig, QStringLiteral("tracks")),
          m_pTrackCollection(
                  pLibrary->trackCollectionManager()->internalCollection()),
          m_pTrackTableModel(new LibraryTableModel(
                  this,
                  pLibrary->trackCollectionManager(),
                  "mixxx.db.model.artists")),
          m_pSidebarModel(make_parented<TreeItemModel>(this)) {
    connect(m_pTrackCollection,
            &TrackCollection::tracksAdded,
            this,
            &ArtistsFeature::refreshSidebarModel);
    connect(m_pTrackCollection,
            &TrackCollection::tracksChanged,
            this,
            &ArtistsFeature::refreshSidebarModel);
    connect(m_pTrackCollection,
            &TrackCollection::tracksRemoved,
            this,
            &ArtistsFeature::refreshSidebarModel);
    connect(m_pLibrary->trackCollectionManager(),
            &TrackCollectionManager::libraryScanFinished,
            this,
            &ArtistsFeature::refreshSidebarModel);

    refreshSidebarModel();
}

QVariant ArtistsFeature::title() {
    return tr("Artists");
}

TreeItemModel* ArtistsFeature::sidebarModel() const {
    return m_pSidebarModel;
}

void ArtistsFeature::activate() {
    emit saveModelState();
    m_pTrackTableModel->setExtraFilter({});
    m_pTrackTableModel->search(m_pTrackTableModel->currentSearch());
    emit showTrackModel(m_pTrackTableModel);
    emit enableCoverArtDisplay(true);
}

void ArtistsFeature::activateChild(const QModelIndex& index) {
    TreeItem* pItem = m_pSidebarModel->getItem(index);
    if (!pItem || pItem->isRoot()) {
        return;
    }

    emit saveModelState();
    QString filter = QStringLiteral("track_artist:=\"%1\"").arg(pItem->parent()->isRoot() ? pItem->getData().toString() : pItem->parent()->getData().toString());
    if (!pItem->parent()->isRoot()) {
        const QString album = pItem->getData().toString();
        filter.append(QStringLiteral(" album:=\"%1\"").arg(album));
    }

    m_pTrackTableModel->setExtraFilter(filter);
    m_pTrackTableModel->search(m_pTrackTableModel->currentSearch());
    emit showTrackModel(m_pTrackTableModel);
    emit enableCoverArtDisplay(true);
}

void ArtistsFeature::refreshSidebarModel() {
    QSqlQuery query(m_pTrackCollection->database());
    query.prepare(
            "SELECT DISTINCT library.artist, COALESCE(library.album, '') "
            "FROM library "
            "INNER JOIN track_locations ON library.location = track_locations.id "
            "WHERE library.mixxx_deleted = 0 "
            "AND track_locations.fs_deleted = 0 "
            "AND TRIM(COALESCE(library.artist, '')) <> '' "
            "ORDER BY library.artist COLLATE NOCASE, library.artist COLLATE BINARY, "
            "COALESCE(library.album, '') COLLATE NOCASE, "
            "COALESCE(library.album, '') COLLATE BINARY");
    if (!query.exec()) {
        LOG_FAILED_QUERY(query);
        return;
    }

    auto pRootItem = TreeItem::newRoot(this);
    QString currentArtist;
    TreeItem* pArtistItem = nullptr;
    while (query.next()) {
        const QString artist = query.value(0).toString();
        const QString album = query.value(1).toString();
        if (!pArtistItem || artist != currentArtist) {
            currentArtist = artist;
            pArtistItem = pRootItem->appendChild(artist, artist);
        }
        pArtistItem->appendChild(
                album.isEmpty() ? tr("Unknown Album") : album,
                album);
    }
    m_pSidebarModel->setRootItem(std::move(pRootItem));
}
