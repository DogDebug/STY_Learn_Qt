#pragma once

#include "searchworker.h"
#include <QAbstractTableModel>

class ResultModel : public QAbstractTableModel {
public:
    using QAbstractTableModel::QAbstractTableModel;
    enum Column { Name, Folder, Bytes, Modified, ColumnCount };
    enum Role { SortRole = Qt::UserRole + 1 };

    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;
    void append(const FileBatch &batch);
    void clear();

private:
    FileBatch m_rows;
};
