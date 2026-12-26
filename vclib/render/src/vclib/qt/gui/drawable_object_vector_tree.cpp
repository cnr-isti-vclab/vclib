// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/qt/gui/drawable_object_vector_tree.h>

#include "ui_drawable_object_vector_tree.h"

#include <vclib/qt/gui/drawable_object_item.h>

#include <QAction>
#include <QApplication>
#include <QMenu>
#include <QMouseEvent>

#include <set>

namespace vcl::qt {

DrawableObjectVectorTree::DrawableObjectVectorTree(QWidget* parent) :
        QFrame(parent), mUI(new Ui::DrawableObjectVectorTree)
{
    mUI->setupUi(this);

    mUI->treeWidget->header()->setSectionResizeMode(
        0, QHeaderView::Interactive);
    mUI->treeWidget->header()->setStretchLastSection(false);
    mUI->treeWidget->header()->setSectionResizeMode(2, QHeaderView::Fixed);
    mUI->treeWidget->setColumnWidth(2, 28);
    mUI->treeWidget->header()->setSectionResizeMode(1, QHeaderView::Stretch);

    // each time the user selects an item, call the itemSelectionChanged slot
    connect(
        mUI->treeWidget,
        &QTreeWidget::itemSelectionChanged,
        this,
        &DrawableObjectVectorTree::itemSelectionChanged);

    // each time that the user checks or unchecks an item, call the
    // onItemChanged slot
    connect(
        mUI->treeWidget,
        &QTreeWidget::itemChanged,
        this,
        &DrawableObjectVectorTree::onItemChanged);

    mUI->treeWidget->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(
        mUI->treeWidget,
        &QTreeWidget::customContextMenuRequested,
        this,
        &DrawableObjectVectorTree::onCustomContextMenuRequested);

    mUI->treeWidget->viewport()->installEventFilter(this);
}

DrawableObjectVectorTree::DrawableObjectVectorTree(
    const std::shared_ptr<DrawableObjectVector>& v,
    QWidget*                                     parent)
{
    setDrawableObjectVector(v);
}

DrawableObjectVectorTree::~DrawableObjectVectorTree()
{
    delete mUI;
}

void DrawableObjectVectorTree::setIconFunction(const IconFunction& f)
{
    mIconFunction = f;
    updateDrawableVectorTree();
}

void DrawableObjectVectorTree::setRenameFunction(const RenameFunction& f)
{
    mRenameFunction = f;
}

void DrawableObjectVectorTree::setDeleteFunction(const DeleteFunction& f)
{
    mDeleteFunction = f;
}

void DrawableObjectVectorTree::addCustomContextMenuAction(
    const std::string&          name,
    const CustomActionFunction& f)
{
    mCustomActions.push_back({name, f});
}

void DrawableObjectVectorTree::clearCustomContextMenuActions()
{
    mCustomActions.clear();
}

uint DrawableObjectVectorTree::selectedDrawableObject() const
{
    auto sItems = mUI->treeWidget->selectedItems();
    if (sItems.size() > 0) {
        // emit the index of the selected item
        return mUI->treeWidget->indexOfTopLevelItem(sItems.first());
    }
    return UINT_NULL;
}

void DrawableObjectVectorTree::update()
{
    uint selected = mDrawList ? mDrawList->selectedObjectId() : UINT_NULL;
    updateDrawableVectorTree();
    if (selected == UINT_NULL && mDrawList && mDrawList->size() > 0) {
        selected = 0;
    }

    if (selected != UINT_NULL && mDrawList && selected < mDrawList->size()) {
        auto item = mUI->treeWidget->topLevelItem(selected);
        if (item) {
            mUI->treeWidget->setCurrentItem(item);
        }
    }
}

void DrawableObjectVectorTree::updateSelectionCounters()
{
    for (int i = 0; i < mUI->treeWidget->topLevelItemCount(); ++i) {
        auto item =
            dynamic_cast<DrawableObjectItem*>(mUI->treeWidget->topLevelItem(i));
        if (item) {
            item->updateMeshInfo();
        }
    }
}

bool DrawableObjectVectorTree::setSelectedItem(uint i)
{
    if (i >= mDrawList->size()) {
        return false;
    }

    // get the ith top-level item
    auto item = mUI->treeWidget->topLevelItem(i);
    if (!item) {
        return false;
    }
    mUI->treeWidget->setCurrentItem(item);
    emit drawableObjectSelectionChanged(i);
    return true;
}

void DrawableObjectVectorTree::setDrawableObjectVector(
    const std::shared_ptr<DrawableObjectVector>& v)
{
    mDrawList = v;
    updateDrawableVectorTree();
    if (mDrawList->size() > 0) {
        mUI->treeWidget->topLevelItem(0)->setSelected(true);
    }
}

bool DrawableObjectVectorTree::eventFilter(QObject* obj, QEvent* event)
{
    if (obj == mUI->treeWidget->viewport()) {
        if (event->type() == QEvent::MouseButtonPress ||
            event->type() == QEvent::MouseButtonRelease ||
            event->type() == QEvent::MouseButtonDblClick ||
            event->type() == QEvent::MouseMove) {
            QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
            QModelIndex  index = mUI->treeWidget->indexAt(mouseEvent->pos());

            if (event->type() == QEvent::MouseButtonPress ||
                event->type() == QEvent::MouseButtonDblClick) {
                if (index.isValid() && index.column() == 0) {
                    QRect visualRect = mUI->treeWidget->visualRect(index);
                    if (mouseEvent->pos().x() >= visualRect.left() &&
                        mouseEvent->pos().x() <= visualRect.left() + 26) {
                        mCheckboxPressed = true;
                        mPressedItem = mUI->treeWidget->itemFromIndex(index);
                        return true; // Consume press
                    }
                }
            }
            else if (event->type() == QEvent::MouseMove) {
                if (mCheckboxPressed) {
                    return true; // Consume drag so QTreeView doesn't start
                                 // selection drag
                }
            }
            else if (event->type() == QEvent::MouseButtonRelease) {
                if (mCheckboxPressed) {
                    mCheckboxPressed = false;

                    // Only toggle if we released over the same item's checkbox
                    // area
                    if (index.isValid() && index.column() == 0) {
                        QTreeWidgetItem* item =
                            mUI->treeWidget->itemFromIndex(index);
                        if (item && item == mPressedItem) {
                            QRect visualRect =
                                mUI->treeWidget->visualRect(index);
                            if (mouseEvent->pos().x() >= visualRect.left() &&
                                mouseEvent->pos().x() <=
                                    visualRect.left() + 26) {
                                Qt::CheckState state = item->checkState(0);
                                item->setCheckState(
                                    0,
                                    state == Qt::Checked ? Qt::Unchecked :
                                                           Qt::Checked);
                            }
                        }
                    }
                    mPressedItem = nullptr;
                    return true; // Consume release
                }
            }
        }
    }
    return QFrame::eventFilter(obj, event);
}

void DrawableObjectVectorTree::updateDrawableVectorTree()
{
    std::map<void*, std::set<QString>> expandedStates;

    auto saveExpanded = [](auto&              self,
                           QTreeWidgetItem*   item,
                           const QString&     path,
                           std::set<QString>& expandedPaths) -> void {
        if (item->isExpanded()) {
            expandedPaths.insert(path);
        }
        for (int j = 0; j < item->childCount(); ++j) {
            self(
                self,
                item->child(j),
                path + "/" + item->child(j)->text(0),
                expandedPaths);
        }
    };

    for (int i = 0; i < mUI->treeWidget->topLevelItemCount(); ++i) {
        auto topItem      = mUI->treeWidget->topLevelItem(i);
        auto drawableItem = dynamic_cast<DrawableObjectItem*>(topItem);
        if (drawableItem && drawableItem->drawableObject()) {
            std::set<QString> paths;
            saveExpanded(saveExpanded, topItem, "", paths);
            expandedStates[drawableItem->drawableObject().get()] = paths;
        }
    }

    mUI->treeWidget->blockSignals(true);
    mUI->treeWidget->clear();

    auto restoreExpanded = [](auto&                    self,
                              QTreeWidgetItem*         item,
                              const QString&           path,
                              const std::set<QString>& expandedPaths) -> void {
        if (expandedPaths.count(path) > 0) {
            item->setExpanded(true);
        }
        for (int j = 0; j < item->childCount(); ++j) {
            self(
                self,
                item->child(j),
                path + "/" + item->child(j)->text(0),
                expandedPaths);
        }
    };

    for (auto& d : *mDrawList) {
        DrawableObjectItem* item =
            new DrawableObjectItem(d, mIconFunction, mUI->treeWidget);

        mUI->treeWidget->addTopLevelItem(item);

        // if d is visible, set the check state to checked
        item->setCheckState(0, d->isVisible() ? Qt::Checked : Qt::Unchecked);

        auto it = expandedStates.find(d.get());
        if (it != expandedStates.end()) {
            restoreExpanded(restoreExpanded, item, "", it->second);
        }
    }
    mUI->treeWidget->blockSignals(false);

    mUI->treeWidget->resizeColumnToContents(0);
    int       colWidth = mUI->treeWidget->columnWidth(0);
    const int minWidth = 120;
    const int maxWidth = 300;
    if (colWidth < minWidth) {
        mUI->treeWidget->setColumnWidth(0, minWidth);
    }
    else if (colWidth > maxWidth) {
        mUI->treeWidget->setColumnWidth(0, maxWidth);
    }

    // update the selection logic now that the tree is fully rebuilt
    itemSelectionChanged();
}

void DrawableObjectVectorTree::itemSelectionChanged()
{
    auto sItems = mUI->treeWidget->selectedItems();
    if (sItems.size() > 0) {
        // emit the index of the selected item
        int selectedIndex =
            mUI->treeWidget->indexOfTopLevelItem(sItems.first());
        if (selectedIndex >= 0) {
            emit drawableObjectSelectionChanged(selectedIndex);
        }
    }
    else {
        // if no item is selected, select the first one
        if (mUI->treeWidget->topLevelItemCount() > 0) {
            mUI->treeWidget->topLevelItem(0)->setSelected(true);
        }
    }
}

void DrawableObjectVectorTree::onItemChanged(QTreeWidgetItem* item, int column)
{
    if (item && column == 0) {
        auto drawableItem = dynamic_cast<DrawableObjectItem*>(item);
        if (!drawableItem) {
            return;
        }

        auto obj = drawableItem->drawableObject();
        if (!obj) {
            return;
        }

        // Check if the check state changed (visibility)
        bool isVisible = (item->checkState(0) == Qt::Checked);
        if (isVisible != obj->isVisible()) {
            bool isCtrlPressed =
                QApplication::keyboardModifiers() & Qt::ControlModifier;
            if (isCtrlPressed) {
                mUI->treeWidget->blockSignals(true);
                for (int i = 0; i < mUI->treeWidget->topLevelItemCount(); ++i) {
                    auto childItem = mUI->treeWidget->topLevelItem(i);
                    auto childDrawableItem =
                        dynamic_cast<DrawableObjectItem*>(childItem);
                    if (childDrawableItem) {
                        bool visible = (childItem == item);
                        childItem->setCheckState(
                            0, visible ? Qt::Checked : Qt::Unchecked);
                        auto childObj = childDrawableItem->drawableObject();
                        if (childObj) {
                            childObj->setVisibility(visible);
                        }
                    }
                }

                mUI->treeWidget->blockSignals(false);
            }
            else {
                obj->setVisibility(isVisible);
            }

            // emit the visibility changed signal
            emit drawableObjectVisibilityChanged();
        }
        // Check if the text changed (renaming)
        std::string newName = item->text(0).toStdString();
        if (newName != obj->name()) {
            if (mRenameFunction) {
                mRenameFunction(obj, newName);
            }
            else {
                obj->name() = newName;
            }
        }
    }
}

void DrawableObjectVectorTree::onCustomContextMenuRequested(const QPoint& pos)
{
    QTreeWidgetItem* item = mUI->treeWidget->itemAt(pos);
    if (!item) {
        return;
    }

    auto drawableItem = dynamic_cast<DrawableObjectItem*>(item);
    if (!drawableItem) {
        return;
    }

    auto obj = drawableItem->drawableObject();
    if (!obj) {
        return;
    }

    QMenu menu(this);

    QAction* renameAction = new QAction("Rename", &menu);
    connect(renameAction, &QAction::triggered, [this, item]() {
        mUI->treeWidget->editItem(item, 0);
    });
    menu.addAction(renameAction);

    QAction* deleteAction = new QAction("Delete", &menu);
    connect(deleteAction, &QAction::triggered, [this, obj]() {
        if (mDeleteFunction) {
            mDeleteFunction(obj);
        }
        else if (mDrawList) {
            auto it = std::find(mDrawList->begin(), mDrawList->end(), obj);
            if (it != mDrawList->end()) {
                mDrawList->erase(it - mDrawList->begin());
                update();
            }
        }
    });
    menu.addAction(deleteAction);

    if (!mCustomActions.empty()) {
        menu.addSeparator();
        for (const auto& [name, f] : mCustomActions) {
            QAction* customAction =
                new QAction(QString::fromStdString(name), &menu);
            connect(customAction, &QAction::triggered, [f, obj]() {
                if (f) {
                    f(obj);
                }
            });
            menu.addAction(customAction);
        }
    }

    menu.exec(mUI->treeWidget->viewport()->mapToGlobal(pos));
}

} // namespace vcl::qt
