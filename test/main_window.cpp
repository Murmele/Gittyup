//
//          Copyright (c) 2016, Scientific Toolworks, Inc.
//
// This software is licensed under the MIT License. The LICENSE.md file
// describes the conditions under which this software may be distributed.
//
// Author: Jason Haslam
//

#include "Test.h"
#include "git/Config.h"
#include "ui/CommitList.h"
#include "ui/MainWindow.h"
#include "ui/ReferenceWidget.h"
#include "ui/RepoView.h"
#include "ui/SearchField.h"
#include "ui/ToolBar.h"

using namespace Test;
using namespace QTest;

class TestMainWindow : public QObject {
  Q_OBJECT

private slots:
  void initTestCase();
  void show();
  void searchAppliesToNewTab();
  void cleanupTestCase();

private:
  ScratchRepository mRepo;
  ScratchRepository mOther;
  MainWindow *mWindow = nullptr;
};

void TestMainWindow::initTestCase() { mWindow = new MainWindow(mRepo); }

void TestMainWindow::show() {
  mWindow->show();
  QVERIFY(qWaitForWindowActive(mWindow));
}

void TestMainWindow::searchAppliesToNewTab() {
  // Starred commits can be searched without an indexer notification.
  mOther->appConfig().setValue("index.enable", false);
  auto starred = mOther->commit("first");
  QVERIFY(starred);
  starred.setStarred(true);
  QVERIFY(mOther->commit("second"));

  auto *search = mWindow->toolBar()->searchField();
  search->setText("is:starred");
  auto *view = mWindow->addTab(mOther);
  QVERIFY(view);
  auto *commits = view->findChild<CommitList *>();
  auto *refs = view->findChild<ReferenceWidget *>();
  QVERIFY(commits);
  QVERIFY(refs);
  QTRY_VERIFY(!view->isLoading());

  QCOMPARE(commits->model()->rowCount(), 1);
  const auto row = commits->model()->index(0, 0);
  QCOMPARE(row.data(CommitList::CommitRole).value<git::Commit>().id(),
           starred.id());
  QVERIFY(!refs->isVisibleTo(view));

  search->clear();
  QVERIFY(commits->model()->rowCount() >= 2);
  QVERIFY(refs->isVisibleTo(view));
}

void TestMainWindow::cleanupTestCase() { mWindow->close(); }

TEST_MAIN(TestMainWindow)

#include "main_window.moc"
