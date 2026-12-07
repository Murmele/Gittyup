//
//          Copyright (c) 2026, Gittyup Community
//
// This software is licensed under the MIT License. The LICENSE.md file
// describes the conditions under which this software may be distributed.
//

#include "Test.h"
#include "git/Reference.h"
#include "git/Repository.h"
#include "ui/MainWindow.h"
#include <QPointer>

using namespace Test;
using namespace QTest;

class TestCommitList : public QObject {
  Q_OBJECT

private slots:
  void reuseRepository();
};

void TestCommitList::reuseRepository() {
  // A repository object outlives the windows that show it, and so does its
  // notifier.
  ScratchRepository repo;
  git::Repository shared = repo;

  QPointer<MainWindow> first = new MainWindow(shared);
  first->show();
  QVERIFY(qWaitForWindowExposed(first));
  first->close();
  QTRY_VERIFY(!first);

  // The widgets of the closed window must not get the signals of the notifier
  // anymore: they would run on freed memory.
  QPointer<MainWindow> second = new MainWindow(shared);
  second->show();
  QVERIFY(qWaitForWindowExposed(second));

  git::RepositoryNotifier *notifier = shared.notifier();
  emit notifier->referenceUpdated(shared.head());
  emit notifier->workdirChanged();
  emit notifier->indexChanged(QStringList());

  second->close();
  QTRY_VERIFY(!second);
}

TEST_MAIN(TestCommitList)

#include "commit_list.moc"
