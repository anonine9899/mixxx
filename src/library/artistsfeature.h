#pragma once

#include "library/libraryfeature.h"
#include "util/parented_ptr.h"

class LibraryTableModel;
class TrackCollection;

class ArtistsFeature final : public LibraryFeature {
    Q_OBJECT
  public:
    ArtistsFeature(Library* pLibrary, UserSettingsPointer pConfig);
    ~ArtistsFeature() override = default;

    QVariant title() override;
    TreeItemModel* sidebarModel() const override;

  public slots:
    void activate() override;
    void activateChild(const QModelIndex& index) override;

  private slots:
    void refreshSidebarModel();

  private:
    TrackCollection* const m_pTrackCollection;
    LibraryTableModel* const m_pTrackTableModel;
    parented_ptr<TreeItemModel> m_pSidebarModel;
};
